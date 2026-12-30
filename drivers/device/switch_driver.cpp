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
#include <string.h>

#include <switch_driver.h>
#include <support/logging/CHIPLogging.h>
#include <algorithm>

void MatterSwitch::Init(PinName pin)
{
    mPwm_obj               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    memset(mPwm_obj, 0, sizeof(pwmout_t));
#if defined(CONFIG_AMEBAGREEN2) || defined(CONFIG_RTL8720F)
    mPwm_obj->pwmtimer_idx = 4;
#endif
    mPwm_obj->pwm_idx      = 0;
    pwmout_init(mPwm_obj, pin);
}

void MatterSwitch::deInit(void)
{
    vPortFree(mPwm_obj);
}

uint8_t MatterSwitch::GetNumberOfPosition(void)
{
    return this->mNumberOfPosition;
}

void MatterSwitch::SetNumberOfPosition(uint8_t num)
{
    if (mNumberOfPosition == num) {
        return;
    }

    mNumberOfPosition = num;

    ChipLogProgress(DeviceLayer, "Number of Position is %d\%", mNumberOfPosition);
}

uint8_t MatterSwitch::GetCurrentPosition(void)
{
    return this->mCurrentPosition;
}

uint8_t MatterSwitch::GetPreviousPosition(void)
{
    return this->mPreviousPosition;
}

void MatterSwitch::SetCurrentPosition(uint8_t position)
{
    if (mCurrentPosition == position) {
        return;
    }

    // Update previousPosition before changing currentPosition
    mPreviousPosition = mCurrentPosition;

    // Set the new currentPosition
    mCurrentPosition = position;

    ChipLogProgress(DeviceLayer, "Change position from %d to %d\%", mPreviousPosition, mCurrentPosition);
}

uint8_t MatterSwitch::GetMultiPressMax(void)
{
    return this->mMultiPressMaxCount;
}

void MatterSwitch::SetMultiPressMax(uint8_t value)
{
    if (mMultiPressMaxCount == value) {
        return;
    }

    mMultiPressMaxCount = value;

    ChipLogProgress(DeviceLayer, "Multi-Press Maximum Count is %d\%", mMultiPressMaxCount);
}
