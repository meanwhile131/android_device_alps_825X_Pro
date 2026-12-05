#!/system/bin/sh
# 825X_Pro IMS/RIL bring-up (embedded; no /data/local/userinit.sh needed).
#
# Vendor/system partitions are not writable at runtime and /odm ships a
# precompiled policy without the volte_* domains, so init would not start
# volte_imcb and RILD would block forever on /dev/radio/pttyims. Load a
# rebuilt policy and make /dev/radio writable by uid system. Runs from
# /system/etc/init.d during post-fs-data, before the modem reports ready.

BASE=/data/local/imsfix
LOG=$BASE/userinit.log

mkdir -p "$BASE" 2>/dev/null
exec >>"$LOG" 2>&1
echo "--- $(date) imsfix"

# Prefer a staged rebuilt policy on /data; otherwise use the rebuilt
# vendor/odm policy from a source build.
POL=
for p in \
    /data/local/imsfix/precompiled_sepolicy \
    /vendor/etc/selinux/precompiled_sepolicy \
    /odm/etc/selinux/precompiled_sepolicy
do
    [ -f "$p" ] && { POL=$p; break; }
done

if [ -n "$POL" ]; then
    /system/bin/load_policy "$POL" && echo "policy loaded ($POL)"
else
    echo "no precompiled_sepolicy found"
fi

i=0
while [ ! -d /dev/radio ] && [ "$i" -lt 100 ]; do
    sleep 0.1
    i=$((i + 1))
done
chmod 0777 /dev/radio && echo "chmod /dev/radio"

if [ "$(getprop vendor.mtk.md1.status)" = "ready" ]; then
    setprop vendor.mtk.md1.status reset
    sleep 1
    setprop vendor.mtk.md1.status ready
    echo "re-triggered IMS services"
fi

echo "done"
