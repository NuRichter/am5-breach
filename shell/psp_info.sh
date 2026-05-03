#!/usr/bin/env bash
# psp_info.sh -- enumerate PSP sysfs and PCI visibility on AM5
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "[!] needs root"; exit 1
fi

echo ""
echo "  am5-breach :: psp info"
echo ""

echo "[*] loading ccp module..."
modprobe ccp 2>/dev/null && echo "  ok" || echo "  already loaded or unavailable"

echo ""
echo "[psp sysfs]"
PSP_DIR=$(find /sys/class -name "psp" -type d 2>/dev/null | head -1)
if [[ -n "$PSP_DIR" ]]; then
    echo "  $PSP_DIR"
    find "$PSP_DIR" -maxdepth 2 -type f 2>/dev/null | while read -r f; do
        val=$(cat "$f" 2>/dev/null) && printf '  %-60s = %s\n' "$f" "$val" || true
    done
else
    echo "  not found -- try: modprobe ccp"
fi

echo ""
echo "[debugfs ccp]"
mount | grep -q debugfs || mount -t debugfs none /sys/kernel/debug 2>/dev/null || true
CCP_DBG=/sys/kernel/debug/ccp
if [[ -d "$CCP_DBG" ]]; then
    find "$CCP_DBG" -type f 2>/dev/null | while read -r f; do
        printf '  %s\n' "$f"
        cat "$f" 2>/dev/null | head -5 | sed 's/^/    /' || true
    done
else
    echo "  $CCP_DBG not found"
fi

echo ""
echo "[psp pci config space]"
PSP_PCI=$(lspci -d 1022:14ca 2>/dev/null | awk '{print $1}' | head -1)
if [[ -n "$PSP_PCI" ]]; then
    echo "  device: $PSP_PCI"
    lspci -d 1022:14ca -vv 2>/dev/null | sed 's/^/  /'
    CFG=/sys/bus/pci/devices/0000:${PSP_PCI}/config
    if [[ -r "$CFG" ]]; then
        echo ""
        echo "  config space (256 bytes):"
        xxd "$CFG" | head -16 | sed 's/^/    /'
    fi
else
    echo "  PSP device 0x14ca not visible"
    echo "  try: iommu=off OR amd_iommu=off in kernel cmdline"
fi

echo ""
echo "[done]"
