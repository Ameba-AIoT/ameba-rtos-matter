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
#include <washer_driver.h>
#include <operational_state/ameba_operational_state_delegate.h>
#include <operational_state/ameba_operational_state_instance.h>

#include <app-common/zap-generated/attribute-type.h>
#include <app-common/zap-generated/attributes/Accessors.h>
#include <app-common/zap-generated/ids/Attributes.h>
#include <app-common/zap-generated/ids/Clusters.h>
#include <clusters/laundry-washer-controls-server/laundry-washer-controls-server.h>
#include <protocols/interaction_model/StatusCode.h>

using namespace ::chip::app;
using namespace chip::app;
using namespace chip::app::Clusters;
using namespace chip::app::Clusters::OperationalState;
using namespace chip::app::Clusters::LaundryWasherControls;
using namespace chip::app::Clusters::ModeSelect;
using chip::Protocols::InteractionModel::Status;

#if defined(CONFIG_AMEBADPLUS)
#define PWM_PIN PB_18
#elif defined(CONFIG_AMEBALITE)
#define PWM_PIN PA_31
#elif defined(CONFIG_AMEBASMART)
#define PWM_PIN PA_5
#elif defined(CONFIG_AMEBAGREEN2)
#define PWM_PIN PA_6
#elif defined(CONFIG_RTL8720F)
#define PWM_PIN PA_21
#endif

MatterWasher washer;

CHIP_ERROR matter_driver_laundry_washer_init(void)
{
    washer.Init(PWM_PIN);
    return CHIP_NO_ERROR;
}

CHIP_ERROR matter_driver_laundry_washer_set_startup_value(void)
{
    CHIP_ERROR err = CHIP_NO_ERROR;
    return err;
}

void matter_driver_set_opstate_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_Opstate_State;
    downlink_event.value._u8 = (uint8_t) id; // 0: Stop; 1:Running ,2:Paused; 3: Error
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

void matter_driver_set_spinspeed_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_LW_SpinSpeed;
    downlink_event.value._u8 = (uint8_t) id; // 0: Stop; 1:Running ,2:Paused; 3: Error
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

void matter_driver_set_rinses_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_LW_NumberOfRinses;
    downlink_event.value._u8 = (uint8_t) id; // 0: Stop; 1:Running ,2:Paused; 3: Error
    downlink_event.mHandler = matter_driver_downlink_update_handler;
    PostDownlinkEvent(&downlink_event);
}

void matter_driver_set_mode_callback(uint32_t id)
{
    AppEvent downlink_event;
    downlink_event.Type = AppEvent::kEventType_Downlink_LW_Mode;
    downlink_event.value._u8 = (uint8_t) id; // 0: Stop; 1:Running ,2:Paused; 3: Error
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
    case Clusters::LaundryWasherMode::Id: {
        ChipLogProgress(DeviceLayer, "LaundryWasherMode(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId,
                        path.mAttributeId);
    }
    break;
    case Clusters::OnOff::Id: {
        ChipLogProgress(DeviceLayer, "OnOff(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId, path.mAttributeId);
    }
    break;
    case Clusters::LaundryWasherControls::Id: {
        ChipLogProgress(DeviceLayer, "LaundryWasherControl(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId,
                        path.mAttributeId);
    }
    break;
    case Clusters::TemperatureControl::Id: {
        ChipLogProgress(DeviceLayer, "TemperatureControl(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId,
                        path.mAttributeId);
    }
    break;
    case Clusters::OperationalState::Id: {
        ChipLogProgress(DeviceLayer, "OperationalState(ClusterId=0x%x) at Endpoint%x: change AttributeId=0x%x\n", path.mEndpointId, path.mClusterId, path.mAttributeId);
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
    chip::DeviceLayer::PlatformMgr().LockChipStack();

    switch (event->Type) {
    case AppEvent::kEventType_Downlink_Opstate_State: {
        ChipLogProgress(DeviceLayer, "Set Operational State 0x%x", event->value._u8);
        GetAmebaOperationalStateInstance()->SetOperationalState(event->value._u8);
    }
    break;
    case AppEvent::kEventType_Downlink_LW_SpinSpeed: {
        DataModel::Nullable<uint8_t> value;
        value.SetNonNull(event->value._u8);
        ChipLogProgress(DeviceLayer, "Set Spin Speed0x%x", event->value._u8);
        LaundryWasherControlsServer::SetSpinSpeedCurrent(1, value);
    }
    break;
    case AppEvent::kEventType_Downlink_LW_NumberOfRinses: {
        ChipLogProgress(DeviceLayer, "Set Number Of Rinses 0x%x", event->value._u8);
        LaundryWasherControlsServer::SetNumberOfRinses(1, (NumberOfRinsesEnum) event->value._u8);
    }
    break;
    case AppEvent::kEventType_Downlink_LW_Mode: {
        ChipLogProgress(DeviceLayer, "Change Mode to 0x%x", event->value._u8);
        ModeSelect::Attributes::CurrentMode::Set(1, event->value._u8);
    }
    break;
    default:
        break;
    }

    chip::DeviceLayer::PlatformMgr().UnlockChipStack();
}
