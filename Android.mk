#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_DEVICE),825X_Pro)
include $(call all-subdir-makefiles,$(LOCAL_PATH))

# The stock Wi-Fi HAL loads its own libwifi-hal.so, but the AOSP module of that
# name already owns the path in the vendor image, so the blob cannot be listed
# in PRODUCT_COPY_FILES; replace the library after it has been installed.
_825X_LIBWIFI_HAL_SRC   := vendor/alps/825X_Pro/proprietary/vendor/lib64/libwifi-hal.so
_825X_LIBWIFI_HAL_DEST  := $(TARGET_OUT_VENDOR)/lib64/libwifi-hal.so
_825X_LIBWIFI_HAL_STAMP := $(PRODUCT_OUT)/.libwifi_hal_blob.stamp

$(_825X_LIBWIFI_HAL_STAMP): $(_825X_LIBWIFI_HAL_DEST) $(_825X_LIBWIFI_HAL_SRC)
	$(hide) cp -f $(_825X_LIBWIFI_HAL_SRC) $(_825X_LIBWIFI_HAL_DEST)
	$(hide) touch $@

$(PRODUCT_OUT)/vendor.img: $(_825X_LIBWIFI_HAL_STAMP)

endif
