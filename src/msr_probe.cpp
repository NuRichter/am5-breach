#include "msr_probe.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <sstream>

namespace am5 {

MsrProbe::MsrProbe(int cpu_core) : core_(cpu_core) {}

MsrProbe::~MsrProbe() { close(); }

bool MsrProbe::open() {
    std::string path = "/dev/cpu/" + std::to_string(core_) + "/msr";
    fd_ = ::open(path.c_str(), O_RDONLY);
    if (fd_ < 0) {
        std::cerr << "[msr] open failed: " << strerror(errno)
                  << " (run as root, modprobe msr)\n";
        return false;
    }
    return true;
}

void MsrProbe::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

std::optional<uint64_t> MsrProbe::read(uint32_t addr) {
    if (fd_ < 0) return std::nullopt;
    uint64_t val = 0;
    ssize_t n = pread(fd_, &val, sizeof(val), static_cast<off_t>(addr));
    if (n != sizeof(val)) return std::nullopt;
    return val;
}

std::vector<MsrResult> MsrProbe::scan(uint32_t from, uint32_t to, uint32_t step) {
    std::vector<MsrResult> out;
    for (uint32_t addr = from; addr <= to; addr += step) {
        auto v = read(addr);
        out.push_back({ addr, v.value_or(0), v.has_value() });
    }
    return out;
}

std::vector<MsrResult> MsrProbe::scan_known_amd() {
    std::vector<MsrResult> out;
    for (uint32_t addr : KNOWN_MSRS) {
        auto v = read(addr);
        out.push_back({ addr, v.value_or(0), v.has_value() });
    }
    return out;
}

void MsrProbe::dump_platform_config() {
    struct Entry { uint32_t addr; const char* name; };
    static const Entry entries[] = {
        { 0xC0010010, "HWCR       " },
        { 0xC0010015, "SYS_CFG    " },
        { 0xC001001A, "TOP_MEM    " },
        { 0xC001001D, "TOP_MEM2   " },
        { 0xC0010030, "PATCH_LEVEL" },
        { 0xC0010111, "SMM_BASE   " },
        { 0xC0010140, "PSTATE_CTL " },
        { 0xC0010141, "PSTATE_STS " },
        { 0xC0011020, "DE_CFG     " },
        { 0xC001102B, "DC_CFG     " },
    };

    std::cout << "[platform config]\n";
    for (const auto& e : entries) {
        auto v = read(e.addr);
        std::cout << "  " << e.name
                  << " [0x" << std::hex << std::setw(8) << std::setfill('0') << e.addr << "]"
                  << "  =  ";
        if (v)
            std::cout << "0x" << std::setw(16) << std::setfill('0') << *v << "\n";
        else
            std::cout << "<not readable>\n";
    }
    std::cout << std::dec;
}

} // namespace am5
