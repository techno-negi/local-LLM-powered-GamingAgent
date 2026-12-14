// agent/core/AgentCore.h
#pragma once
#include "agent/capture/ICaptureSource.h"
#include "agent/perception/IPerception.h"
#include "agent/policy/IPolicy.h"
#include "agent/action/IActionSink.h"
#include "agent/learning/ReplayBuffer.h"
#include "agent/learning/ILearner.h"
#include "agent/memory/IMemoryReader.h"
#include <atomic>
#include <thread>

namespace agent {

class AgentCore {
public:
    AgentCore(AgentConfig cfg,
              std::unique_ptr<ICaptureSource> capture,
              std::unique_ptr<IPerception> perception,
              std::unique_ptr<IPolicy> policy,
              std::unique_ptr<IActionSink> actionSink,
              std::unique_ptr<ILearner> learner = nullptr,
              std::unique_ptr<IMemoryReader> memory = nullptr);

    ~AgentCore();

    bool start();
    void stop();

    // Blocking run loop (alternative to start/stop).
    void run();

private:
    void loop();
    float computeReward(const Observation& obs, const Observation& nextObs);

    AgentConfig cfg_;
    std::unique_ptr<ICaptureSource> capture_;
    std::unique_ptr<IPerception>   perception_;
    std::unique_ptr<IPolicy>       policy_;
    std::unique_ptr<IActionSink>   actionSink_;
    std::unique_ptr<ILearner>      learner_;
    std::unique_ptr<IMemoryReader> memory_;
    ReplayBuffer                   replay_;

    std::atomic<bool> running_{false};
    std::thread       worker_;
};

} // namespace agent