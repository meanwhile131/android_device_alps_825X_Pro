#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# API levels
PRODUCT_SHIPPING_API_LEVEL := 28

# Health: the vendor health@2.0 service is provided by proprietary files

# The stock vendor only has the MediaTek power HAL 2.0; Android's
# PowerManagerService asks for android.hardware.power@1.0, so provide a
# device-local 1.0 service (the AOSP default impl deletes a non-owned module
# pointer on teardown).
PRODUCT_PACKAGES += android.hardware.power@1.0-service.825xpro

# AGPS (mtk_agpsd is a prebuilt Android 9 binary; BoringSSL no longer exports
# the legacy SSLv3/SSLv23 method symbols it references).
PRODUCT_PACKAGES += \
    libmtk_agpsd_ssl_shim

# Build configstore from source so SF_PRIMARY_DISPLAY_ORIENTATION
# (BoardConfig.mk) is compiled in; the stock prebuilt ignores it.
PRODUCT_PACKAGES += \
    android.hardware.configstore@1.1-service \
    configstore@1.1.policy
PRODUCT_COPY_FILES += \
    device/alps/825X_Pro/init.825x_bringup.rc:system/etc/init/init.825x_bringup.rc \
    device/alps/825X_Pro/rootdir/etc/rild_override.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/rild_override.rc \
    device/alps/825X_Pro/rootdir/etc/mtk_agpsd.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/mtk_agpsd.rc \
    device/alps/825X_Pro/rootdir/etc/health-hal-2-0.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/health-hal-2-0.rc \
    device/alps/825X_Pro/rootdir/etc/init.d/89imsfix.sh:system/etc/init.d/89imsfix.sh \
    device/alps/825X_Pro/permissions/android.software.print.xml:system/etc/permissions/android.software.print.xml

# Overlays
PRODUCT_ENFORCE_RRO_TARGETS := *
PRODUCT_PACKAGE_OVERLAYS += device/alps/825X_Pro/overlay
# settingsprovider uses private APIs; keep this overlay static instead of
# letting PRODUCT_ENFORCE_RRO_TARGETS generate an RRO that fails sdk_check.
# Soong does not generate RROs for Soong-built modules, so the framework-res
# overlay (config_hotswapCapable) must be applied statically at build time too.
PRODUCT_ENFORCE_RRO_EXCLUDED_OVERLAYS += \
    device/alps/825X_Pro/overlay/frameworks/base/core/res \
    device/alps/825X_Pro/overlay/frameworks/base/packages/SettingsProvider \
    device/alps/825X_Pro/overlay/packages/apps/Trebuchet

# Front-panel hardware buttons are read from the external MCU by the stock
# libts59xhw.so; mcu_keys polls it and republishes the keys via uinput.
PRODUCT_PACKAGES += \
    mcu_keys

# MediaTek GL code locks a destroyed render-surface mutex during glFinish,
# which makes bionic abort system_server via a FORTIFY check.
# Also intercept eglChooseConfig as a fallback for Flutter Impeller: it asks
# for a PBUFFER-only EGL config that PowerVR on AC8257 may not expose, which
# causes "Could not choose offscreen config" and a SIGSEGV in libflutter.so.
# Preloaded globally for all app processes via zygote init rc override.
PRODUCT_PACKAGES += libmtk_glfinish_shim
PRODUCT_COPY_FILES += \
    device/alps/825X_Pro/rootdir/etc/zygote_glshim.rc:system/etc/init/zygote_glshim.rc
PRODUCT_PROPERTY_OVERRIDES += \
    wrap.system_server=LD_PRELOAD=/system/lib64/libmtk_glfinish_shim.so

# Recovery adb must be always-allowed (no confirmation UI in recovery)
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += ro.adb.secure=0
# Enable adb by default so a connected PC is detected after a fresh boot.
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += persist.sys.usb.config=adb
# Stock vendor priv-apps request privileged permissions that aren't in the
# LineageOS privapp-permissions whitelist; enforcing that check kills
# system_server in a boot loop.
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += ro.control_privapp_permissions=disable

# Use the normal Android shell for adbd; /sbin/bash only exists in the
# recovery ramdisk and breaks `adb shell` once Android is running.
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += persist.sys.adb.shell=/system/bin/sh

# Product characteristics
PRODUCT_CHARACTERISTICS := default

# Rootdir
PRODUCT_PACKAGES += \
    fstab.ac8257 \
    factory_init.connectivity.rc \
    factory_init.project.rc \
    factory_init.rc \
    init.ac8257.rc \
    init.ac8257.usb.rc \
    init.825x_supplicant.rc \
    init.aee.rc \
    init.ago.rc \
    init.connectivity.rc \
    init.modem.rc \
    init.project.rc \
    meta_init.connectivity.rc \
    meta_init.modem.rc \
    meta_init.project.rc \
    meta_init.rc \
    multi_init.rc \
    init.recovery.ac8257.rc \
    init.825x_usb.rc \
    init.825x_touch.rc \
    init.825x_keys.rc \
    touch_abs \
    touch_flip \
    touch_flip_recovery \
    ueventd.rc \

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH)

# Inherit the proprietary files
$(call inherit-product, vendor/alps/825X_Pro/825X_Pro-vendor.mk)

# Stock vendor properties. TARGET_VENDOR_PROP is obsolete in this build
# system; with BOARD_PROPERTY_OVERRIDES_SPLIT_ENABLED=true these land in
# vendor/build.prop. ro.vendor.wlan.gen selects the Wi-Fi kernel module.
PRODUCT_PROPERTY_OVERRIDES += \
    ro.vendor.wlan.gen=gen4m \
    ro.lockscreen.disable.default=true

