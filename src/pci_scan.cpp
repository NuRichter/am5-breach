#include "pci_scan.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <sys/io.h>
#include <cstring>
#include <cerrno>

namespace fs = std::filesystem;
namespace am5 {

// ---- sysfs helpers ----

static std::string bdf_str(const PciDevice& d) {
    std::ostringstream ss;
    ss << "0000:" << std::hex << std::setw(2) << std::setfill('0') << (int)d.bus
       << ":" << std::setw(2) << (int)d.dev
       << "." << (int)d.func;
    return ss.str();
}

std::string PciScan::sysfs_path(const PciDevice& dev, uint32_t offset) {
    return "/sys/bus/pci/devices/" + bdf_str(dev) + "/config";
}

std::vector<uint8_t> PciScan::read_config(const PciDevice& dev,
                                           uint32_t offset,
                                           uint32_t length) {
    std::string path = "/sys/bus/pci/devices/" + bdf_str(dev) + "/config";
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    f.seekg(offset);
    std::vector<uint8_t> buf(length);
    f.read(reinterpret_cast<char*>(buf.data()), length);
    buf.resize(f.gcount());
    return buf;
}

std::optional<uint32_t> PciScan::read_dword(const PciDevice& dev, uint32_t offset) {
    auto raw = read_config(dev, offset, 4);
    if (raw.size() < 4) return std::nullopt;
    uint32_t v;
    std::memcpy(&v, raw.data(), 4);
    return v;
}

std::vector<uint8_t> PciScan::dump_config_space(const PciDevice& dev) {
    return read_config(dev, 0, 256);
}

// ---- enumeration ----

std::vector<PciDevice> PciScan::enumerate_all() {
    std::vector<PciDevice> out;
    const std::string base = "/sys/bus/pci/devices/";
    if (!fs::exists(base)) return out;

    for (const auto& entry : fs::directory_iterator(base)) {
        std::string name = entry.path().filename().string(); // 0000:bb:dd.f
        if (name.size() < 12) continue;

        unsigned bus, dev, func;
        if (std::sscanf(name.c_str(), "%*x:%02x:%02x.%01x", &bus, &dev, &func) != 3)
            continue;

        PciDevice d{};
        d.bus  = static_cast<uint8_t>(bus);
        d.dev  = static_cast<uint8_t>(dev);
        d.func = static_cast<uint8_t>(func);

        auto vid_raw = read_config(d, 0, 4);
        if (vid_raw.size() < 4) continue;
        std::memcpy(&d.vendor_id, vid_raw.data(),     2);
        std::memcpy(&d.device_id, vid_raw.data() + 2, 2);
        if (d.vendor_id == 0xFFFF) continue;

        auto cls_raw = read_config(d, 0x0B, 2);
        if (cls_raw.size() >= 2) {
            d.class_code = cls_raw[0]; // class is at 0x0B (read base+0xB)
            d.subclass   = cls_raw[1];
        }
        out.push_back(d);
    }
    return out;
}

std::vector<PciDevice> PciScan::enumerate_amd() {
    auto all = enumerate_all();
    std::vector<PciDevice> amd;
    for (const auto& d : all)
        if (d.vendor_id == AMD_VENDOR_ID)
            amd.push_back(d);
    return amd;
}

std::optional<PciDevice> PciScan::find_psp() {
    for (const auto& d : enumerate_amd())
        if (d.device_id == PSP_DEV_ID_GR)
            return d;
    return std::nullopt;
}

std::optional<PciDevice> PciScan::find_northbridge() {
    // D18F0 == northbridge function 0, dev 0x18
    for (const auto& d : enumerate_amd())
        if (d.dev == 0x18 && d.func == 0x00)
            return d;
    return std::nullopt;
}

// ---- SMU status read ----
// Send msg 0x01 (GetBiosIfVersion) to SMU via NB PCI config index/data.
// This is a read-only status query; no side effects on the platform.

std::optional<SmuMsg> PciScan::smu_query_version(const PciDevice& nb) {
    // Clear response register first
    std::string cfg = "/sys/bus/pci/devices/" + bdf_str(nb) + "/config";
    std::fstream f(cfg, std::ios::in | std::ios::out | std::ios::binary);
    if (!f) {
        std::cerr << "[smu] cannot open NB config: " << strerror(errno) << "\n";
        return std::nullopt;
    }

    auto write32 = [&](uint32_t off, uint32_t val) {
        f.seekp(off);
        f.write(reinterpret_cast<char*>(&val), 4);
        f.flush();
    };
    auto read32 = [&](uint32_t off) -> uint32_t {
        uint32_t v = 0;
        f.seekg(off);
        f.read(reinterpret_cast<char*>(&v), 4);
        return v;
    };

    // Reset response
    write32(SMU_RSP, 0x00);
    // Set arg
    write32(SMU_ARG0, 0x00);
    // Send msg 0x01
    write32(SMU_MSG_IDX, 0x01);

    // Poll response (max 1000 reads)
    uint32_t rsp = 0;
    for (int i = 0; i < 1000; ++i) {
        rsp = read32(SMU_RSP);
        if (rsp != 0) break;
    }

    uint32_t ver = read32(SMU_ARG0);
    return SmuMsg{ 0x01, ver, rsp };
}

} // namespace am5
