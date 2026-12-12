#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# No USB-authorization UI in recovery — keep adb open
WITH_ADB_INSECURE := true

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
# LineageOS full phone config: complete app set plus telephony (SIM, SMS, APNs)
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Inherit from 825X_Pro device
$(call inherit-product, device/alps/825X_Pro/device.mk)

# Use the standard LineageOS launcher (Trebuchet) instead of the crashing
# "Home Sample" app pulled in by core_base.mk.  The AOSP CarLauncher needs
# android.car at runtime and crashes on this non-automotive build, so it is
# not shipped.
PRODUCT_PACKAGES += TrebuchetQuickStep
PRODUCT_PACKAGES := $(filter-out Home,$(PRODUCT_PACKAGES))

# TWRP is selected in BoardConfig.mk (RECOVERY_VARIANT := twrp); the product
# does not need vendor/omni/config/common.mk. Keep the client id property that
# the omni config used to derive from PRODUCT_GMS_CLIENTID_BASE.
PRODUCT_SYSTEM_DEFAULT_PROPERTIES += \
    ro.com.google.clientidbase=android-alps \
    ro.adb.secure=0

PRODUCT_DEVICE := 825X_Pro
PRODUCT_NAME := lineage_825X_Pro
PRODUCT_BRAND := alps
PRODUCT_MODEL := 825X_Pro
PRODUCT_MANUFACTURER := alps

PRODUCT_GMS_CLIENTID_BASE := android-alps

# ro.build.fingerprint is a single property value, and the legacy
# __system_property_get()/__system_property_read() API returns an empty string
# for anything longer than PROP_VALUE_MAX-1 (91) bytes, which is what apps saw.
# The default "eng.<user>.<YYYYmmdd.HHMMSS>" build number is 25 bytes and pushes
# the string to 95, so keep only its date part and cap it at 20 bytes here.
# core/Makefile computes BUILD_FINGERPRINT after the product config has been
# read and overwrites PRODUCT_BUILD_PROP_OVERRIDES' BuildFingerprint, so the
# value has to be pinned as a plain variable (BuildDesc is not used by Q's
# buildinfo_common.sh, hence it is not carried over).  The keys are expanded
# lazily because the signing certificate is only picked after product config.
LINEAGE_BUILD_KEYS = $(if $(filter-out build/make/target/product/security/testkey,$(DEFAULT_SYSTEM_DEV_CERTIFICATE)),dev-keys,test-keys)
LINEAGE_FP_BUILD_NUMBER := $(shell echo $(BUILD_NUMBER) | sed -e 's/^eng\.[^.]*\.//' | cut -c1-20)
BUILD_FINGERPRINT = $(PRODUCT_BRAND)/$(TARGET_PRODUCT)/$(PRODUCT_DEVICE):$(PLATFORM_VERSION)/$(BUILD_ID)/$(LINEAGE_FP_BUILD_NUMBER):$(TARGET_BUILD_VARIANT)/$(LINEAGE_BUILD_KEYS)

# Fail early instead of silently shipping an unreadable fingerprint.
LINEAGE_FP_LENGTH := $(shell echo -n '$(BUILD_FINGERPRINT)' | wc -c)
ifneq ($(shell test $(LINEAGE_FP_LENGTH) -gt 91 && echo 1),)
$(error BUILD_FINGERPRINT is $(LINEAGE_FP_LENGTH) bytes, must be <= 91: $(BUILD_FINGERPRINT))
endif
