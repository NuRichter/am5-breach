#pragma once
#include "types.hpp"
#include <stack>
#include <deque>
#include <mutex>
#include <functional>

namespace am5 {

// A typed binary probe stack: enqueue probes, drain results.
// Thread-safe. Stores raw byte payloads per probe entry.

struct ProbeEntry {
    uint64_t  target_addr;
    uint32_t  probe_type;   // bitmask: 0x1=CPUID 0x2=MSR 0x4=PCI 0x8=SMU
    uint32_t  length;
    std::vector<uint8_t> payload;
};

class BinaryStack {
public:
    explicit BinaryStack(size_t capacity = 1024);

    void push(ProbeEntry entry);
    std::optional<ProbeEntry> pop();
    std::optional<ProbeEntry> peek() const;

    void push_range(uint64_t base, uint64_t top, uint32_t step, uint32_t probe_type);

    bool  empty()    const;
    size_t size()    const;
    void  clear();

    // Drain all entries into a flat binary blob for file output
    std::vector<uint8_t> serialize() const;
    void                 deserialize(const std::vector<uint8_t>& blob);

    // Walk without consuming
    void each(std::function<void(const ProbeEntry&)> fn) const;

private:
    mutable std::mutex    mtx_;
    std::deque<ProbeEntry> buf_;
    size_t                cap_;
};

} // namespace am5
