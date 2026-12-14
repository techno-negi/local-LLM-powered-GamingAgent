// agent/learning/ILearner.h
#pragma once
#include "agent/learning/ReplayBuffer.h"

namespace agent {

class ILearner {
public:
    virtual ~ILearner() = default;

    virtual bool initialize(const AgentConfig& cfg) = 0;

    // Called periodically; may be asynchronous.
    virtual void update(const ReplayBuffer& buffer) = 0;

    // Persist model weights to local disk.
    virtual bool saveCheckpoint(const std::string& path) = 0;
    virtual bool loadCheckpoint(const std::string& path) = 0;
};

} // namespace agent