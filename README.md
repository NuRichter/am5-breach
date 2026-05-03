# am5-breach

platform security inspection toolkit for **Ryzen 5 9600X** (Zen 5 / Granite Ridge / AM5).

reads CPUID leaves, AMD MSRs, and PCI config space. outputs a typed binary probe blob.
think of it as a lightweight Chipsec but written from scratch and Arch-only.

> arch linux only. execution on other distros not tested and not supported.

---

## what it does

| module | what gets probed |
|---|---|
| `cpuid_deep` | basic + extended + undocumented leaves, SVM/SEV caps, cache topology |
| `msr_probe` | known AMD MSRs: HWCR, SYS_CFG, PSTATE, PATCH_LEVEL, SMM_BASE, DE_CFG, etc. |
| `pci_scan` | all AMD PCI devices, PSP config space (256 bytes), northbridge D18F0, SMU bios_if_version |
| `binary_stack` | typed probe queue, serializes all results to a binary blob |

---

## requirements

- Arch Linux
- kernel with `CONFIG_X86_MSR=m` (default in `linux` package)
- root access
- `gcc`, `base-devel`

```sh
sudo make setup
```

---

## build

```sh
make
```

compiled with `-march=znver5` so it expects Zen 5. will warn if not running on Family 0x1A.

---

## run

```sh
make run
# or manually:
sudo modprobe msr
sudo ./am5-breach [flags]
```

### flags

```
--no-cpuid    skip CPUID enumeration
--no-msr      skip MSR scan
--no-pci      skip PCI / SMU scan
--out <dir>   output dir for binary blobs (default: data/)
```

the shell layer runs independently:

```sh
sudo bash shell/enumerate_cpu.sh
```

---

## output

binary blobs land in `data/probe_<unix_ts>.bin`.

format:

```
[4B magic: AM5B] [4B count]
  for each entry:
    [8B target_addr] [4B probe_type] [4B payload_len] [payload_len bytes]
```

read it back:

```cpp
BinaryStack s;
auto blob = read_file("data/probe_xxx.bin");
s.deserialize(blob);
s.each([](const ProbeEntry& e) { ... });
```

---

## probe type bitmask

```
0x1  CPUID
0x2  MSR
0x4  PCI
0x8  SMU
```

---

## notes

- all operations are **read-only**. no MSR writes, no SMU write commands, no config space writes (except the single SMU status query via NB config which is a standard read-only platform message).
- PSP config space read needs the PSP PCI device to be visible. if it is hidden behind IOMMU add `iommu=off` to kernel cmdline temporarily.
- `modprobe ccp` exposes the PSP sysfs node at `/sys/kernel/debug/ccp/`.
- microcode patch level is at MSR `0xC0010030`.

---

## project structure

```
am5-breach/
  include/
    types.hpp          common types, Zen 5 constants
    binary_stack.hpp   typed probe queue
    cpuid_deep.hpp     CPUID enumerator
    msr_probe.hpp      MSR reader
    pci_scan.hpp       PCI config space reader
  src/
    main.cpp
    binary_stack.cpp
    cpuid_deep.cpp
    msr_probe.cpp
    pci_scan.cpp
  shell/
    setup.sh           pacman deps + modprobe
    enumerate_cpu.sh   shell-layer probe
  data/                binary blobs (gitignored)
  Makefile
```

---

made for personal security research on own hardware. do not run on hardware you do not own.
