// agent/policy/IPolicy.h
#pragma once
#include "agent/core/Types.h"
#include "agent/perception/IPerception.h"
#include <vector>

namespace agent {

class IPolicy {
public:
    virtual ~IPolicy() = default;

    virtual bool initialize(const AgentConfig& cfg) = 0;

    // Given an observation, produce a distribution or deterministic action.
    virtual std::vector<Action> act(const Observation& obs) = 0;

    // Optional: return log-probabilities for learning.
    virtual std::vector<float> actWithLogProb(
        const Observation& obs,
        std::vector<Action>& outActions) {
        outActions = act(obs);
        return {};
    }

    virtual void reset() = 0;
};

} // namespace agent