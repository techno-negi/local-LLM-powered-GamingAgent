// agent/capture/ICaptureSource.h
#pragma once
#include "agent/core/Types.h"
#include <functional>

namespace agent {

// Pull-based capture. Implementations may block or return nullptr
// when no new frame is available (e.g., stream stalled).
class ICaptureSource {
public:
    virtual ~ICaptureSource() = default;

    virtual bool initialize(const AgentConfig& cfg) = 0;

    // Returns the next available frame, or nullptr if no frame is ready.
    // The caller owns the returned Frame.
    virtual std::unique_ptr<Frame> nextFrame() = 0;

    virtual void shutdown() = 0;

    // Optional: expose a callback mode for push-based streams.
    using FrameCallback = std::function<void(std::unique_ptr<Frame>)>;
    virtual void setFrameCallback(FrameCallback cb) { (void)cb; }
};

} // namespace agent