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

// The stock MTK audio HAL impls were built against the pre-Q
// android.hardware.audio.common@4.0-util, where the converters live in
// HidlUtils directly. The Q util lib only exports them under HidlUtils in the
// 'implementation' namespace, so the prebuilt impl fails at dlopen time. This
// shim is preloaded into the audio HAL service and forwards the old entry
// points to the Q implementation.

#include <android/hardware/audio/common/4.0/types.h>
#include <system/audio.h>

#include <memory>

namespace android {
namespace hardware {
namespace audio {
namespace common {
namespace V4_0 {

namespace implementation {
class HidlUtils {
   public:
    static void audioConfigFromHal(const audio_config_t& halConfig, AudioConfig* config);
    static void audioConfigToHal(const AudioConfig& config, audio_config_t* halConfig);
    static void audioPortConfigToHal(const AudioPortConfig& config,
                                     struct audio_port_config* halConfig);
    static std::unique_ptr<audio_port_config[]> audioPortConfigsToHal(
            const hidl_vec<AudioPortConfig>& configs);
    static void audioPortFromHal(const struct audio_port& halPort, AudioPort* port);
    static void audioPortToHal(const AudioPort& port, struct audio_port* halPort);
};
}  // namespace implementation

class HidlUtils {
   public:
    static void audioConfigFromHal(const audio_config_t& halConfig, AudioConfig* config);
    static void audioConfigToHal(const AudioConfig& config, audio_config_t* halConfig);
    static void audioPortConfigToHal(const AudioPortConfig& config,
                                     struct audio_port_config* halConfig);
    static std::unique_ptr<audio_port_config[]> audioPortConfigsToHal(
            const hidl_vec<AudioPortConfig>& configs);
    static void audioPortFromHal(const struct audio_port& halPort, AudioPort* port);
    static void audioPortToHal(const AudioPort& port, struct audio_port* halPort);
};

void HidlUtils::audioConfigFromHal(const audio_config_t& halConfig, AudioConfig* config) {
    implementation::HidlUtils::audioConfigFromHal(halConfig, config);
}

void HidlUtils::audioConfigToHal(const AudioConfig& config, audio_config_t* halConfig) {
    implementation::HidlUtils::audioConfigToHal(config, halConfig);
}

void HidlUtils::audioPortConfigToHal(const AudioPortConfig& config,
                                     struct audio_port_config* halConfig) {
    implementation::HidlUtils::audioPortConfigToHal(config, halConfig);
}

std::unique_ptr<audio_port_config[]> HidlUtils::audioPortConfigsToHal(
        const hidl_vec<AudioPortConfig>& configs) {
    return implementation::HidlUtils::audioPortConfigsToHal(configs);
}

void HidlUtils::audioPortFromHal(const struct audio_port& halPort, AudioPort* port) {
    implementation::HidlUtils::audioPortFromHal(halPort, port);
}

void HidlUtils::audioPortToHal(const AudioPort& port, struct audio_port* halPort) {
    implementation::HidlUtils::audioPortToHal(port, halPort);
}

}  // namespace V4_0
}  // namespace common
}  // namespace audio
}  // namespace hardware
}  // namespace android
