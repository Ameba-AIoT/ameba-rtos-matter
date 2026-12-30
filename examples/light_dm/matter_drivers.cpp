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
#include <matter_data_model.h>
#include <matter_drivers.h>
#include <matter_interaction.h>
#include <led_driver.h>

#include <gpio_irq_api.h>

#include <app-common/zap-generated/attribute-type.h>
#include <app-common/zap-generated/attributes/Accessors.h>
#include <app-common/zap-generated/ids/Attributes.h>
#include <app-common/zap-generated/ids/Clusters.h>
#include <protocols/interaction_model/StatusCode.h>

using namespace ::chip::app;
using chip::Protocols::InteractionModel::Status;

#if defined(CONFIG_AMEBADPLUS)
#define PWM_LED      PB_18
#define GPIO_IRQ_PIN PA_12
#elif defined(CONFIG_AMEBALITE)
#define PWM_LED      PA_31
#define GPIO_IRQ_PIN PA_29
#elif defined(CONFIG_AMEBASMART)
#define PWM_LED      PA_5
#define GPIO_IRQ_PIN PA_10
#elif defined(CONFIG_AMEBAGREEN2)
#define PWM_LED      PA_6
#define GPIO_IRQ_PIN PA_26
#elif defined(CONFIG_RTL8720F)
#define PWM_LED      PA_21
#define GPIO_IRQ_PIN PA_24
#endif

MatterLED led;
gpio_irq_t gpio_btn;

// Set identify cluster and its callback on FIRST_DYNAMIC_ENDPOINT_ID
static Identify gIdentify1 = {
    chip::EndpointId{ FIRST_DYNAMIC_ENDPOINT_ID }, matter_driver_on_identify_start, matter_driver_on_identify_stop, Clusters::Identify::IdentifyTypeEnum::kVisibleIndicator, matter_driver_on_trigger_effect,
};

#if defined(CONFIG_AMEBARTOS_V1_0) || defined(CONFIG_AMEBARTOS_V1_1)
void matter_driver_button_callback(uint32_t id, gpio_irq_event event)
#else
void matter_driver_button_callback(uint32_t id, uint32_t event)
#endif
{
    AppEvent downlink_event;
    downlink_event.Type     = AppEvent::kEventType_Downlink_OnOff;
    downlink_event.value._u8 = (uint8_t) !led.IsTurnedOn(); // toggle
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

CHIP_ERROR matter_driver_button_init(void)
{
    // TODO: error checking
    // Initialize downlink interrupt source here
    // Initial Push Button pin as interrupt source
    gpio_irq_init(&gpio_btn, GPIO_IRQ_PIN, matter_driver_button_callback, 1);
    gpio_irq_set(&gpio_btn, IRQ_FALL, 1);   // Falling Edge Trigger
    gpio_irq_enable(&gpio_btn) ;
    return CHIP_NO_ERROR;
}

CHIP_ERROR matter_driver_led_init(void)
{
    led.Init(PWM_LED);
    return CHIP_NO_ERROR;
}

CHIP_ERROR matter_driver_led_set_startup_value(void)
{
    CHIP_ERROR err = CHIP_NO_ERROR;
    bool LEDOnOffValue = 0;
    DataModel::Nullable<uint8_t> LEDCurrentLevelValue;
    Status getonoffstatus;
    Status getcurrentlevelstatus;

    chip::DeviceLayer::PlatformMgr().LockChipStack();
    getonoffstatus = Clusters::OnOff::Attributes::OnOff::Get(FIRST_DYNAMIC_ENDPOINT_ID, &LEDOnOffValue);
    VerifyOrExit(getonoffstatus == Status::Success, err = CHIP_ERROR_INTERNAL);

    getcurrentlevelstatus = Clusters::LevelControl::Attributes::CurrentLevel::Get(FIRST_DYNAMIC_ENDPOINT_ID, LEDCurrentLevelValue);
    VerifyOrExit(getcurrentlevelstatus == Status::Success, err = CHIP_ERROR_INTERNAL);
    chip::DeviceLayer::PlatformMgr().UnlockChipStack();

    // Set LED to onoff value
    led.Set(LEDOnOffValue);

    // Set LED to currentlevel value
    led.SetBrightness(LEDCurrentLevelValue.Value());

exit:
    if (err == CHIP_ERROR_INTERNAL) {
        chip::DeviceLayer::PlatformMgr().UnlockChipStack();
    }
    return err;
}

void matter_driver_on_identify_start(Identify *identify)
{
    ChipLogProgress(Zcl, "OnIdentifyStart");
}

void matter_driver_on_identify_stop(Identify *identify)
{
    ChipLogProgress(Zcl, "OnIdentifyStop");
}

void matter_driver_on_trigger_effect(Identify *identify)
{
    switch (identify->mCurrentEffectIdentifier) {
    case Clusters::Identify::EffectIdentifierEnum::kBlink:
        ChipLogProgress(Zcl, "Clusters::Identify::EffectIdentifierEnum::kBlink");
        break;
    case Clusters::Identify::EffectIdentifierEnum::kBreathe:
        ChipLogProgress(Zcl, "Clusters::Identify::EffectIdentifierEnum::kBreathe");
        break;
    case Clusters::Identify::EffectIdentifierEnum::kOkay:
        ChipLogProgress(Zcl, "Clusters::Identify::EffectIdentifierEnum::kOkay");
        break;
    case Clusters::Identify::EffectIdentifierEnum::kChannelChange:
        ChipLogProgress(Zcl, "Clusters::Identify::EffectIdentifierEnum::kChannelChange");
        break;
    default:
        ChipLogProgress(Zcl, "No identifier effect");
        return;
    }
}

void matter_driver_uplink_update_handler(AppEvent *aEvent)
{
    chip::app::ConcreteAttributePath path = aEvent->path;

    if (aEvent->path.mEndpointId == 0) {
        return;
    }

    switch (path.mClusterId) {
    case Clusters::OnOff::Id:
        if (path.mAttributeId == Clusters::OnOff::Attributes::OnOff::Id) {
            led.Set(aEvent->value._u8);
        }
        break;
    case Clusters::LevelControl::Id:
        if (path.mAttributeId == Clusters::LevelControl::Attributes::CurrentLevel::Id) {
            led.SetBrightness(aEvent->value._u8);
        }
        break;
    case Clusters::Identify::Id:
        break;
    }

exit:
    return;
}

void matter_driver_downlink_update_handler(AppEvent *event)
{
    chip::DeviceLayer::PlatformMgr().LockChipStack();

    switch (event->Type) {
    case AppEvent::kEventType_Downlink_OnOff: {
        led.Toggle();
        ChipLogProgress(DeviceLayer, "Writing to OnOff cluster");
        Status status = Clusters::OnOff::Attributes::OnOff::Set(FIRST_DYNAMIC_ENDPOINT_ID, led.IsTurnedOn());

        if (status != Status::Success) {
            ChipLogError(DeviceLayer, "Updating on/off cluster failed: %x", status);
        }

        ChipLogProgress(DeviceLayer, "Writing to LevelControl cluster");
        status = Clusters::LevelControl::Attributes::CurrentLevel::Set(FIRST_DYNAMIC_ENDPOINT_ID, led.GetLevel());

        if (status != Status::Success) {
            ChipLogError(DeviceLayer, "Updating level cluster failed: %x", status);
        }
    }
    break;
    }

    chip::DeviceLayer::PlatformMgr().UnlockChipStack();
}
