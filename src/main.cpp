#include "types.hpp"
#include "binary_stack.hpp"
#include "cpuid_deep.hpp"
#include "msr_probe.hpp"
#include "pci_scan.hpp"

#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <ctime>

namespace fs = std::filesystem;
using namespace am5;

static void print_hex(const std::vector<uint8_t>& data, size_t cols = 16) {
    for (size_t i = 0; i < data.size(); ++i) {
        if (i && i % cols == 0) std::cout << "\n";
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << (int)data[i] << " ";
    }
    std::cout << std::dec << "\n";
}

static void banner() {
    std::cout <<
        "  am5-breach :: Zen 5 platform inspection\n"
        "  Ryzen 5 9600X / AM5 / Granite Ridge\n"
        "  read-only audit -- Arch Linux only\n\n";
}

static void dump_cpuid(BinaryStack& stack) {
    auto info = CpuidProbe::identify();
    std::cout << "[cpu id]\n"
              << "  family   : 0x" << std::hex << info.family << "\n"
              << "  model    : 0x" << info.model << "\n"
              << "  stepping : 0x" << info.stepping << "\n"
              << "  zen5     : " << (info.is_zen5 ? "yes" : "no") << "\n"
              << "  brand    : " << info.brand << "\n\n" << std::dec;

    if (!info.is_zen5) {
        std::cerr << "[!] not Zen 5 -- results may be inaccurate\n";
    }

    std::cout << "[basic leaves]\n";
    for (auto& r : CpuidProbe::scan_basic()) {
        std::cout << "  leaf=0x" << std::hex << std::setw(8) << std::setfill('0') << r.leaf
                  << "  eax=" << std::setw(8) << r.eax
                  << " ebx=" << std::setw(8) << r.ebx
                  << " ecx=" << std::setw(8) << r.ecx
                  << " edx=" << std::setw(8) << r.edx << "\n";
        stack.push({ r.leaf, 0x1, 16, {} });
    }
    std::cout << std::dec << "\n";

    std::cout << "[extended leaves]\n";
    for (auto& r : CpuidProbe::scan_extended()) {
        std::cout << "  leaf=0x" << std::hex << std::setw(8) << std::setfill('0') << r.leaf
                  << "  eax=" << std::setw(8) << r.eax
                  << " ebx=" << std::setw(8) << r.ebx
                  << " ecx=" << std::setw(8) << r.ecx
                  << " edx=" << std::setw(8) << r.edx << "\n";
    }
    std::cout << std::dec << "\n";

    std::cout << "[svm / sev leaves]\n";
    for (auto& r : CpuidProbe::dump_svm_sev()) {
        std::cout << "  leaf=0x" << std::hex << std::setw(8) << std::setfill('0') << r.leaf
                  << "  eax=" << std::setw(8) << r.eax
                  << " ebx=" << std::setw(8) << r.ebx
                  << " ecx=" << std::setw(8) << r.ecx
                  << " edx=" << std::setw(8) << r.edx << "\n";
    }
    std::cout << std::dec << "\n";

    CpuidProbe::dump_cache_topology();
    std::cout << "\n";

    std::cout << "[undocumented basic probe 0x21..0x2F]\n";
    auto undoc = CpuidProbe::scan_undocumented(0x21, 0x2F);
    if (undoc.empty()) std::cout << "  (none responded)\n";
    for (auto& r : undoc)
        std::cout << "  leaf=0x" << std::hex << r.leaf << "  eax=" << r.eax << "\n";
    std::cout << std::dec << "\n";
}

static void dump_msrs(BinaryStack& stack) {
    MsrProbe msr(0);
    if (!msr.open()) return;

    std::cout << "[amd known msrs]\n";
    for (auto& r : msr.scan_known_amd()) {
        std::cout << "  0x" << std::hex << std::setw(8) << std::setfill('0') << r.addr
                  << " : ";
        if (r.readable)
            std::cout << "0x" << std::setw(16) << std::setfill('0') << r.value;
        else
            std::cout << "<gp fault>";
        std::cout << "\n";

        if (r.readable)
            stack.push({ r.addr, 0x2, 8, {} });
    }
    std::cout << std::dec << "\n";

    msr.dump_platform_config();
    std::cout << "\n";
}

static void dump_pci(BinaryStack& stack) {
    std::cout << "[amd pci devices]\n";
    for (auto& d : PciScan::enumerate_amd()) {
        std::cout << "  " << std::hex << std::setw(2) << std::setfill('0') << (int)d.bus
                  << ":" << std::setw(2) << (int)d.dev << "." << (int)d.func
                  << "  vid=0x" << std::setw(4) << d.vendor_id
                  << " did=0x" << std::setw(4) << d.device_id
                  << "\n";
        stack.push({ ((uint64_t)d.bus << 16) | ((uint64_t)d.dev << 8) | d.func,
                     0x4, 256, {} });
    }
    std::cout << std::dec << "\n";

    auto psp = PciScan::find_psp();
    if (psp) {
        std::cout << "[psp device found: " << std::hex
                  << std::setw(2) << std::setfill('0') << (int)psp->bus
                  << ":" << std::setw(2) << (int)psp->dev << "." << (int)psp->func
                  << "]\n";
        auto cfg = PciScan::dump_config_space(*psp);
        std::cout << "[psp config space (256 bytes)]\n";
        print_hex(cfg);
        std::cout << std::dec << "\n";
    } else {
        std::cout << "[psp] device 0x" << std::hex << PSP_DEV_ID_GR
                  << " not found (may need iommu=off or kernel param)\n\n" << std::dec;
    }

    auto nb = PciScan::find_northbridge();
    if (nb) {
        std::cout << "[northbridge D18F0]\n";
        auto v = PciScan::smu_query_version(*nb);
        if (v)
            std::cout << "  smu bios_if_version = 0x" << std::hex << v->arg
                      << "  rsp=0x" << v->resp << std::dec << "\n\n";
        else
            std::cout << "  smu query failed\n\n";
    }
}

static void save_blob(const BinaryStack& stack, const std::string& out_dir) {
    fs::create_directories(out_dir);
    auto now    = std::chrono::system_clock::now();
    auto ts     = std::chrono::system_clock::to_time_t(now);
    std::ostringstream fname;
    fname << out_dir << "/probe_" << ts << ".bin";

    auto blob = stack.serialize();
    std::ofstream f(fname.str(), std::ios::binary);
    f.write(reinterpret_cast<char*>(blob.data()), blob.size());
    std::cout << "[saved] " << fname.str()
              << " (" << blob.size() << " bytes, "
              << stack.size() << " entries)\n";
}

int main(int argc, char* argv[]) {
    banner();

    bool do_cpuid = true, do_msr = true, do_pci = true;
    std::string out_dir = "data";

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--no-cpuid") do_cpuid = false;
        else if (a == "--no-msr")   do_msr   = false;
        else if (a == "--no-pci")   do_pci   = false;
        else if (a == "--out" && i + 1 < argc) out_dir = argv[++i];
    }

    BinaryStack stack(4096);

    if (do_cpuid) dump_cpuid(stack);
    if (do_msr)   dump_msrs(stack);
    if (do_pci)   dump_pci(stack);

    std::cout << "[stack] " << stack.size() << " probe entries queued\n";
    save_blob(stack, out_dir);

    return 0;
}
