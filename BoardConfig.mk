#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/alps/825X_Pro

# Architecture
TARGET_ARCH := arm64
TARGET_ARCH_VARIANT := armv8-a
TARGET_CPU_ABI := arm64-v8a
TARGET_CPU_ABI2 := 
TARGET_CPU_VARIANT := generic
TARGET_CPU_VARIANT_RUNTIME := generic

TARGET_2ND_ARCH := arm
TARGET_2ND_ARCH_VARIANT := armv7-a-neon
TARGET_2ND_CPU_ABI := armeabi-v7a
TARGET_2ND_CPU_ABI2 := armeabi
TARGET_2ND_CPU_VARIANT := generic
TARGET_2ND_CPU_VARIANT_RUNTIME := generic

# APEX
OVERRIDE_TARGET_FLATTEN_APEX := true

# Bootloader
TARGET_BOOTLOADER_BOARD_NAME := ac8257_demo
TARGET_NO_BOOTLOADER := true

# Display
# The LCD is physically mounted 90 degrees relative to the framebuffer.
# Together with user_rotation=1 (default in the SettingsProvider overlay),
# SF_PRIMARY_DISPLAY_ORIENTATION=180 makes the portrait panel draw upright.
# The boot animation frames are pre-rotated separately to match.
SF_PRIMARY_DISPLAY_ORIENTATION := 180

# The live mtkfb framebuffer reports 1024x768 (fb0/modes), not the panel's
# 720x1280 touch resolution in the DTBO. Match the framebuffer so TWRP picks
# the landscape_mdpi theme.
TARGET_SCREEN_DENSITY := 240
TARGET_SCREEN_WIDTH := 1024
TARGET_SCREEN_HEIGHT := 768

# The panel is physically rotated 90 relative to the framebuffer. TWRP 90
# makes the UI upright; touch coordinates must be transposed to match.
TW_ROTATION := 90

# LineageOS recovery: rotate the UI 90 degrees clockwise to portrait.
TARGET_RECOVERY_DEFAULT_ROTATION := ROTATION_RIGHT

# Use TWRP's built-in transpose instead of a patch to minuitwrp. The
# /sbin/touch_abs init service adjusts the evdev abs range so TWRP's generic
# scaling produces the right coordinates for this panel.
RECOVERY_TOUCHSCREEN_SWAP_XY := true

# mtkfb treats FBIOBLANK as early-suspend and powers the LCD off. That also
# suspends mtk-tpd, whose resume workqueue fails to cancel ("cancel
# resume_workqueue failed") and leaves the touchscreen dead. Disable both
# the blank timer and the blanking itself.
TW_NO_SCREEN_TIMEOUT := true
TW_NO_SCREEN_BLANK := true

