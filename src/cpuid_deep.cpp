#include "cpuid_deep.hpp"
#include <cpuid.h>
#include <cstring>
#include <iostream>
#include <iomanip>

namespace am5 {

void CpuidProbe::raw_cpuid(uint32_t leaf, uint32_t subleaf,
                            uint32_t& eax, uint32_t& ebx,
                            uint32_t& ecx, uint32_t& edx) {
    __get_cpuid_count(leaf, subleaf, &eax, &ebx, &ecx, &edx);
}

CpuidResult CpuidProbe::query(uint32_t leaf, uint32_t subleaf) {
    CpuidResult r{ leaf, subleaf, 0, 0, 0, 0 };
    raw_cpuid(leaf, subleaf, r.eax, r.ebx, r.ecx, r.edx);
    return r;
}

CpuidProbe::Info CpuidProbe::identify() {
    Info info{};

    // Leaf 0: max basic, vendor string
    uint32_t max_basic, ebx, ecx, edx;
    raw_cpuid(0, 0, max_basic, ebx, ecx, edx);

    char vendor[13]{};
    std::memcpy(vendor + 0, &ebx, 4);
    std::memcpy(vendor + 4, &edx, 4);
    std::memcpy(vendor + 8, &ecx, 4);

    // Leaf 1: family/model/stepping
    uint32_t eax1;
    raw_cpuid(1, 0, eax1, ebx, ecx, edx);

    uint32_t base_family = (eax1 >> 8)  & 0xF;
    uint32_t ext_family  = (eax1 >> 20) & 0xFF;
    uint32_t base_model  = (eax1 >> 4)  & 0xF;
    uint32_t ext_model   = (eax1 >> 16) & 0xF;

    info.family   = base_family + ext_family;
    info.model    = (ext_model << 4) | base_model;
    info.stepping = eax1 & 0xF;
    info.is_zen5  = (info.family == ZEN5_FAMILY &&
                     info.model  >= ZEN5_MODEL_MIN &&
                     info.model  <= ZEN5_MODEL_MAX);

    // Brand string: leaves 0x80000002-4
    char brand[49]{};
    for (int i = 0; i < 3; ++i) {
        uint32_t a, b, c, d;
        raw_cpuid(0x80000002 + i, 0, a, b, c, d);
        std::memcpy(brand + i * 16 + 0,  &a, 4);
        std::memcpy(brand + i * 16 + 4,  &b, 4);
        std::memcpy(brand + i * 16 + 8,  &c, 4);
        std::memcpy(brand + i * 16 + 12, &d, 4);
    }
    info.brand = brand;
    return info;
}

bool CpuidProbe::is_zen5() {
    return identify().is_zen5;
}

std::vector<CpuidResult> CpuidProbe::scan_basic() {
    uint32_t max_leaf, b, c, d;
    raw_cpuid(0, 0, max_leaf, b, c, d);
    max_leaf = std::min(max_leaf, CPUID_MAX_BASIC);

    std::vector<CpuidResult> results;
    results.reserve(max_leaf + 1);
    for (uint32_t l = 0; l <= max_leaf; ++l)
        results.push_back(query(l));
    return results;
}

std::vector<CpuidResult> CpuidProbe::scan_extended() {
    uint32_t max_ext, b, c, d;
    raw_cpuid(0x80000000, 0, max_ext, b, c, d);
    max_ext = std::min(max_ext, CPUID_MAX_EXT);

    std::vector<CpuidResult> results;
    for (uint32_t l = 0x80000000; l <= max_ext; ++l)
        results.push_back(query(l));
    return results;
}

std::vector<CpuidResult> CpuidProbe::scan_undocumented(uint32_t from, uint32_t to) {
    std::vector<CpuidResult> results;
    // Filter: zero response almost certainly unsupported
    for (uint32_t l = from; l <= to; ++l) {
        auto r = query(l);
        if (r.eax || r.ebx || r.ecx || r.edx)
            results.push_back(r);
    }
    return results;
}

void CpuidProbe::dump_cache_topology() {
    std::cout << "[cache topology - leaf 0x8000001D]\n";
    for (uint32_t sub = 0; sub < 16; ++sub) {
        auto r = query(0x8000001D, sub);
        uint8_t cache_type = r.eax & 0x1F;
        if (cache_type == 0) break;
        uint32_t level = (r.eax >> 5) & 0x7;
        uint32_t line_sz = (r.ebx & 0xFFF) + 1;
        uint32_t partitions = ((r.ebx >> 12) & 0x3FF) + 1;
        uint32_t ways = ((r.ebx >> 22) & 0x3FF) + 1;
        uint32_t sets = r.ecx + 1;
        uint32_t size_kb = (line_sz * partitions * ways * sets) / 1024;
        std::cout << "  L" << level
                  << " type=" << (int)cache_type
                  << " size=" << size_kb << "KB\n";
    }
}

std::vector<CpuidResult> CpuidProbe::dump_svm_sev() {
    std::vector<CpuidResult> out;
    // 0x8000000A: SVM features
    out.push_back(query(0x8000000A));
    // 0x8000001F: Secure Encryption
    out.push_back(query(0x8000001F));
    // 0x80000020: Secure TSC (Zen 5)
    out.push_back(query(0x80000020));
    return out;
}

} // namespace am5