# Modem/RIL defaults from the stock vendor build.prop. ccci_mdinit reads
# ro.vendor.mtk_ril_mode to select the rild generation, and the vendor RIL
# libraries expect the remaining RAT/SIM/multisim settings.
PRODUCT_PROPERTY_OVERRIDES += \
    persist.radio.lte.chip=0 \
    persist.radio.mobile.data=0,0 \
    persist.radio.multisim.config=ssss \
    persist.vendor.radio.fd.counter=150 \
    persist.vendor.radio.fd.off.counter=50 \
    persist.vendor.radio.fd.off.r8.counter=50 \
    persist.vendor.radio.fd.r8.counter=150 \
    persist.vendor.radio.msimmode=ssss \
    persist.vendor.radio.mtk_dsbp_support=1 \
    persist.vendor.radio.mtk_ps2_rat=L/W/G \
    persist.vendor.radio.mtk_ps3_rat=G \
    persist.vendor.radio.smart.data.switch=1 \
    ril.external.md=0 \
    ril.first.md=1 \
    ril.flightmode.poweroffMD=1 \
    ril.radiooff.poweroffMD=0 \
    ril.read.imsi=1 \
    ril.telephony.mode=0 \
    ro.telephony.default_network=9,9 \
    ro.telephony.sim.count=1 \
    ro.mtk_bsp_package=1 \
    ro.mtk_enable_md1=1 \
    ro.mtk_enable_md3=1 \
    ro.vendor.md_auto_setup_ims=1 \
    ro.vendor.mtk_agps_app=1 \
    ro.vendor.mtk_data_config=1 \
    ro.vendor.mtk_embms_support=1 \
    ro.vendor.mtk_external_sim_only_slots=0 \
    ro.vendor.mtk_fd_support=1 \
    ro.vendor.mtk_flight_mode_power_off_md=0 \
    ro.vendor.mtk_gps_support=1 \
    ro.vendor.mtk_md_world_mode_support=1 \
    ro.vendor.mtk_modem_monitor_support=1 \
    ro.vendor.mtk_protocol1_rat_config=Lf/Lt/W/T/G \
    ro.vendor.mtk_ril_mode=c6m_1rild \
    ro.vendor.mtk_rild_read_imsi=1 \
    ro.vendor.mtk_send_rr_support=1 \
    ro.vendor.mtk_single_bin_modem_support=1 \
    ro.vendor.mtk_wappush_support=1 \
    ro.vendor.mtk_world_phone_policy=0 \
    ro.vendor.num_md_protocol=2 \
    ro.vendor.sim_me_lock_mode=0 \
    ro.vendor.sim_refresh_reset_by_modem=1



# The stock audio HAL service also registers the effect factory, which it loads
# over HIDL passthrough. Ship the reference effect HAL implementation for it.
PRODUCT_PACKAGES += \
    android.hardware.audio.effect@4.0-impl \
    libaudio_vndk28_compat

# Vendor copy of libbase with the pre-Q StartsWith(std::string, const char*)
# overload added back (see libbase/Android.bp). The stock libnvram.so and
# libsysenv.so reference it, so without it ccci_mdinit, ccci_fsd, nvram_daemon,
# rild and the Bluetooth HAL all die in the linker.
PRODUCT_PACKAGES += libbase_legacy_compat

# Fallback thermal HAL 1.0 service. The manifest declares android.hardware.thermal@1.0
# but this device ships no vendor thermal HAL, so HIDL getService() blocks and
# HardwarePropertiesManagerService/Watchdog kills system_server during boot.
# Use a local binderized stub (not the passthrough default service, which needs a
# legacy thermal.*.so module that this MT8163 platform does not provide).
PRODUCT_PACKAGES += \
    android.hardware.thermal@1.0-service.825X_Pro

# Device override: drop OMX.google.vorbis.decoder from vendor media codecs.
# The stock/Google Vorbis OMX path triggers a SIGBUS in MediaCodec::queueCSDInputBuffer
# on this MT8163 platform during boot (system_server/SystemUI media scan), causing a boot loop.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml

# Pulls the vendor variants of the VNDK libraries used by the prebuilt
# graphics and audio HALs into vendor.img (see vndk_deps/Android.mk).
PRODUCT_PACKAGES += vndk-deps

# Vendor libutilscallstack without the libbacktrace dependency, which would
# load the vndk-sp-29 libunwindstack next to the stock one libladder needs
# (see libutilscallstack/Android.mk).
PRODUCT_PACKAGES += libutilscallstack_vendor

# The stock gatekeeper HAL implementation is a prebuilt, so start it with the
# standard HIDL service instead of the stock service binary.
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper@1.0-service \
    android.hardware.gatekeeper@1.0-impl \
    gatekeeper.trusty

# Stock display HAL packaging was removed; keep the source HIDL service and impl.
# Mapper@2.0 is passthrough (manifest) and allocator@2.0 is hwbinder; both are
# required by HWC2/SurfaceFlinger composer resource creation.
PRODUCT_PACKAGES += \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.mapper@2.0-impl \
    android.hardware.graphics.composer@2.1-service \
    android.hardware.graphics.composer@2.1-impl \
    android.hardware.memtrack@1.0-service \
    android.hardware.memtrack@1.0-impl

# Do not add the AOSP libwifi-hal here: it is the stub implementation whose
# init_wifi_vendor_hal_func_table() returns WIFI_ERROR_NOT_SUPPORTED and it
# installs over the stock MTK libwifi-hal.so blob, which the stock Wi-Fi HAL
# needs to reach the driver.

# Trusty-backed keymaster service; its AOSP module also installs the
# libkeymaster3device and libtrusty vendor variants. storageproxyd is the
# RPMB/storage proxy the Trusty KM TA uses; without it the TA never answers
# TIPC connects (keymaster init times out with -110).
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-service.trusty \
    storageproxyd