# Kernel
# The source-built kernel trips an EMI MPU violation during init on this board;
# ship the stock kernel blob so boot.img/recovery.img built by `brunch` boot.
BOARD_BOOT_HEADER_VERSION := 1
BOARD_KERNEL_BASE := 0x40078000
# buildvariant=$(TARGET_BUILD_VARIANT) is appended by build/make/core/Makefile
# AVB is disabled via CONFIG_MTK_DM_VERITY_OFF and the vendor fstab "wait"
# flag, so no androidboot.veritymode is needed.
# Bring-up: the stock vendor CIL can't be combined with our platform CIL by
# init's secilc (-N rejects its genfscon rules), so the platform-only
# precompiled policy leaves vendor files unlabeled and HALs fail to start.
# Boot permissive until a combined precompiled policy is generated.
BOARD_KERNEL_CMDLINE := bootopt=64S3,32N2,64N2 androidboot.selinux=permissive
BOARD_KERNEL_PAGESIZE := 2048
BOARD_MKBOOTIMG_ARGS += --header_version $(BOARD_BOOT_HEADER_VERSION)
# Load addresses must match stock: the decompressed kernel is ~27 MB and would
# otherwise overwrite a ramdisk loaded at the default 0x41078000.
BOARD_MKBOOTIMG_ARGS += --kernel_offset 0x00008000
BOARD_MKBOOTIMG_ARGS += --ramdisk_offset 0x11A88000
BOARD_MKBOOTIMG_ARGS += --second_offset 0x00E88000
BOARD_MKBOOTIMG_ARGS += --tags_offset 0x07808000
# Image.gz alone drops the appended ac8257.dtb from the kernel image; LK then
# boots without a DTB and the panel never initializes.
BOARD_KERNEL_IMAGE_NAME := Image.gz-dtb
# Stock DTBO (BOARD_PREBUILT_DTBOIMAGE below) drives the DTBO partition and
# recovery DTBO. BOARD_KERNEL_SEPARATED_DTBO would additionally enable
# dtbo.mk's kernel-DTS generator, which writes a 32-byte empty table when the
# prebuilt kernel is used.
TARGET_KERNEL_CONFIG := 825X_Pro_defconfig
# Exact vendor GPL sources for this kernel are synced to kernel/alps/825X_Pro
# (see .repo/local_manifests/ac8257_demo.xml). The defconfig is the stock
# kernel's built-in IKCONFIG, so the source build matches the old prebuilt.
TARGET_KERNEL_SOURCE := kernel/alps/825X_Pro
# Source-built kernel (no prebuilt blob); disable symbol-version checking so
# stock MediaTek connectivity modules load, and allow insmod -f forcing.
KERNEL_CONFIG_OVERRIDE := CONFIG_MTK_DM_VERITY_OFF=y CONFIG_MODULE_FORCE_LOAD=y
# Source-built kernel (no prebuilt blob); disable symbol-version checking so
# the stock MediaTek connectivity modules load (see 825x_pro_overrides).
TARGET_KERNEL_CLANG_COMPILE := true
TARGET_KERNEL_CLANG_VERSION := 6.0.2
TARGET_KERNEL_CROSS_COMPILE_PREFIX := aarch64-linux-android-
# kernel.mk builds CC as "ccache clang"; with ccache disabled the leading space
# makes the kernel's Kconfig cc-name probe miss clang and skip -no-integrated-as.
KERNEL_CC := CC=clang
# This kernel's host tools predate GCC 10's -fno-common default.
TARGET_KERNEL_ADDITIONAL_FLAGS += HOSTCFLAGS=-fcommon HOSTCFLAGS+=-std=gnu11
# The vendor DTS generator has a hard-coded Python 2 shebang but is invoked via
# the kernel's $(python) variable; make it explicit on hosts where python is 3.
TARGET_KERNEL_ADDITIONAL_FLAGS += python=python2
# arch/arm64/Makefile uses ROOTDIR to find the host mkdtimg tool.
TARGET_KERNEL_ADDITIONAL_FLAGS += ROOTDIR=$(PWD)
# vendorimage's build-image-kernel-modules wipes vendor/lib/modules and only
# repopulates it from BOARD_VENDOR_KERNEL_MODULES. The stock connectivity
# modules are copied by PRODUCT_COPY_FILES but get erased unless listed here;
# without wmt_drv.ko and bt_drv.ko the BT HAL has no /dev/stpbt and aborts.
BOARD_VENDOR_KERNEL_MODULES := \
    out/target/product/825X_Pro/obj/KERNEL_OBJ/drivers/media/usb/gspca/gspca_main.ko \
    out/target/product/825X_Pro/obj/KERNEL_OBJ/net/ipv4/tcp_htcp.ko \
    out/target/product/825X_Pro/obj/KERNEL_OBJ/net/ipv4/tcp_westwood.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wmt_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/bt_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wmt_chrdev_wifi.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wlan_drv_gen4m.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/gps_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/fmradio_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/fpsgo.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/met.ko
# lineage-sdk's Android.mk (droiddoc target lineage-api-stubs) still reads this
# make variable, but it was left undefined when the platform library moved to
# Android.bp. Without it the API-stub javadoc run lacks support-v7 preference,
# libphonenumber and services on its classpath and fails. Mirror the Soong
# library list here so checkapi-lineage can generate its stubs.
lineage_sdk_LOCAL_JAVA_LIBRARIES := \
    android-support-annotations \
    android-support-v7-preference \
    android-support-v7-recyclerview \
    android-support-v14-preference \
    libphonenumber \
    services

# The lineage-sdk source and the prebuilts/lineage-sdk/api/9.txt baseline come
# from different vintages, so checkpublicapi-lineage always reports false
# differences. Skip API checks for this local build.
WITHOUT_CHECK_API := true

