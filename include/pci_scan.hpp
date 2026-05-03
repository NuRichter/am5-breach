#pragma once
#include "types.hpp"

namespace am5 {

// Scan PCI config space via /sys/bus/pci and raw MMIO.
// Read-only. Targets AMD-specific devices on Zen 5 / AM5.

class PciScan {
public:
    // Full bus scan: 0-255, all dev/func combos
    static std::vector<PciDevice> enumerate_all();

    // AMD-only devices
    static std::vector<PciDevice> enumerate_amd();

    // Read N bytes from a device's config space
    static std::vector<uint8_t> read_config(const PciDevice& dev,
                                             uint32_t offset,
                                             uint32_t length);

    // Read 32-bit dword from config space
    static std::optional<uint32_t> read_dword(const PciDevice& dev,
                                               uint32_t offset);

    // Find PSP device on Granite Ridge
    static std::optional<PciDevice> find_psp();

    // Dump full config space (256 bytes) of a device
    static std::vector<uint8_t> dump_config_space(const PciDevice& dev);

    // SMU doorbell: send a read-only status query (msg 0x01 = GetBiosIfVersion)
    static std::optional<SmuMsg> smu_query_version(const PciDevice& nb);

    // Find northbridge (D18F0)
    static std::optional<PciDevice> find_northbridge();

private:
    static std::string sysfs_path(const PciDevice& dev, uint32_t offset);
    static uint32_t    pci_read32_io(uint8_t bus, uint8_t dev,
                                     uint8_t func, uint8_t reg);
};

} // namespace am5
