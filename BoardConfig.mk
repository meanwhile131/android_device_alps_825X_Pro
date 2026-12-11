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

# Audio
# The stock vendor ships XML audio policy configuration, not legacy .conf.
USE_XML_AUDIO_POLICY_CONF := 1

# Bootloader
TARGET_BOOTLOADER_BOARD_NAME := ac8257_demo
TARGET_NO_BOOTLOADER := true

# Display
# The LCD is physically mounted 90 degrees relative to the framebuffer.
# SF_PRIMARY_DISPLAY_ORIENTATION=90 makes the portrait panel the natural
# (rotation 0) orientation so boot animation and "Loading Android" are
# upright without relying on user_rotation.
SF_PRIMARY_DISPLAY_ORIENTATION := 90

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
TARGET_KERNEL_CONFIG := 825X_Pro_defconfig
# Exact vendor GPL sources for this kernel are synced to kernel/alps/825X_Pro
# (see .repo/local_manifests/ac8257_demo.xml). The defconfig is the stock
# kernel's built-in IKCONFIG, so the source build matches the old prebuilt.
TARGET_KERNEL_SOURCE := kernel/alps/825X_Pro
# Source-built kernel (no prebuilt blob). CONFIG_MTK_DM_VERITY_OFF and
# CONFIG_MODULE_FORCE_LOAD are set in kernel/alps/825X_Pro 825X_Pro_defconfig.
TARGET_KERNEL_CLANG_COMPILE := true
TARGET_KERNEL_CLANG_VERSION := r353983c1
# Leave TARGET_KERNEL_CROSS_COMPILE_PREFIX unset. BoardConfigKernel.mk then
# passes the absolute prebuilt GCC path as CROSS_COMPILE, which keeps the
# kernel binutils out of the PATH interposer.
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
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wmt_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/bt_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wmt_chrdev_wifi.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/wlan_drv_gen4m.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/gps_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/fmradio_drv.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/fpsgo.ko \
    vendor/alps/825X_Pro/proprietary/vendor/lib/modules/met.ko

# Build the DTBO from the kernel DTS overlay instead of shipping a prebuilt
# image. The defconfig's CONFIG_BUILD_ARM64_DTB_OVERLAY_IMAGE_NAMES selects
# mediatek/ac8257_demo; BOARD_KERNEL_SEPARATED_DTBO makes kernel.mk run `dtbs`
# in DTBO_OBJ, and BOARD_DTBO_CFG packages the resulting .dtb as the single
# dtbo entry (id 0) that LK matches against the appended ac8257.dtb.
# Set only BOARD_KERNEL_SEPARATED_DTBO: kernel.mk tests
# `ifeq (true,$(filter true,$(TARGET_NEEDS_DTBOIMAGE) $(BOARD_KERNEL_SEPARATED_DTBO)))`,
# and $(filter) returns every matching word, so enabling both makes the
# comparison "true true" and silently disables the dtbo build.
BOARD_KERNEL_SEPARATED_DTBO := true
BOARD_DTBO_CFG := $(DEVICE_PATH)/configs/dtboimg.cfg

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

# Dex preopt
# userdebug builds only preopt the boot image and system server by default,
# which leaves every preinstalled app to be compiled by dex2oat during the
# first boot (454 s of UpdatePackagesIfNeeded, see BOOT_TIME.md). Preopt all
# system apps at build time with the default quicken filter instead; combined
# with pm.dexopt.first-boot=quicken they are accepted as up to date and the
# first boot does no dexopt. system.img grows by the dex size of those apps
# (~150 MB of the ~700 MB free in the 2 GiB partition).
WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY := false

# Partitions
# Vendor must be a separate partition: stock has /system/vendor -> /vendor and
# all vendor blobs live in the vendor partition. Keeping them inside system.img
# makes the linker load duplicates from /system/vendor in the wrong namespace.
TARGET_COPY_OUT_VENDOR := vendor
BOARD_VENDORIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_VENDORIMAGE_PARTITION_SIZE := 1056714752
BOARD_BUILD_SYSTEM_ROOT_IMAGE := true
# The kernel first-stage fstab mounts a partition on /avm.
BOARD_ROOT_EXTRA_FOLDERS := avm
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

# SELinux: label /file_contexts.bin in the system_root_image
BOARD_PLAT_PRIVATE_SEPOLICY_DIR += $(DEVICE_PATH)/sepolicy
BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/vendor

# VINTF
DEVICE_MANIFEST_FILE += $(DEVICE_PATH)/manifest.xml

# Inherit the proprietary files
include vendor/alps/825X_Pro/BoardConfigVendor.mk
