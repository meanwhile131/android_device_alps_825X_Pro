# Android device tree for alps 825X_Pro (825X_Pro)

![Tesla-style headunit with side buttons and knobs](https://archive.org/download/825x-pro-ac8257-android9-dump/photo.png)

```
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
```

## Flashing

`brunch 825X_Pro` produces a directly flashable image set. `bacon` converts
the sparse `system.img`/`vendor.img` to raw ext4 at the end of the build (OTA
generation still uses the sparse target-files copy). Flash with the fastboot
built by the tree, not the distro binary:

```
source build/envsetup.sh
brunch 825X_Pro
cd out/target/product/825X_Pro
export ANDROID_PRODUCT_OUT=$PWD
adb reboot bootloader
../../host/linux-x86/bin/fastboot flashall
../../host/linux-x86/bin/fastboot reboot
```

## Custom vendor partition

The vendor partition is built from the proprietary blobs in
`vendor/alps/825X_Pro` and debloated: the native libs of stock priv-app APKs
that are not shipped in LineageOS (Chrome, Google Maps, YouTube,
EasyConnected, ES_sign, SRV_Upgrade) and the factory test images/sounds are
commented out in `proprietary-files.txt` and excluded from
`825X_Pro-vendor.mk`. All HALs, firmware and config blobs are kept, including
the stock kernel modules, MediaTek HAL implementations, feature permissions and
SELinux files under `vendor/alps/825X_Pro/proprietary/` that the generic build
does not generate.

The stock vendor SELinux files live in
`vendor/alps/825X_Pro/proprietary/vendor/etc/selinux/` and are installed by
`Android.mk`. `vendor.img` is labeled with a combination of our platform
contexts and those stock vendor contexts, otherwise the MediaTek/AutoChips
binaries get the generic `vendor_file` label, init cannot exec them and the
device bootloops.

## Front-panel keys, backlight and power

`mcu_keys` drains the stock MCU key queue and publishes the buttons through
uinput. It also reproduces two bits of stock MainUI behaviour that Android
does not handle on its own:

* The panel backlight is switched by the MCU over UART, not only by Android's
  light HAL. `mcu_keys` checks `Mcu.BklisOn()` on each key and calls
  `Mcu.BklTurn()` until the panel is reported on, so the display is not left
  dark after Android blanks it on sleep. It does not turn the backlight off —
  that is left to Android's normal display power handling.
* The VOL knob press is reported by this panel as `PKEY_MUTE` (`0x010`) and is
  published as `KEY_MUTE`, matching stock MainUI's mute action. The dedicated
  power codes from the stock key definitions are still published as
  `KEY_POWER`.
* Disconnecting the ignition wire makes the MCU report power state 3. Stock
  MainUI answers that with `Mcu.SendByeBye()`; without it the MCU hard-resets
  the unit a few seconds later. `mcu_keys` sends the same handshake after a
  500 ms debounce, marks `/sys/boot/state` as `suspend_start`/`resume_end` like
  stock's Notifier, and sends `KEY_SLEEP` so the panel goes dark.
  `KEY_SLEEP` (not `KEY_POWER`) is used because it only ever sleeps; a power
  key would wake a screen that was already off. By default the unit then
  suspends and the MCU cuts the rail, which is what stock does and what
  reaches 0.00 A standby. A wake lock is only held while an opt-in clean
  shutdown is pending, so the shutdown timer cannot be frozen by suspend.
  Returning ignition cancels the shutdown and wakes the panel. Power events
  are also appended to `/data/misc/mcu_keys_power.log` and fsynced, because
  the MCU may cut power and RAM-only logcat/dmesg would be lost. Set
  `persist.mcu_keys.acc_handshake=0` to disable the MCU handshake,
  `persist.mcu_keys.acc_off_shutdown=1` to force a clean Android shutdown
  instead (note the ~0.12 A standby), and
  `persist.mcu_keys.acc_off_shutdown_delay=<seconds>` to change its delay.
* When the ignition comes back nothing else wakes Android, so `mcu_keys` does
  it: it writes `resume_end`, sends a `KEY_WAKEUP` (which only wakes the
  screen and is a no-op when it is already on, unlike `KEY_POWER`) and calls
  `Mcu.BklTurn()` until the MCU reports the panel backlight on. It does not
  read `/sys/class/graphics/fb0/blank` for this: the vendor kernel stubs that
  attribute's `show_blank()` to return 0, so the display state cannot be read
  from it. The wake is repeated twice at 2 s intervals because a spurious
  power key can blank the panel again just after it came back. Without this
  the unit is left with Android awake but the panel dark after an ignition
  cycle, until a key on the front panel is pressed.
* Full stock quick boot also needs framework patches (`PowerManagerService`,
  `Notifier`, `PhoneWindowManager`, `AlarmManagerService`, `JobServiceContext`)
  and the `QuickBootManager` app with `/vendor/etc/qb_list.xml` to stop
  non-whitelisted apps. Those are not part of LineageOS, so this port does not
  reach stock's 0.00 A deep suspend.

Use `persist.mcu_keys.power=<linux keycode>` to remap or disable it (0), and
`persist.mcu_keys.<name>` for the other buttons.

The panel itself is re-initialized on resume by `lcm_driver_common`: it drives
the LVDS bridge reset and the panel supply enable (`GPIO45`, `GPIO159`) around
the DSI start/stop. The 825X_Pro DTBO only describes the rst/power_en pinctrl
states; the `gowin` FPGA supply states used by the vendor code are not there.
`lcm_gpio_output()` used to reject the call when any of those optional states
was missing, so the pins were never driven and the panel stayed dark after a
suspend/resume cycle. It now requires only the state it is actually driving.

## USB mode

`init.825x_usb.rc` (installed to `/system/etc/init/`) defaults the dual-role
port to USB **device** mode ("This device" in Settings), which is what makes
adb work. The conflicting `data_role host` writes were removed from
`init.ac8257.rc` and `init.ac8257.usb.rc`.

On this MediaTek `musb-hdrc` dual-role port a boot-time race can leave the
controller in host mode, or the `persist.sys.usb.config` ordering in stock
`/init.usb.rc` can miss applying adb on a cold boot, making USB adb
intermittently dead until reboot. `init.825x_usb.rc` therefore re-asserts
`data_role device` and `sys.usb.config adb` (and `persist.sys.usb.config
adb`, `sys.usb.configfs 1`) at `on boot`, again once `sys.usb.configfs=1`,
and again when `sys.usb.config=adb`; re-asserting device mode is a no-op
when the controller is already in device mode.

Another stuck state was found on a running unit with the PC cable plugged
in: the musb PHY saw VBUS (`DevCtl=0x99`) but the charger IC did not, so the
`mtk_chg_type_det` -> `mt_usb_connect()` path never ran; meanwhile
`sys.usb.ffs.ready` was 0 with adbd alive. The `sys.usb.config=none` handler
in `/init.usb.configfs.rc` sets `sys.usb.ffs.ready` to 0, but adbd keeps its
functionfs control endpoint open across the config restart and only signals
`ffs.ready=1` when it opens ep0 for the first time, so the init rules that
link `ffs.adb` and write the UDC never fired again and the gadget stayed
detached (`/sys/class/udc/musb-hdrc/state` = `not attached`). Writing
`sys.usb.ffs.ready=1` by hand bound the gadget immediately and the PC
enumerated the device, proving the cable and controller were fine.
`init.825x_usb.rc` now restarts adbd when `sys.usb.ffs.ready=0` while
`sys.usb.config=adb`, which reopens ep0 and re-signals ready so init can
bind the gadget. Settings has no USB options on this device because no USB
port/gadget HAL is implemented; the legacy `UsbDeviceManager` path is used.

