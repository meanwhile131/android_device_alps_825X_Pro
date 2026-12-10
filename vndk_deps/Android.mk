#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# The graphics, audio, sensor and Wi-Fi HALs are prebuilts, so nothing pulls
# the vendor variants of the libraries they link against into vendor.img.
# Link them here so they are installed in /vendor/lib[64] next to the HALs
# that need them.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := vndk-deps
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := vndk_deps.c
LOCAL_SHARED_LIBRARIES := \
    android.hardware.audio.common-util \
    android.hardware.audio.common@4.0-util \
    libalsautils \
    libdrm \
    libdrmclearkeyplugin \
    libkeystore-engine-wifi-hidl \
    libkeystore-wifi-hidl \
    libsensorndkbridge \
    libtinycompress \
    libtinyxml
include $(BUILD_SHARED_LIBRARY)
