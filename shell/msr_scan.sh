#!/usr/bin/env bash
# msr_scan.sh -- brute-scan AMD MSR ranges on core 0
# requires: root, modprobe msr, msr-tools (rdmsr)
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "[!] needs root"; exit 1
fi
if ! command -v rdmsr &>/dev/null; then
    echo "[!] install msr-tools: pacman -S msr-tools"; exit 1
fi

modprobe msr 2>/dev/null || true

CORE=${1:-0}
OUT="data/msr_scan_$(date +%s).txt"
mkdir -p data

echo "[*] scanning AMD MSR ranges on core $CORE -> $OUT"

scan_range() {
    local from=$1 to=$2 step=$3 label=$4
    echo ""
    echo "[$label  0x$(printf '%08X' "$from")..0x$(printf '%08X' "$to")]"
    local addr
    for addr in $(seq "$from" "$step" "$to"); do
        local hex_addr
        hex_addr=$(printf '0x%X' "$addr")
        local val
        val=$(rdmsr -p "$CORE" "$hex_addr" 2>/dev/null) && \
            printf '  %s = 0x%s\n' "$hex_addr" "$val" || true
    done
}

{
    echo "am5-breach msr scan -- core $CORE -- $(date)"

    scan_range 0xC0000080 0xC0000102 1      "SYSCALL/FS/GS"
    scan_range 0xC0010000 0xC001002F 1      "AMD platform"
    scan_range 0xC0010030 0xC001003F 1      "AMD ext platform"
    scan_range 0xC0010100 0xC001011F 1      "SMM / OSVW"
    scan_range 0xC0010140 0xC001014F 1      "PSTATE"
    scan_range 0xC0010200 0xC001020F 1      "PERF CTL/CTR"
    scan_range 0xC0011000 0xC001102F 1      "CPU config"

} 2>/dev/null | tee "$OUT"

echo ""
echo "[done] $OUT"
