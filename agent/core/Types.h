// agent/core/Types.h
#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <memory>
#include <chrono>

namespace agent {

using Timestamp = std::chrono::steady_clock::time_point;
using FrameId   = uint64_t;

// A single observation coming from the stream.
struct Frame {
    FrameId        id{0};
    Timestamp      timestamp{};
    uint32_t       width{0};
    uint32_t       height{0};
    uint32_t       stride{0};          // bytes per row
    std::vector<uint8_t> pixels;       // BGRA / RGB, owned
};

// Action space is deliberately generic so the same sink works for
// keyboard/mouse, gamepad, or memory writes.
enum class ActionType : uint8_t {
    NoOp = 0,
    KeyDown,
    KeyUp,
    MouseMove,      // relative or absolute, backend-defined
    MouseButtonDown,
    MouseButtonUp,
    GamepadAxis,
    GamepadButton,
    MemoryWrite     // optional: direct game-memory action
};

struct Action {
    ActionType type{ActionType::NoOp};
    uint32_t   code{0};       // VK code, button id, axis id, etc.
    float      value{0.f};    // magnitude / position
    int32_t    dx{0};         // for relative mouse
    int32_t    dy{0};
    uint64_t   targetAddress{0}; // for MemoryWrite
    std::vector<uint8_t> payload; // optional raw bytes
};

struct AgentConfig {
    std::string captureBackend{"desktop_duplication"};
    std::string modelPath;               // .onnx, .pt, etc.
    std::string replayPath;              // local storage path
    uint32_t    decisionHz{30};         // control frequency
    bool        enableLearning{true};
    bool        enableMemoryRead{false}; // requires explicit opt-in
};

} // namespace agent