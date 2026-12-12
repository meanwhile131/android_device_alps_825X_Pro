/*
 * Copyright (C) 2026 The LineageOS Project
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

// audio.primary.ac8257.so (built against Android 9) references
// android::TypeConverter<android::FormatTraits>::mTable.  Q keeps that table
// in the platform-private libmedia, so it is not visible to the vendor HAL and
// dlopen() fails with "cannot locate symbol".  Provide the table here; it is
// only used to turn audio_format_t values into strings (log and AudioParameter
// parsing), so a copy of the Q table is a faithful replacement.

#include <system/audio.h>

namespace android {

// Matches the pre-Q libmedia definition: the prebuilt HAL walks the array until
// it hits a null literal, which makes layout and terminator load-bearing.
template <typename Traits>
struct TypeConverter {
    struct Table {
        const char* literal;
        typename Traits::Type value;
    };
    static const Table mTable[];
};

struct FormatTraits {
    using Type = audio_format_t;
};

template <>
const TypeConverter<FormatTraits>::Table TypeConverter<FormatTraits>::mTable[] = {
        {"AUDIO_FORMAT_PCM_16_BIT", AUDIO_FORMAT_PCM_16_BIT},
        {"AUDIO_FORMAT_PCM_8_BIT", AUDIO_FORMAT_PCM_8_BIT},
        {"AUDIO_FORMAT_PCM_32_BIT", AUDIO_FORMAT_PCM_32_BIT},
        {"AUDIO_FORMAT_PCM_8_24_BIT", AUDIO_FORMAT_PCM_8_24_BIT},
        {"AUDIO_FORMAT_PCM_FLOAT", AUDIO_FORMAT_PCM_FLOAT},
        {"AUDIO_FORMAT_PCM_24_BIT_PACKED", AUDIO_FORMAT_PCM_24_BIT_PACKED},
        {"AUDIO_FORMAT_MP3", AUDIO_FORMAT_MP3},
        {"AUDIO_FORMAT_AMR_NB", AUDIO_FORMAT_AMR_NB},
        {"AUDIO_FORMAT_AMR_WB", AUDIO_FORMAT_AMR_WB},
        {"AUDIO_FORMAT_AAC", AUDIO_FORMAT_AAC},
        {"AUDIO_FORMAT_AAC_MAIN", AUDIO_FORMAT_AAC_MAIN},
        {"AUDIO_FORMAT_AAC_LC", AUDIO_FORMAT_AAC_LC},
        {"AUDIO_FORMAT_AAC_SSR", AUDIO_FORMAT_AAC_SSR},
        {"AUDIO_FORMAT_AAC_LTP", AUDIO_FORMAT_AAC_LTP},
        {"AUDIO_FORMAT_AAC_HE_V1", AUDIO_FORMAT_AAC_HE_V1},
        {"AUDIO_FORMAT_AAC_SCALABLE", AUDIO_FORMAT_AAC_SCALABLE},
        {"AUDIO_FORMAT_AAC_ERLC", AUDIO_FORMAT_AAC_ERLC},
        {"AUDIO_FORMAT_AAC_LD", AUDIO_FORMAT_AAC_LD},
        {"AUDIO_FORMAT_AAC_HE_V2", AUDIO_FORMAT_AAC_HE_V2},
        {"AUDIO_FORMAT_AAC_ELD", AUDIO_FORMAT_AAC_ELD},
        {"AUDIO_FORMAT_AAC_XHE", AUDIO_FORMAT_AAC_XHE},
        {"AUDIO_FORMAT_AAC_ADTS_MAIN", AUDIO_FORMAT_AAC_ADTS_MAIN},
        {"AUDIO_FORMAT_AAC_ADTS_LC", AUDIO_FORMAT_AAC_ADTS_LC},
        {"AUDIO_FORMAT_AAC_ADTS_SSR", AUDIO_FORMAT_AAC_ADTS_SSR},
        {"AUDIO_FORMAT_AAC_ADTS_LTP", AUDIO_FORMAT_AAC_ADTS_LTP},
        {"AUDIO_FORMAT_AAC_ADTS_HE_V1", AUDIO_FORMAT_AAC_ADTS_HE_V1},
        {"AUDIO_FORMAT_AAC_ADTS_SCALABLE", AUDIO_FORMAT_AAC_ADTS_SCALABLE},
        {"AUDIO_FORMAT_AAC_ADTS_ERLC", AUDIO_FORMAT_AAC_ADTS_ERLC},
        {"AUDIO_FORMAT_AAC_ADTS_LD", AUDIO_FORMAT_AAC_ADTS_LD},
        {"AUDIO_FORMAT_AAC_ADTS_HE_V2", AUDIO_FORMAT_AAC_ADTS_HE_V2},
        {"AUDIO_FORMAT_AAC_ADTS_ELD", AUDIO_FORMAT_AAC_ADTS_ELD},
        {"AUDIO_FORMAT_AAC_ADTS_XHE", AUDIO_FORMAT_AAC_ADTS_XHE},
        {"AUDIO_FORMAT_VORBIS", AUDIO_FORMAT_VORBIS},
        {"AUDIO_FORMAT_HE_AAC_V1", AUDIO_FORMAT_HE_AAC_V1},
        {"AUDIO_FORMAT_HE_AAC_V2", AUDIO_FORMAT_HE_AAC_V2},
        {"AUDIO_FORMAT_OPUS", AUDIO_FORMAT_OPUS},
        {"AUDIO_FORMAT_AC3", AUDIO_FORMAT_AC3},
        {"AUDIO_FORMAT_E_AC3", AUDIO_FORMAT_E_AC3},
        {"AUDIO_FORMAT_DTS", AUDIO_FORMAT_DTS},
        {"AUDIO_FORMAT_DTS_HD", AUDIO_FORMAT_DTS_HD},
        {"AUDIO_FORMAT_IEC61937", AUDIO_FORMAT_IEC61937},
        {"AUDIO_FORMAT_DOLBY_TRUEHD", AUDIO_FORMAT_DOLBY_TRUEHD},
        {"AUDIO_FORMAT_EVRC", AUDIO_FORMAT_EVRC},
        {"AUDIO_FORMAT_EVRCB", AUDIO_FORMAT_EVRCB},
        {"AUDIO_FORMAT_EVRCWB", AUDIO_FORMAT_EVRCWB},
        {"AUDIO_FORMAT_EVRCNW", AUDIO_FORMAT_EVRCNW},
        {"AUDIO_FORMAT_AAC_ADIF", AUDIO_FORMAT_AAC_ADIF},
        {"AUDIO_FORMAT_WMA", AUDIO_FORMAT_WMA},
        {"AUDIO_FORMAT_WMA_PRO", AUDIO_FORMAT_WMA_PRO},
        {"AUDIO_FORMAT_AMR_WB_PLUS", AUDIO_FORMAT_AMR_WB_PLUS},
        {"AUDIO_FORMAT_MP2", AUDIO_FORMAT_MP2},
        {"AUDIO_FORMAT_QCELP", AUDIO_FORMAT_QCELP},
        {"AUDIO_FORMAT_DSD", AUDIO_FORMAT_DSD},
        {"AUDIO_FORMAT_FLAC", AUDIO_FORMAT_FLAC},
        {"AUDIO_FORMAT_ALAC", AUDIO_FORMAT_ALAC},
        {"AUDIO_FORMAT_APE", AUDIO_FORMAT_APE},
        {"AUDIO_FORMAT_AAC_ADTS", AUDIO_FORMAT_AAC_ADTS},
        {"AUDIO_FORMAT_SBC", AUDIO_FORMAT_SBC},
        {"AUDIO_FORMAT_APTX", AUDIO_FORMAT_APTX},
        {"AUDIO_FORMAT_APTX_HD", AUDIO_FORMAT_APTX_HD},
        {"AUDIO_FORMAT_AC4", AUDIO_FORMAT_AC4},
        {"AUDIO_FORMAT_LDAC", AUDIO_FORMAT_LDAC},
        {"AUDIO_FORMAT_MAT", AUDIO_FORMAT_MAT},
        {"AUDIO_FORMAT_E_AC3_JOC", AUDIO_FORMAT_E_AC3_JOC},
        {"AUDIO_FORMAT_MAT_1_0", AUDIO_FORMAT_MAT_1_0},
        {"AUDIO_FORMAT_MAT_2_0", AUDIO_FORMAT_MAT_2_0},
        {"AUDIO_FORMAT_MAT_2_1", AUDIO_FORMAT_MAT_2_1},
        {"AUDIO_FORMAT_AAC_LATM", AUDIO_FORMAT_AAC_LATM},
        {"AUDIO_FORMAT_AAC_LATM_LC", AUDIO_FORMAT_AAC_LATM_LC},
        {"AUDIO_FORMAT_AAC_LATM_HE_V1", AUDIO_FORMAT_AAC_LATM_HE_V1},
        {"AUDIO_FORMAT_AAC_LATM_HE_V2", AUDIO_FORMAT_AAC_LATM_HE_V2},
        {"AUDIO_FORMAT_CELT", AUDIO_FORMAT_CELT},
        {"AUDIO_FORMAT_APTX_ADAPTIVE", AUDIO_FORMAT_APTX_ADAPTIVE},
        {"AUDIO_FORMAT_LHDC", AUDIO_FORMAT_LHDC},
        {"AUDIO_FORMAT_LHDC_LL", AUDIO_FORMAT_LHDC_LL},
        {"AUDIO_FORMAT_APTX_TWSP", AUDIO_FORMAT_APTX_TWSP},
        {nullptr, static_cast<audio_format_t>(0)},
};

}  // namespace android
