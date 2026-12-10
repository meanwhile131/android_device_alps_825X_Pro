/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>
#include <string>

namespace android {
namespace base {

// Pre-Q libbase ABI, see Android.bp. The stock libs only use this overload.
bool StartsWith(const std::string& input, const char* prefix) {
    return std::strncmp(input.c_str(), prefix, std::strlen(prefix)) == 0;
}

}  // namespace base
}  // namespace android
