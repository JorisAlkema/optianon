#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace optianon {

// Open-addressing hash map from a 64-bit key to an int count (class sizes).
// Entries are never erased; a count may drop to zero.
class FlatCountMap {
  public:
    FlatCountMap() { clear(); }

    void clear() {
        slots_.assign(16, Slot{});
        size_ = 0;
    }

    int find(std::uint64_t key) const {
        return slots_[slotFor(key)].count;
    }

    int &operator[](std::uint64_t key) {
        if (2 * (size_ + 1) > slots_.size()) {
            rehash(2 * slots_.size());
        }
        Slot &entry = slots_[slotFor(key)];
        if (entry.key == kEmpty) {
            entry.key = key;
            ++size_;
        }
        return entry.count;
    }

    template <typename Function>
    void forEach(Function function) const {
        for (const Slot &entry : slots_) {
            if (entry.key != kEmpty) {
                function(entry.key, entry.count);
            }
        }
    }

  private:
    // No ego state packs to all ones: that would need degree 2^32 - 1.
    static constexpr std::uint64_t kEmpty = ~static_cast<std::uint64_t>(0);

    struct Slot {
        std::uint64_t key = kEmpty;
        int count = 0;
    };

    static std::size_t mix(std::uint64_t value) {
        value ^= value >> 30U;
        value *= 0xbf58476d1ce4e5b9ULL;
        value ^= value >> 27U;
        value *= 0x94d049bb133111ebULL;
        return static_cast<std::size_t>(value ^ (value >> 31U));
    }

    // Stop at the key or the first unused slot; both lookups use the same probe.
    std::size_t slotFor(std::uint64_t key) const {
        const std::size_t mask = slots_.size() - 1;
        std::size_t slot = mix(key) & mask;
        while (slots_[slot].key != key && slots_[slot].key != kEmpty) {
            slot = (slot + 1) & mask;
        }
        return slot;
    }

    void rehash(std::size_t capacity) {
        std::vector<Slot> old = std::move(slots_);
        slots_.assign(capacity, Slot{});
        size_ = 0;
        for (const Slot &entry : old) {
            if (entry.key != kEmpty) {
                (*this)[entry.key] = entry.count;
            }
        }
    }

    std::vector<Slot> slots_;
    std::size_t size_ = 0;
};

}  // namespace optianon
