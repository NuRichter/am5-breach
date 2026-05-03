#!/usr/bin/env bash
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "[!] run as root"
    exit 1
fi

# arch only
if ! command -v pacman &>/dev/null; then
    echo "[!] this script is for Arch Linux only"
    exit 1
fi

echo "[*] installing dependencies..."
pacman -Sy --noconfirm --needed \
    base-devel \
    gcc \
    linux-headers \
    cpupower \
    dmidecode \
    pciutils \
    msr-tools

echo "[*] loading msr module..."
modprobe msr

echo "[*] checking /dev/cpu/0/msr..."
if [[ -c /dev/cpu/0/msr ]]; then
    echo "    ok"
else
    echo "    [!] /dev/cpu/0/msr not found -- check kernel config CONFIG_X86_MSR"
fi

echo "[*] verifying cpu family..."
FAMILY=$(rdmsr 0x1 2>/dev/null | awk '{printf "%d", "0x"$1}' || true)
CPUID_FAM=$(cpuid -l 1 2>/dev/null | grep "family" | awk '{print $NF}' || true)

python3 -c "
import subprocess
out = subprocess.check_output(['cpuid', '-r', '-l', '1'], text=True)
print('[cpuid leaf 1]:', out.split('\\n')[0])
" 2>/dev/null || true

echo ""
echo "[*] setup done. build with: make"
echo "    run   with: make run"
