// agent/perception/IPerception.h
#pragma once
#include "agent/core/Types.h"
#include <vector>

namespace agent {

// Perception turns a raw frame into a compact feature vector or
// structured game-state representation.
struct Observation {
    FrameId id{0};
    std::vector<float> features;      // normalized, model-ready
    // Optional structured fields:
    float playerHealth{-1.f};
    float playerX{0.f}, playerY{0.f};
    // ...
};

class IPerception {
public:
    virtual ~IPerception() = default;

    virtual bool initialize(const AgentConfig& cfg) = 0;

    // Convert a frame into an Observation. Implementations may run
    // a CNN backbone, classical CV, or a hybrid pipeline.
    virtual std::optional<Observation> process(const Frame& frame) = 0;

    virtual void reset() = 0;
};

} // namespace agent