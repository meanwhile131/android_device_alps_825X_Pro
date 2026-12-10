/*
 * Copyright (C) 2020 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "android.hardware.thermal@1.0-service.mtk"
#include "Thermal.h"
#include <log/log.h>
namespace android { namespace hardware { namespace thermal { namespace V1_0 { namespace implementation {
Return<void> Thermal::getTemperatures(getTemperatures_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, {}};
    _hidl_cb(status, hidl_vec<Temperature>());
    return Void();
}
Return<void> Thermal::getCpuUsages(getCpuUsages_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, {}};
    _hidl_cb(status, hidl_vec<CpuUsage>());
    return Void();
}
Return<void> Thermal::getCoolingDevices(getCoolingDevices_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, {}};
    _hidl_cb(status, hidl_vec<CoolingDevice>());
    return Void();
}
} } } } }
