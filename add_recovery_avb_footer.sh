#!/bin/bash
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# Match the stock recovery partition layout: the original boot image ends at
# 18675712, the vbmeta blob is aligned to 18677760, and the 64-byte footer sits
# at the end of the 32 MiB partition. The salt/algorithm mirror stock so only
# the signature and digest differ from /data/825x_pro/recovery.bin.

set -euo pipefail

image=$1
avbtool=$2
top=$(cd "$(dirname "$0")/../../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

openssl pkcs8 -inform DER -nocrypt \
    -in "$top/build/target/product/security/verity.pk8" \
    -out "$tmp/verity.pem"

python3 - "$image" <<'PY'
import struct
import sys

path = sys.argv[1]
data = open(path, "rb").read()
if len(data) >= 64 and data[-64:-60] == b"AVBf":
    original = struct.unpack("!4s2LQQQ", data[-64:-28])[3]
    data = data[:original]
target = 18675712
if len(data) > target:
    raise SystemExit("recovery image too large for stock AVB layout: %d" % len(data))
data += b"\0" * (target - len(data))
open(path, "wb").write(data)
PY

"$avbtool" add_hash_footer \
    --image "$image" \
    --partition_size 33554432 \
    --partition_name recovery \
    --algorithm SHA256_RSA2048 \
    --key "$tmp/verity.pem" \
    --salt 61948c23583766acbd128b126ec52c94cda6a7ea15964099527fca338e92a128 \
    --hash_algorithm sha256 \
    --rollback_index 0 \
    --flags 0
