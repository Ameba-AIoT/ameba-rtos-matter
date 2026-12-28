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
#include <algorithm>

#include <led_driver.h>

#include <support/logging/CHIPLogging.h>

// normal LED
void MatterLED::Init(PinName pin)
{
    mPwm_obj               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    memset(mPwm_obj, 0, sizeof(pwmout_t));
#if defined(CONFIG_AMEBAGREEN2) || defined(CONFIG_RTL8720F)
    mPwm_obj->pwmtimer_idx = 4;
#endif
    mPwm_obj->pwm_idx      = 0;
    pwmout_init(mPwm_obj, pin);
    mRgb                   = false;
    mState                 = false;
    mBrightness            = 254;
    mHue                   = 0;
    mSaturation            = 0;
}

// RGB LED
void MatterLED::Init(PinName redpin, PinName greenpin, PinName bluepin)
{
    mPwm_red                 = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_green               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_blue                = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    memset(mPwm_red, 0, sizeof(pwmout_t));
    memset(mPwm_green, 0, sizeof(pwmout_t));
    memset(mPwm_blue, 0, sizeof(pwmout_t));

#if defined(CONFIG_AMEBAGREEN2) || defined(CONFIG_RTL8720F)
    mPwm_red->pwmtimer_idx   = 4;
    mPwm_green->pwmtimer_idx = 4;
    mPwm_blue->pwmtimer_idx  = 4;
#endif
    mPwm_red->pwm_idx        = 0;
    mPwm_green->pwm_idx      = 1;
    mPwm_blue->pwm_idx       = 2;
    pwmout_init(mPwm_red, redpin);
    pwmout_init(mPwm_green, bluepin);
    pwmout_init(mPwm_blue, greenpin);

    mRgb                     = true;
    mRgbw                    = false;
    mState                   = false;
    mBrightness              = 254;
    mHue                     = 0;
    mSaturation              = 0;
}

// RGBCW LED
void MatterLED::Init(PinName redpin, PinName greenpin, PinName bluepin, PinName cwhitepin, PinName wwhitepin)
{
    mPwm_red                  = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_green                = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_blue                 = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_cwhite               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    mPwm_wwhite               = (pwmout_t *) pvPortMalloc(sizeof(pwmout_t));
    memset(mPwm_red, 0, sizeof(pwmout_t));
    memset(mPwm_green, 0, sizeof(pwmout_t));
    memset(mPwm_blue, 0, sizeof(pwmout_t));
    memset(mPwm_cwhite, 0, sizeof(pwmout_t));
    memset(mPwm_wwhite, 0, sizeof(pwmout_t));

#if defined(CONFIG_AMEBAGREEN2) || defined(CONFIG_RTL8720F)
    mPwm_red->pwmtimer_idx    = 4;
    mPwm_green->pwmtimer_idx  = 4;
    mPwm_blue->pwmtimer_idx   = 4;
    mPwm_cwhite->pwmtimer_idx = 4;
    mPwm_wwhite->pwmtimer_idx = 4;
#endif
    mPwm_red->pwm_idx         = 0;
    mPwm_green->pwm_idx       = 1;
    mPwm_blue->pwm_idx        = 2;
    mPwm_cwhite->pwm_idx      = 3;
    mPwm_wwhite->pwm_idx      = 4;
    pwmout_init(mPwm_red, redpin);
    pwmout_init(mPwm_green, bluepin);
    pwmout_init(mPwm_blue, greenpin);
    pwmout_init(mPwm_cwhite, cwhitepin);
    pwmout_init(mPwm_wwhite, wwhitepin);

    mRgb                      = true;
    mRgbw                     = true;
    mState                    = false;
    mBrightness               = 254;
    mHue                      = 0;
    mSaturation               = 0;
}

void MatterLED::deInit(void)
{
    if (mRgb) {
        vPortFree(mPwm_red);
        vPortFree(mPwm_green);
        vPortFree(mPwm_blue);
    }
    if (mRgbw) {
        vPortFree(mPwm_cwhite);
        vPortFree(mPwm_wwhite);
    } else {
        vPortFree(mPwm_obj);
    }
}

uint8_t MatterLED::GetLevel(void)
{
    return this->mBrightness;
}

bool MatterLED::IsTurnedOn(void)
{
    return this->mState;
}

void MatterLED::Set(bool state)
{
    if (mState == state) {
        return;
    }

    mState = state;
    // DoSet will be done during levelcontrol change
}

void MatterLED::Toggle(void)
{
    mState = !mState;
    // DoSet will be done during levelcontrol change
}

void MatterLED::SetBrightness(uint8_t brightness)
{
    mBrightness = brightness;

    DoSet();
}

