#include "binary_stack.hpp"
#include <stdexcept>
#include <cstring>

namespace am5 {

BinaryStack::BinaryStack(size_t capacity) : cap_(capacity) {}

void BinaryStack::push(ProbeEntry entry) {
    std::lock_guard<std::mutex> lk(mtx_);
    if (buf_.size() >= cap_)
        buf_.pop_front(); // drop oldest on overflow
    buf_.push_back(std::move(entry));
}

std::optional<ProbeEntry> BinaryStack::pop() {
    std::lock_guard<std::mutex> lk(mtx_);
    if (buf_.empty()) return std::nullopt;
    auto e = std::move(buf_.back());
    buf_.pop_back();
    return e;
}

std::optional<ProbeEntry> BinaryStack::peek() const {
    std::lock_guard<std::mutex> lk(mtx_);
    if (buf_.empty()) return std::nullopt;
    return buf_.back();
}

void BinaryStack::push_range(uint64_t base, uint64_t top,
                              uint32_t step, uint32_t probe_type) {
    for (uint64_t addr = base; addr <= top; addr += step) {
        push({ addr, probe_type, 0, {} });
    }
}

bool BinaryStack::empty() const {
    std::lock_guard<std::mutex> lk(mtx_);
    return buf_.empty();
}

size_t BinaryStack::size() const {
    std::lock_guard<std::mutex> lk(mtx_);
    return buf_.size();
}

void BinaryStack::clear() {
    std::lock_guard<std::mutex> lk(mtx_);
    buf_.clear();
}

void BinaryStack::each(std::function<void(const ProbeEntry&)> fn) const {
    std::lock_guard<std::mutex> lk(mtx_);
    for (const auto& e : buf_) fn(e);
}

// Binary serialization layout:
// [4 bytes magic] [4 bytes count] for each entry:
//   [8 bytes addr] [4 bytes probe_type] [4 bytes payload_len] [payload_len bytes]

static constexpr uint32_t MAGIC = 0x414D3542; // AM5B

std::vector<uint8_t> BinaryStack::serialize() const {
    std::lock_guard<std::mutex> lk(mtx_);
    std::vector<uint8_t> out;

    auto write32 = [&](uint32_t v) {
        out.insert(out.end(), reinterpret_cast<uint8_t*>(&v),
                               reinterpret_cast<uint8_t*>(&v) + 4);
    };
    auto write64 = [&](uint64_t v) {
        out.insert(out.end(), reinterpret_cast<uint8_t*>(&v),
                               reinterpret_cast<uint8_t*>(&v) + 8);
    };

    write32(MAGIC);
    write32(static_cast<uint32_t>(buf_.size()));
    for (const auto& e : buf_) {
        write64(e.target_addr);
        write32(e.probe_type);
        write32(static_cast<uint32_t>(e.payload.size()));
        out.insert(out.end(), e.payload.begin(), e.payload.end());
    }
    return out;
}

void BinaryStack::deserialize(const std::vector<uint8_t>& blob) {
    if (blob.size() < 8) throw std::runtime_error("blob too small");

    uint32_t magic;
    std::memcpy(&magic, blob.data(), 4);
    if (magic != MAGIC) throw std::runtime_error("bad magic");

    uint32_t count;
    std::memcpy(&count, blob.data() + 4, 4);

    std::lock_guard<std::mutex> lk(mtx_);
    buf_.clear();

    size_t off = 8;
    for (uint32_t i = 0; i < count; ++i) {
        if (off + 16 > blob.size()) break;
        ProbeEntry e{};
        std::memcpy(&e.target_addr,  blob.data() + off,     8); off += 8;
        std::memcpy(&e.probe_type,   blob.data() + off,     4); off += 4;
        std::memcpy(&e.length,       blob.data() + off,     4); off += 4;
        if (off + e.length > blob.size()) break;
        e.payload.assign(blob.data() + off, blob.data() + off + e.length);
        off += e.length;
        buf_.push_back(std::move(e));
    }
}

} // namespace am5
