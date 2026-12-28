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
#include <matter_interaction.h>
#include <refrigerator_driver.h>
#include <refrigerator_mode/ameba_refrigerator_mode_delegate.h>
#include <refrigerator_mode/ameba_refrigerator_mode_instance.h>

#include <gpio_api.h>
#include <gpio_irq_api.h>

#include <app-common/zap-generated/attribute-type.h>
#include <app-common/zap-generated/attributes/Accessors.h>
#include <app-common/zap-generated/ids/Attributes.h>
#include <app-common/zap-generated/ids/Clusters.h>
#include <clusters/refrigerator-alarm-server/refrigerator-alarm-server.h>
#include <protocols/interaction_model/StatusCode.h>

using namespace ::chip::app;
using namespace chip;
using namespace chip::app;
using namespace chip::app::Clusters;
using namespace chip::app::Clusters::RefrigeratorAlarm;
using namespace chip::app::Clusters::RefrigeratorAndTemperatureControlledCabinetMode;
using chip::Protocols::InteractionModel::Status;

#if defined(CONFIG_AMEBADPLUS)
#define GPIO_LED_PIN       PB_18
#define GPIO_IRQ_LEVEL_PIN PA_12
#elif defined(CONFIG_AMEBALITE)
#define GPIO_LED_PIN       PA_31
#define GPIO_IRQ_LEVEL_PIN PA_29
#elif defined(CONFIG_AMEBASMART)
#define GPIO_LED_PIN       PA_5
#define GPIO_IRQ_LEVEL_PIN PA_10
#elif defined(CONFIG_AMEBAGREEN2)
#define GPIO_LED_PIN       PA_6
#define GPIO_IRQ_LEVEL_PIN PA_26
#elif defined(CONFIG_RTL8720F)
#define GPIO_LED_PIN       PA_21
#define GPIO_IRQ_LEVEL_PIN PA_24
#endif

MatterRefrigerator refrigerator;
gpio_irq_t gpio_level;
uint32_t current_level = IRQ_LOW;

#if defined(CONFIG_AMEBARTOS_V1_0) || defined(CONFIG_AMEBARTOS_V1_1)
void matter_driver_gpio_level_irq_handler(uint32_t id, gpio_irq_event event)
#else
void matter_driver_gpio_level_irq_handler(uint32_t id, uint32_t event)
#endif
{
    uint32_t *level = (uint32_t *) id;

    if (*level == IRQ_LOW) { // Door closed
        refrigerator.SetDoorStatus((uint8_t) 0);
        matter_driver_set_door_callback((uint32_t) 0);

        // Change to listen to high level event
        *level = IRQ_HIGH;
        gpio_irq_set(&gpio_level, (gpio_irq_event)IRQ_HIGH, 1);
    } else if (*level == IRQ_HIGH) { // Door opened
        refrigerator.SetDoorStatus((uint8_t) 1);
        matter_driver_set_door_callback((uint32_t) 1);

        // Change to listen to low level event
        *level = IRQ_LOW;
        gpio_irq_set(&gpio_level, (gpio_irq_event)IRQ_LOW, 1);
    }
}

CHIP_ERROR matter_driver_refrigerator_init(void)
{
    refrigerator.Init(GPIO_LED_PIN);

    gpio_irq_init(&gpio_level, GPIO_IRQ_LEVEL_PIN, matter_driver_gpio_level_irq_handler, (uint32_t)(&current_level));
    gpio_irq_set(&gpio_level, (gpio_irq_event)IRQ_LOW, 1);
    gpio_irq_enable(&gpio_level);

    return CHIP_NO_ERROR;
}

