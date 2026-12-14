// agent/learning/ReplayBuffer.h
#pragma once
#include "agent/core/Types.h"
#include "agent/perception/IPerception.h"
#include <deque>
#include <mutex>

namespace agent {

struct Transition {
    Observation obs;
    std::vector<Action> actions;
    float reward{0.f};
    Observation nextObs;
    bool terminal{false};
    Timestamp timestamp{};
};

class ReplayBuffer {
public:
    explicit ReplayBuffer(size_t capacity = 100'000);

    void push(Transition t);
    bool sample(size_t batchSize, std::vector<Transition>& outBatch);

    size_t size() const;
    void save(const std::string& path) const;   // local persistence
    bool load(const std::string& path);

private:
    std::deque<Transition> buffer_;
    mutable std::mutex mutex_;
    size_t capacity_;
};

} // namespace agent