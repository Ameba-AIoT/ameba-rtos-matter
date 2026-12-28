/*
 *    This module is a confidential and proprietary property of RealTek and
 *    possession or use of this module requires written permission of RealTek.
 *
 *    Copyright(c) 2025, Realtek Semiconductor Corporation. All rights reserved.
 *
 *    Licensed under the Apache License, Version 2.0 (the "License");
 *    you may not use this file except in compliance with the License.
 *    You may obtain a copy of the License at
 *
 *        http://www.apache.org/licenses/LICENSE-2.0
 *
 *    Unless required by applicable law or agreed to in writing, software
 *    distributed under the License is distributed on an "AS IS" BASIS,
 *    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *    See the License for the specific language governing permissions and
 *    limitations under the License.
 */
#include <matter_drivers.h>
#include <matter_events.h>
#include <matter_interaction.h>
#include <platform_autoconf.h>

#include <app-common/zap-generated/attribute-type.h>
#include <app-common/zap-generated/attributes/Accessors.h>
#include <app-common/zap-generated/ids/Attributes.h>
#include <app-common/zap-generated/ids/Clusters.h>

using namespace ::chip;
using namespace ::chip::app;

QueueHandle_t UplinkEventQueue;
QueueHandle_t DownlinkEventQueue;
TaskHandle_t UplinkTaskHandle;
TaskHandle_t DownlinkTaskHandle;

#if defined(CONFIG_MATTER_EVENT_QUEUE_LEN)
#define MATTER_EVENT_QUEUE_LEN          CONFIG_MATTER_EVENT_QUEUE_LEN
#else
#define MATTER_EVENT_QUEUE_LEN          10
#endif
#if defined(CONFIG_MATTER_EVENT_TASK_STACK_WORDS)
#define MATTER_EVENT_TASK_STACK_WORDS   CONFIG_MATTER_EVENT_TASK_STACK_WORDS
#else
#define MATTER_EVENT_TASK_STACK_WORDS   1024
#endif

uint8_t uplink_init = 0;
uint8_t downlink_init = 0;

void PostEvent(uint16_t eventType)
{
    chip::DeviceLayer::ChipDeviceEvent event;
    event.Type = eventType;
    CHIP_ERROR error = chip::DeviceLayer::PlatformMgr().PostEvent(&event);

    if (error != CHIP_NO_ERROR) {
        ChipLogError(DeviceLayer, "Failed to post event for event type:%x, err:%" CHIP_ERROR_FORMAT, eventType, error.Format());
    }
}

void PostDownlinkEvent(const AppEvent *aEvent)
{
    if (DownlinkEventQueue != NULL) {
        BaseType_t status;

        // Event is posted in ISR, use ISR api
        BaseType_t higherPrioTaskWoken = pdFALSE;
        status                         = xQueueSendFromISR(DownlinkEventQueue, aEvent, &higherPrioTaskWoken);

        if (!status) {
            ChipLogError(DeviceLayer, "Failed to post downlink event to downlink event queue with");
        }
    } else if (downlink_init) {
        ChipLogError(DeviceLayer, "Downlink Event Queue is NULL should never happen");
    }
}

void DispatchDownlinkEvent(AppEvent *aEvent)
{
    if (aEvent->mHandler) {
        aEvent->mHandler(aEvent);
    } else {
        ChipLogError(DeviceLayer, "Downlink event received with no handler. Dropping event.");
    }
}

void DownlinkTask(void *pvParameter)
{
    AppEvent event;

    ChipLogProgress(DeviceLayer, "Downlink Task started");

    // Loop here and keep listening on the queue for Downlink (Firmware application to matter)
    while (true) {
        BaseType_t eventReceived = xQueueReceive(DownlinkEventQueue, &event, portMAX_DELAY);
        while (eventReceived == pdTRUE) {
            DispatchDownlinkEvent(&event);
            eventReceived = xQueueReceive(DownlinkEventQueue, &event, 0); // return immediately if the queue is empty
        }
    }
}

