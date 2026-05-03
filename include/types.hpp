#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace am5 {

struct CpuidResult {
    uint32_t leaf;
    uint32_t subleaf;
    uint32_t eax, ebx, ecx, edx;
};

struct MsrResult {
    uint32_t addr;
    uint64_t value;
    bool readable;
};

struct PciDevice {
    uint8_t  bus, dev, func;
    uint16_t vendor_id, device_id;
    uint8_t  class_code, subclass;
};

struct SmuMsg {
    uint32_t msg;
    uint32_t arg;
    uint32_t resp;
};

struct ProbeResult {
    enum class Type { CPUID, MSR, PCI, SMU, PSP } type;
    uint64_t addr;
    std::vector<uint8_t> raw;
    std::string tag;
};

// Zen 5 / Granite Ridge identifiers
constexpr uint32_t ZEN5_FAMILY    = 0x1A;
constexpr uint32_t ZEN5_MODEL_MIN = 0x20;
constexpr uint32_t ZEN5_MODEL_MAX = 0x2F;

// AMD vendor
constexpr uint32_t AMD_VENDOR_ID  = 0x1022;

// PCI config space
constexpr uint32_t PCI_CFG_ADDR   = 0xCF8;
constexpr uint32_t PCI_CFG_DATA   = 0xCFC;

// SMU PCI BDF for Zen 5
constexpr uint8_t  SMU_BUS        = 0x00;
constexpr uint8_t  SMU_DEV        = 0x00;
constexpr uint8_t  SMU_FUNC       = 0x00;

// SMU index/data registers in PCI config
constexpr uint32_t SMU_MSG_IDX    = 0xB8;
constexpr uint32_t SMU_MSG_DATA   = 0xBC;
constexpr uint32_t SMU_ARG0      = 0x98;
constexpr uint32_t SMU_RSP       = 0x9C;

// PSP device IDs on Granite Ridge
constexpr uint16_t PSP_DEV_ID_GR  = 0x14CA;

// MSR range of interest
constexpr uint32_t MSR_AMD_BASE   = 0xC0000000;
constexpr uint32_t MSR_AMD_TOP    = 0xC001FFFF;

// CPUID leaf caps
constexpr uint32_t CPUID_MAX_BASIC  = 0x00000020;
constexpr uint32_t CPUID_MAX_EXT    = 0x8000002A;

} // namespace am5
