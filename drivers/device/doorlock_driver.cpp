/*
 *    This module is a confidential and proprietary property of RealTek and
 *    possession or use of this module requires written permission of RealTek.
 *
 *    Copyright(c) 2026, Realtek Semiconductor Corporation. All rights reserved.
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

#include <doorlock_driver.h>
#include <support/logging/CHIPLogging.h>

void MatterDoorLock::Init(PinName pin)
{
    mPwm_obj               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    memset(mPwm_obj, 0, sizeof(pwmout_t));
#if defined(CONFIG_AMEBAGREEN2) || defined(CONFIG_RTL8720F)
    mPwm_obj->pwmtimer_idx = 4;
#endif
    mPwm_obj->pwm_idx      = 0;
    pwmout_init(mPwm_obj, pin);

    // Get lock state by reading sensor or something
    locked = false;
}

void MatterDoorLock::Lock(void)
{
    if (locked) {
        ChipLogProgress(DeviceLayer, "[MatterDoorLock] Door is already locked!");
    } else {
        ChipLogProgress(DeviceLayer, "[MatterDoorLock] Locking door...");
        locked = true;
    }
}

void MatterDoorLock::Unlock(void)
{
    if (locked) {
        ChipLogProgress(DeviceLayer, "[MatterDoorLock] Unlocking door...");
        locked = false;
    } else {
        ChipLogProgress(DeviceLayer, "[MatterDoorLock] Door is already unlocked!");
    }

}

bool MatterDoorLock::GetLockStatus(void)
{
    return locked;
}