CHIP_ERROR matter_interaction_start_downlink()
{
    DownlinkEventQueue = xQueueCreate(MATTER_EVENT_QUEUE_LEN, sizeof(AppEvent));
    if (DownlinkEventQueue == NULL) {
        ChipLogError(DeviceLayer, "Failed to allocate downlink event queue");
        return CHIP_ERROR_NO_MEMORY;
    }

    // Start Downlink task.
    BaseType_t xReturned;
    xReturned = xTaskCreate(DownlinkTask, "Downlink", MATTER_EVENT_TASK_STACK_WORDS, NULL, 1, &DownlinkTaskHandle);

    if (xReturned == pdPASS) {
        downlink_init = 1;
    }

    return (xReturned == pdPASS) ? CHIP_NO_ERROR : CHIP_ERROR_NO_MEMORY;
}

void PostUplinkEvent(const AppEvent *aEvent)
{
    if (UplinkEventQueue != NULL) {
        BaseType_t status;
        status = xQueueSend(UplinkEventQueue, aEvent, 1);

        if (!status) {
            ChipLogError(DeviceLayer, "Failed to post uplink event to uplink event queue");
        }
    } else if (uplink_init) {
        ChipLogError(DeviceLayer, "Uplink Event Queue is NULL should never happen");
    }
}

void DispatchUplinkEvent(AppEvent *aEvent)
{
    if (aEvent->mHandler) {
        aEvent->mHandler(aEvent);
    } else {
        ChipLogError(DeviceLayer, "Uplink event received with no handler. Dropping event.");
    }
}

void UplinkTask(void *pvParameter)
{
    AppEvent event;

    ChipLogProgress(DeviceLayer, "Uplink Task started");

    // Loop here and keep listening on the queue for Uplink (matter to Firmware application)
    while (true) {
        BaseType_t eventReceived = xQueueReceive(UplinkEventQueue, &event, portMAX_DELAY);
        while (eventReceived == pdTRUE) {
            DispatchUplinkEvent(&event);
            eventReceived = xQueueReceive(UplinkEventQueue, &event, 0); // return immediately if the queue is empty
        }
    }
}

CHIP_ERROR matter_interaction_start_uplink()
{
    UplinkEventQueue = xQueueCreate(MATTER_EVENT_QUEUE_LEN, sizeof(AppEvent));
    if (UplinkEventQueue == NULL) {
        ChipLogError(DeviceLayer, "Failed to allocate uplink event queue");
        return CHIP_ERROR_NO_MEMORY;
    }

    // Start Uplink task.
    BaseType_t xReturned;
    xReturned = xTaskCreate(UplinkTask, "Uplink", MATTER_EVENT_TASK_STACK_WORDS, NULL, 1, &UplinkTaskHandle);

    if (xReturned == pdPASS) {
        uplink_init = 1;
    }

    return (xReturned == pdPASS) ? CHIP_NO_ERROR : CHIP_ERROR_NO_MEMORY;
}

void MatterPostAttributeChangeCallback(const chip::app::ConcreteAttributePath &path, uint8_t type, uint16_t size, uint8_t *value)
{
    AppEvent uplink_event;
    uplink_event.Type = AppEvent::kEventType_Uplink;
    uplink_event.path = path;

    if (size == 1) {
        uplink_event.value._u8 = *value;
    } else if (size == 2) {
        memcpy(&uplink_event.value._u16, value, size);
    } else if (size <= 4) {
        memcpy(&uplink_event.value._u32, value, size);
    } else if (size <= 8) {
        memcpy(&uplink_event.value._u64, value, size);
    }
    /* SDK upper bound for a simple attribute value is ATTRIBUTE_LARGEST
     * (<= CHIP_CONFIG_MAX_ATTRIBUTE_STORE_ELEMENT_SIZE, default 1003);
     * the event buffer itself is sized by CONFIG_MATTER_EVENT_STRING_SIZE. */
    else if (size <= sizeof(uplink_event.value._str)) {
        memcpy(&uplink_event.value._str, value, size);
    } else {
        ChipLogError(DeviceLayer, "Data size is too large to put into the event, please increase the value buffer size");
        return;
    }

    uplink_event.mHandler = matter_driver_uplink_update_handler;
    PostUplinkEvent(&uplink_event);
}