# Match stock DTBO: ship the verified stock dtbo image for both the dtbo
# partition and recovery.img's recovery DTBO, instead of source-building the
# kernel `dtbo.img` (this GPL kernel has no such target). TARGET_NEEDS_DTBOIMAGE
# is off so kernel.mk doesn't set BOARD_PREBUILT_DTBOIMAGE to a built path or
# add a source `dtbo.img` rule.
TARGET_NEEDS_DTBOIMAGE := false
BOARD_PREBUILT_DTBOIMAGE := $(DEVICE_PATH)/prebuilts/dtbo-pre.img

# Partitions
# Vendor must be a separate partition: stock has /system/vendor -> /vendor and
# all vendor blobs live in the vendor partition. Keeping them inside system.img
# makes the linker load duplicates from /system/vendor in the wrong namespace.
TARGET_COPY_OUT_VENDOR := vendor
BOARD_VENDORIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_VENDORIMAGE_PARTITION_SIZE := 1056714752
BOARD_BUILD_SYSTEM_ROOT_IMAGE := true
BOARD_FLASH_BLOCK_SIZE := 131072 # (BOARD_KERNEL_PAGESIZE * 64)
BOARD_BOOTIMAGE_PARTITION_SIZE := 10485760
BOARD_DTBOIMG_PARTITION_SIZE := 8388608
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 33554432
# Stock system partition is 2 GiB, but its ext4 content ends at 2113515520;
# the remainder holds the stock AVB hashtree, vbmeta and footer. Keep the fs
# at the stock content size so it still flashes into the right partition.
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 2113515520
# Stock cache partition from /data/825x_pro/cache.bin (432 MiB). Needed by
# block-based OTA generation for transfer sizing.
BOARD_CACHEIMAGE_PARTITION_SIZE := 452984832

# Platform
TARGET_BOARD_PLATFORM := ac8257

# Properties
TARGET_SYSTEM_PROP += $(DEVICE_PATH)/system.prop
TARGET_VENDOR_PROP += $(DEVICE_PATH)/vendor.prop

# Filesystem tools (required for PRODUCT_SHIPPING_API_LEVEL >= 27)
TARGET_USES_MKE2FS := true

# adbd execs /sbin/sh with a lone "-" for interactive shells. The recovery
# ramdisk inherited a stale `sh -> recovery` symlink from an earlier build, so
# TWRP tried to open a file literally named "-" ("Problem opening - ...").
# Install the real mksh into recovery as /sbin/sh instead.
TWRP_REQUIRED_MODULES += sh

# These TWRP features need Magisk's magiskboot/libresetprop from
# external/magisk-prebuilt, which is not in this manifest. Without this the
# recovery build aborts and leaves a stale image with no recovery binaries.
TW_INCLUDE_REPACKTOOLS := false
TW_INCLUDE_RESETPROP := false
TW_CRYPTO_USE_SYSTEM_VOLD := false

# mtkfb exposes a 1024x2304 virtual framebuffer (3 x 768). Double buffering
# plus an explicit FBIOPAN_DISPLAY is required to make the panel scan out the
# buffer TWRP actually draws into; without it the screen stays on whatever
# buffer the bootloader left active.
TW_FBIOPAN := true

TARGET_RECOVERY_FSTAB := $(DEVICE_PATH)/rootdir/etc/fstab.ac8257
BOARD_INCLUDE_RECOVERY_DTBO := true
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_USE_F2FS := true

# Security patch level
VENDOR_SECURITY_PATCH := 2019-10-05

# Recovery needs adb without an authorization dialog (no volume keys)
WITH_ADB_INSECURE := true

# Verified Boot
# LK rejects an OEM-signed vbmeta when our rebuilt images are verified against
# it, so build one signed with the AOSP test key and flags 3 (hashtree and
# verification disabled). Keep AVB off for the individual images.
BOARD_AVB_ENABLE := false
BOARD_AVB_ALGORITHM := SHA256_RSA2048
BOARD_AVB_KEY_PATH := external/avb/test/data/testkey_rsa2048.pem
BOARD_AVB_MAKE_VBMETA_IMAGE_ARGS += --flags 3

# SELinux: label /file_contexts.bin in the system_root_image
BOARD_PLAT_PRIVATE_SEPOLICY_DIR += $(DEVICE_PATH)/sepolicy
BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/vendor

# VINTF
DEVICE_MANIFEST_FILE += $(DEVICE_PATH)/manifest.xml

# Inherit the proprietary files
include vendor/alps/825X_Pro/BoardConfigVendor.mk
