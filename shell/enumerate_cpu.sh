#!/usr/bin/env bash
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "[!] needs root"
    exit 1
fi

modprobe msr 2>/dev/null || true

SEP="────────────────────────────────────────"

echo ""
echo "  am5-breach :: shell enumeration layer"
echo "  $SEP"

echo ""
echo "[cpu basic]"
lscpu | grep -E "^(Architecture|CPU\(s\)|Model name|CPU family|Model:|Stepping|Flags)" \
      | sed 's/^/  /'

echo ""
echo "[cpupower]"
cpupower frequency-info 2>/dev/null | grep -E "(driver|governor|current)" | sed 's/^/  /' || true

echo ""
echo "[pci amd devices]"
lspci -d 1022: -vv 2>/dev/null | grep -E "^[0-9a-f]|Subsystem|Region|Kernel" \
                                 | sed 's/^/  /' | head -80

echo ""
echo "[amd psp sysfs]"
PSP_PATH=$(find /sys -name "psp" -type d 2>/dev/null | head -1)
if [[ -n "$PSP_PATH" ]]; then
    echo "  found: $PSP_PATH"
    ls -la "$PSP_PATH/" 2>/dev/null | sed 's/^/  /' || true
    find "$PSP_PATH" -type f 2>/dev/null | while read -r f; do
        echo -n "  $f = "
        cat "$f" 2>/dev/null || echo "<unreadable>"
    done
else
    echo "  /sys psp entry not found (try: modprobe ccp)"
fi

echo ""
echo "[smmu / iommu]"
find /sys/kernel/iommu_groups -maxdepth 2 -type l 2>/dev/null \
    | grep -i "1022" | head -20 | sed 's/^/  /' || echo "  (none)"

echo ""
echo "[msr patch level - core 0]"
rdmsr -p 0 0xC0010030 2>/dev/null \
    | awk '{printf "  patch level: 0x%s\n", $1}' \
    || echo "  rdmsr not available"

echo ""
echo "[hwcr]"
rdmsr -p 0 0xC0010010 2>/dev/null \
    | awk '{printf "  HWCR: 0x%s\n", $1}' \
    || true

echo ""
echo "[sys_cfg]"
rdmsr -p 0 0xC0010015 2>/dev/null \
    | awk '{printf "  SYS_CFG: 0x%s\n", $1}' \
    || true

echo ""
echo "[dmidecode cpu]"
dmidecode -t processor 2>/dev/null \
    | grep -E "(Socket|Manufacturer|Version|Core|Thread|Voltage|Speed)" \
    | sed 's/^\s*/  /' | head -20

echo ""
echo "[done]"
