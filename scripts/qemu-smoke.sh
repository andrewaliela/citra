#!/bin/sh
# qemu-smoke.sh - boot the ISO under QEMU, capture COM1 and assert that the
# kernel reaches the shell. This is a boot smoke test, not hardware validation.
set -eu

ISO="${1:-build/citra.iso}"
TIMEOUT="${QEMU_TIMEOUT:-20}"
LOG="${QEMU_SERIAL_LOG:-build/qemu-serial.log}"

if [ ! -f "$ISO" ]; then
    echo "missing ISO: $ISO" >&2
    exit 1
fi

mkdir -p "$(dirname "$LOG")"
: > "$LOG"

echo "Booting $ISO under QEMU (timeout ${TIMEOUT}s)"
set +e
timeout -k 2 "$TIMEOUT" qemu-system-i386 \
    -cdrom "$ISO" \
    -display none \
    -serial "file:$LOG" \
    -monitor none \
    -no-reboot \
    -m 64M
status=$?
set -e

if [ "$status" -ne 0 ] && [ "$status" -ne 124 ]; then
    echo "QEMU exited with status $status before the timeout" >&2
fi

echo "--- serial capture ---"
cat "$LOG"
echo "--- end serial capture ---"

fail=0
for marker in \
    "[CitraOS] Kernel starting..." \
    "[CitraOS] Boot complete!" \
    "[CitraOS] shell ready"; do
    if grep -Fq "$marker" "$LOG"; then
        echo "ok: found $marker"
    else
        echo "FAIL: missing $marker" >&2
        fail=1
    fi
done

if grep -Fq "[PANIC]" "$LOG"; then
    echo "FAIL: kernel panic in serial capture" >&2
    fail=1
fi

if [ "$fail" -ne 0 ]; then
    exit 1
fi

echo "QEMU smoke test passed: kernel reached the shell prompt"
