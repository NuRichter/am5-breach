#pragma once
#include "types.hpp"

namespace am5 {

// Enumerate standard, extended, and undocumented CPUID leaves.
// Validates this is Zen 5 before probing sensitive leaves.

class CpuidProbe {
public:
    struct Info {
        uint32_t family, model, stepping;
        bool     is_zen5;
        std::string brand;
    };

    static Info            identify();
    static CpuidResult     query(uint32_t leaf, uint32_t subleaf = 0);
    static bool            is_zen5();

    // Enumerate all valid standard leaves 0..max
    static std::vector<CpuidResult> scan_basic();

    // Enumerate extended leaves 0x80000000..max
    static std::vector<CpuidResult> scan_extended();

    // Probe undocumented leaves in given range (brute force)
    static std::vector<CpuidResult> scan_undocumented(uint32_t from, uint32_t to);

    // Dump cache topology (leaf 4 / leaf 0x8000001D)
    static void dump_cache_topology();

    // Dump SVM / SEV leaves (0x8000000A, 0x8000001F)
    static std::vector<CpuidResult> dump_svm_sev();

private:
    static void raw_cpuid(uint32_t leaf, uint32_t subleaf,
                          uint32_t& eax, uint32_t& ebx,
                          uint32_t& ecx, uint32_t& edx);
};

} // namespace am5
