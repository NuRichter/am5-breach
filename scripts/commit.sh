#!/usr/bin/env bash
# commit.sh -- init repo and push to github.com/NuRichter/am5-breach
set -euo pipefail

REPO_NAME="am5-breach"
GITHUB_USER="NuRichter"
REMOTE="git@github.com:${GITHUB_USER}/${REPO_NAME}.git"

cd "$(dirname "$0")"

echo "[*] chmod shell scripts..."
chmod +x shell/*.sh

echo "[*] git init..."
git init
git checkout -b main

echo "[*] staging..."
git add .
git status

echo "[*] commit..."
git commit -m "init: Zen 5 AM5 platform inspection toolkit

- binary probe stack with typed serialization
- CPUID: basic, extended, undocumented, SVM/SEV, cache topology
- MSR: known AMD MSRs, platform config dump, range brute-scan
- PCI: AMD device enumeration, PSP config space, NB/SMU status query
- shell: setup, enumerate_cpu, msr_scan, psp_info
- scripts: binary blob parser (Python)
- Arch Linux only, read-only, no writes"

echo ""
echo "[*] add remote and push:"
echo "    git remote add origin ${REMOTE}"
echo "    git push -u origin main"
echo ""
echo "    (create the repo on GitHub first if it doesn't exist)"
