#pragma once
#include "types.hpp"

namespace am5 {

// Read AMD MSRs via /dev/cpu/N/msr.
// Requires: modprobe msr, root access.
// Write ops intentionally omitted -- this is a probe/read tool.

class MsrProbe {
public:
    explicit MsrProbe(int cpu_core = 0);
    ~MsrProbe();

    bool open();
    void close();

    std::optional<uint64_t> read(uint32_t addr);

    // Brute-force scan a range, returns only readable MSRs
    std::vector<MsrResult> scan(uint32_t from, uint32_t to, uint32_t step = 1);

    // Known AMD-specific MSRs for Zen 5
    std::vector<MsrResult> scan_known_amd();

    // Dump HWCR, SYS_CFG, TOP_MEM, IORR, MTRR
    void dump_platform_config();

private:
    int  fd_   = -1;
    int  core_ = 0;

    // Known interesting AMD MSRs
    static constexpr uint32_t KNOWN_MSRS[] = {
        0xC0000080, // EFER
        0xC0000100, // FS_BASE
        0xC0000101, // GS_BASE
        0xC0010010, // HWCR
        0xC0010015, // SYS_CFG
        0xC001001A, // TOP_MEM
        0xC001001D, // TOP_MEM2
        0xC0010020, // PROC_NAME_0
        0xC0010030, // PATCH_LEVEL
        0xC0010111, // SMM_BASE
        0xC0010112, // SMM_TSeg_Base
        0xC0010116, // SMMAddr
        0xC0010117, // SMMMask
        0xC001011A, // OSVW_ID_Length
        0xC001011B, // OSVW_Status
        0xC0010140, // PSTATE_CTL
        0xC0010141, // PSTATE_STS
        0xC0010200, // PERF_CTL_0
        0xC0010201, // PERF_CTR_0
        0xC0011020, // DE_CFG
        0xC0011021, // INT_PENDING_MSG
        0xC0011022, // RESERVED_22 (probe)
        0xC001102A, // BU_CFG
        0xC001102B, // DC_CFG
        0xC001102C, // CU_CFG
    };
};

} // namespace am5