void MatterLED::DoSet(void)
{
    uint8_t brightness = mState ? mBrightness : 0;

    if (!mRgb) {
        float duty_cycle = (float)(brightness) / 254;
        pwmout_write(mPwm_obj, duty_cycle);
    } else {
        uint8_t red, green, blue, coolwhite, warmwhite;
        float duty_red, duty_green, duty_blue, duty_cwhite, duty_wwhite;
        // uint8_t brightness = mState ? mBrightness : 0;

        HSB2rgb(mHue, mSaturation, brightness, red, green, blue);

        if (mRgbw) {
            simpleRGB2RGBW(red, green, blue, coolwhite, warmwhite);
            duty_cwhite = static_cast<float>(coolwhite) / 254.0;
            duty_wwhite = static_cast<float>(warmwhite) / 254.0;
        }

        duty_red = static_cast<float>(red) / 254.0;
        duty_green = static_cast<float>(green) / 254.0;
        duty_blue = static_cast<float>(blue) / 254.0;

        // ChipLogProgress(DeviceLayer, "brightness: %d", brightness);
        // ChipLogProgress(DeviceLayer, "red: %d, red_duty: %f", red, duty_red);
        // ChipLogProgress(DeviceLayer, "green: %d, green_duty: %f", green, duty_green);
        // ChipLogProgress(DeviceLayer, "blue: %d, blue_duty: %f", blue, duty_blue);

        if (mRgbw) {
            // ChipLogProgress(DeviceLayer, "cwhite: %d, cwhite_duty: %f", coolwhite, duty_cwhite);
            // ChipLogProgress(DeviceLayer, "wwhite: %d, wwhite_duty: %f", warmwhite, duty_wwhite);
            pwmout_write(mPwm_cwhite, duty_cwhite);
            pwmout_write(mPwm_wwhite, duty_wwhite);
        }

        pwmout_write(mPwm_red, duty_red);
        pwmout_write(mPwm_blue, duty_blue);
        pwmout_write(mPwm_green, duty_green);
    }
}

// Below functions are WIP
void MatterLED::SetColor(uint8_t Hue, uint8_t Saturation)
{
    if (mRgb) {
        uint8_t red, green, blue, coolwhite, warmwhite;
        float duty_red, duty_green, duty_blue, duty_cwhite, duty_wwhite;
        uint8_t brightness = mState ? mBrightness : 0;
        mHue               = static_cast<uint16_t>(Hue) * 360 / 254;        // mHue [0, 360]
        mSaturation        = static_cast<uint16_t>(Saturation) * 100 / 254; // mSaturation [0 , 100]

        HSB2rgb(mHue, mSaturation, brightness, red, green, blue);

        if (mRgbw) {
            simpleRGB2RGBW(red, green, blue, coolwhite, warmwhite);
            duty_cwhite = static_cast<float>(coolwhite) / 254.0;
            duty_wwhite = static_cast<float>(warmwhite) / 254.0;
        }

        duty_red = static_cast<float>(red) / 254.0;
        duty_green = static_cast<float>(green) / 254.0;
        duty_blue = static_cast<float>(blue) / 254.0;

        ChipLogProgress(DeviceLayer, "brightness: %d", brightness);
        ChipLogProgress(DeviceLayer, "red: %d, red_duty: %f", red, duty_red);
        ChipLogProgress(DeviceLayer, "green: %d, green_duty: %f", green, duty_green);
        ChipLogProgress(DeviceLayer, "blue: %d, blue_duty: %f", blue, duty_blue);

        if (mRgbw) {
            ChipLogProgress(DeviceLayer, "cwhite: %d, cwhite_duty: %f", coolwhite, duty_cwhite);
            ChipLogProgress(DeviceLayer, "wwhite: %d, wwhite_duty: %f\r\n", warmwhite, duty_wwhite);
            pwmout_write(mPwm_cwhite, duty_cwhite);
            pwmout_write(mPwm_wwhite, duty_wwhite);
        }

        pwmout_write(mPwm_red, duty_red);
        pwmout_write(mPwm_blue, duty_blue);
        pwmout_write(mPwm_green, duty_green);
    }
}

void MatterLED::SetColorTemp(uint16_t colortemp)
{
    ChipLogProgress(DeviceLayer, "Color Temperature changed to %d", mColorTemp);
    mColorTemp = colortemp;
    DoSet();
}

void MatterLED::HSB2rgb(uint16_t Hue, uint8_t Saturation, uint8_t brightness, uint8_t &red, uint8_t &green, uint8_t &blue)
{
    uint16_t i       = Hue / 60;
    uint16_t rgb_max = brightness;
    uint16_t rgb_min = rgb_max * (100 - Saturation) / 100;
    uint16_t diff    = Hue % 60;
    uint16_t rgb_adj = (rgb_max - rgb_min) * diff / 60;

    switch (i) {
    case 0:
        red   = rgb_max;
        green = rgb_min + rgb_adj;
        blue  = rgb_min;
        break;
    case 1:
        red   = rgb_max - rgb_adj;
        green = rgb_max;
        blue  = rgb_min;
        break;
    case 2:
        red   = rgb_min;
        green = rgb_max;
        blue  = rgb_min + rgb_adj;
        break;
    case 3:
        red   = rgb_min;
        green = rgb_max - rgb_adj;
        blue  = rgb_max;
        break;
    case 4:
        red   = rgb_min + rgb_adj;
        green = rgb_min;
        blue  = rgb_max;
        break;
    default:
        red   = rgb_max;
        green = rgb_min;
        blue  = rgb_max - rgb_adj;
        break;
    }
}

void MatterLED:: simpleRGB2RGBW(uint8_t &red, uint8_t &green, uint8_t &blue, uint8_t &cwhite, uint8_t &wwhite)
{
    uint8_t white = std::min({red, green, blue});

    // Original color channel minus the contribution of white channel
    red -= white;
    green -= white;
    blue -= white;

    uint16_t colortemp;
    uint8_t i = 0;

    while (i < 11) {
        colortemp = WhitePercentage[i][0];
        if (mColorTemp < colortemp) {
            break;
        }
        i++;
    }

    if (i != 0) {
        i -= 1;
    }

    cwhite = white * WhitePercentage[i][1] / 100;
    wwhite = white * WhitePercentage[i][2] / 100;
}
