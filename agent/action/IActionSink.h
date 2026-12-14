// agent/action/IActionSink.h
#pragma once
#include "agent/core/Types.h"

namespace agent {

class IActionSink {
public:
    virtual ~IActionSink() = default;

    virtual bool initialize(const AgentConfig& cfg) = 0;

    // Execute one or more actions atomically (best effort).
    // Return false if the backend rejected the batch.
    virtual bool execute(const std::vector<Action>& actions) = 0;

    virtual void reset() = 0;
};

} // namespace agent