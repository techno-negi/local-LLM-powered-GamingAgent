// agent/action/SendInputSink.h
#pragma once
#include "agent/action/IActionSink.h"

namespace agent {

class SendInputSink final : public IActionSink {
public:
    bool initialize(const AgentConfig& cfg) override;
    bool execute(const std::vector<Action>& actions) override;
    void reset() override;

private:
    bool handleKey(const Action& a);
    bool handleMouse(const Action& a);
    bool handleGamepad(const Action& a); // via XInput, optional
};

} // namespace agent