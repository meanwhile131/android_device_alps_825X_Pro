#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# The stock libladder was built against vndk-sp-28 libunwindstack and breaks
# with the vndk-sp-29 one. Keep the stock libunwindstack in vendor, but stop
# libbacktrace from loading the vndk-sp-29 libunwindstack next to it by
# replacing libutilscallstack (its only consumer) with a build that does not
# link libbacktrace.
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE := libutilscallstack_vendor
LOCAL_INSTALLED_MODULE_STEM := libutilscallstack.so
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_TAGS := optional

LOCAL_SRC_FILES := CallStack.cpp
LOCAL_C_INCLUDES := system/core/libbacktrace/include
LOCAL_SHARED_LIBRARIES := \
    liblog \
    libutils

include $(BUILD_SHARED_LIBRARY)
