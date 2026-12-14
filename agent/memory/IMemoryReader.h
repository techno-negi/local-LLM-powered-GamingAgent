// agent/memory/IMemoryReader.h
#pragma once
#include "agent/core/Types.h"
#include <optional>

namespace agent {

// Read-only interface for obtaining ground-truth game state (health,
// score, position) to use as reward or auxiliary features.
// Implementations must be explicitly enabled and scoped to authorized use.
class IMemoryReader {
public:
    virtual ~IMemoryReader() = default;

    virtual bool attach(const std::string& processName) = 0;
    virtual void detach() = 0;

    virtual std::optional<float> readFloat(uint64_t address) = 0;
    virtual std::optional<int32_t> readInt32(uint64_t address) = 0;
    virtual std::optional<uint64_t> resolvePointer(
        uint64_t base, const std::vector<uint64_t>& offsets) = 0;
};

} // namespace agent