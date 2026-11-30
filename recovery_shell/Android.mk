#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

LOCAL_PATH := $(call my-dir)

# TWRP executes /sbin/sh (twrp-functions.cpp and permissive.sh), but with
# TW_USE_TOOLBOX unset it installs no shell there. The stock bash is dynamic
# and its libraries are not in the recovery ramdisk, so link mksh statically.
include $(CLEAR_VARS)
LOCAL_MODULE := sh_recovery
LOCAL_MODULE_PATH := $(TARGET_RECOVERY_ROOT_OUT)/sbin
LOCAL_SRC_FILES := recovery_sh.c
LOCAL_FORCE_STATIC_EXECUTABLE := true
LOCAL_STATIC_LIBRARIES := libmksh_driver
LOCAL_MODULE_TAGS := optional
include $(BUILD_EXECUTABLE)