CHIP_ERROR matter_driver_refrigerator_set_startup_value(void)
{
    CHIP_ERROR err = CHIP_NO_ERROR;
    Status status;
    ModeBase::Commands::ChangeToModeResponse::Type modeChangedResponse;
    ModeBase::Instance *refrigeratorObject = GetAmebaRefrigeratorModeInstance();
    RefrigeratorAlarmServer &refrigeratorAlarmObject = RefrigeratorAlarmServer::Instance();

    chip::DeviceLayer::PlatformMgr().LockChipStack();

    modeChangedResponse.status = to_underlying(refrigeratorObject->UpdateCurrentMode(to_underlying(ModeTag::kRapidCool))); // Set refrigerator mode
    if (modeChangedResponse.status != to_underlying(ModeBase::StatusCode::kSuccess)) {
        ChipLogProgress(DeviceLayer, "Failed to set Refrigerator Mode!\n");
        err = CHIP_ERROR_INTERNAL;
    }

    BitMask<AlarmMap> supported; // Set refrigerator alarm supported value
    supported.SetField(AlarmMap::kDoorOpen, 1);
    refrigeratorAlarmObject.SetSupportedValue(1, supported);
    if (status != Status::Success) {
        ChipLogProgress(DeviceLayer, "Failed to set Refrigerator Alarm Supported Value!\n");
        err = CHIP_ERROR_INTERNAL;
    }

    BitMask<AlarmMap> mask; // Set refrigerator alarm mask value
    mask.SetField(AlarmMap::kDoorOpen, 1);
    refrigeratorAlarmObject.SetMaskValue(1, mask);
    if (status != Status::Success) {
        ChipLogProgress(DeviceLayer, "Failed to set Refrigerator Alarm Mask Value!\n");
        err = CHIP_ERROR_INTERNAL;
    }

    chip::DeviceLayer::PlatformMgr().UnlockChipStack();

    return err;
}

void matter_driver_set_mode_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_Refrigerator_Mode;
    downlink_event.value._u16 = (uint16_t) id;
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

void matter_driver_set_door_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_Refrigerator_Alarm_State;
    downlink_event.value._u8 = (uint8_t) id;
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

void matter_driver_uplink_update_handler(AppEvent *aEvent)
{
    chip::app::ConcreteAttributePath path = aEvent->path;

    // this example only considers endpoint 1
    VerifyOrExit(aEvent->path.mEndpointId == 1,
                 ChipLogError(DeviceLayer, "Unexpected EndPoint ID: `0x%02x'", path.mEndpointId));

    switch (path.mClusterId) {
    case Clusters::RefrigeratorAndTemperatureControlledCabinetMode::Id: {
        ChipLogProgress(DeviceLayer, "RefrigeratorAndTemperatureControlledCabinetMode(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId,
                        path.mClusterId, path.mAttributeId);
        if (path.mAttributeId == Clusters::RefrigeratorAndTemperatureControlledCabinetMode::Attributes::CurrentMode::Id) {
            refrigerator.SetMode(aEvent->value._u16);
        }
    }
    break;
    case Clusters::RefrigeratorAlarm::Id: {
        ChipLogProgress(DeviceLayer, "RefrigeratorAlarm(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId,
                        path.mAttributeId);
        if (path.mAttributeId == Clusters::RefrigeratorAlarm::Attributes::State::Id) {
            refrigerator.SetAlarm();
        }
    }
    break;
    default:
        break;
    }

exit:
    return;
}

void matter_driver_downlink_update_handler(AppEvent *event)
{
    ModeBase::Commands::ChangeToModeResponse::Type modeChangedResponse;
    Status alarmChangedStatus;
    ModeBase::Instance *refrigeratorObject = GetAmebaRefrigeratorModeInstance();
    RefrigeratorAlarmServer &refrigeratorAlarmObject = RefrigeratorAlarmServer::Instance();

    chip::DeviceLayer::PlatformMgr().LockChipStack();

    switch (event->Type) {
    case AppEvent::kEventType_Downlink_Refrigerator_Mode: {
        modeChangedResponse.status = to_underlying(refrigeratorObject->UpdateCurrentMode(event->value._u16));
        if (modeChangedResponse.status != to_underlying(ModeBase::StatusCode::kSuccess)) {
            ChipLogProgress(DeviceLayer, "Failed to set refrigerator mode!\n");
        }
    }
    break;
    case AppEvent::kEventType_Downlink_Refrigerator_Alarm_State: {
        BitMask<AlarmMap> value;
        value.SetField(AlarmMap::kDoorOpen, event->value._u8);
        ChipLogProgress(DeviceLayer, "Set Refrigerator Alarm State Value 0x%x\n", event->value._u8);
        alarmChangedStatus = refrigeratorAlarmObject.SetStateValue(1, value);
        if (alarmChangedStatus != Status::Success) {
            ChipLogProgress(DeviceLayer, "Failed to set door status!\n");
        }
    }
    break;
    default:
        break;
    }

    chip::DeviceLayer::PlatformMgr().UnlockChipStack();
}
