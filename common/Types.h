#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

namespace agentic {

using Json = nlohmann::json;

// ---------------------------------------------------------------------------
// Identifiers & time
// ---------------------------------------------------------------------------

using ConversationId = std::string;   ///< UUID string
using MessageId      = std::int64_t;  ///< storage row id (0 = not yet persisted)
using MemoryId       = std::int64_t;  ///< storage row id (0 = not yet persisted)

using Clock     = std::chrono::system_clock;
using Timestamp = Clock::time_point;

inline Timestamp now() { return Clock::now(); }

/// Generates a random RFC-4122 v4 UUID string. (defined in Types.cpp)
std::string make_uuid();

// ---------------------------------------------------------------------------
// Cancellation (cooperative; copies share the same flag)
// ---------------------------------------------------------------------------

class CancellationToken {
public:
    CancellationToken() : flag_(std::make_shared<std::atomic<bool>>(false)) {}

    void cancel() noexcept { flag_->store(true, std::memory_order_relaxed); }
    bool is_cancelled() const noexcept { return flag_->load(std::memory_order_relaxed); }

private:
    std::shared_ptr<std::atomic<bool>> flag_;
};

// ---------------------------------------------------------------------------
// Chat / tool-calling primitives
// ---------------------------------------------------------------------------

enum class Role { System, User, Assistant, Tool };

std::string_view          to_string(Role r) noexcept;
std::optional<Role>       role_from_string(std::string_view s) noexcept;

/// A tool invocation requested by the model.
struct ToolCall {
    std::string id;                          ///< unique per call (links ToolResult back)
    std::string name;
    Json        arguments = Json::object();
};

/// Outcome of executing a ToolCall.
struct ToolResult {
    std::string call_id;
    std::string name;
    Json        content  = nullptr;          ///< any JSON; serialised into the prompt
    bool        is_error = false;
};

/// Declarative description of a tool (OpenAI/MCP-style JSON Schema parameters).
struct ToolSpec {
    std::string name;
    std::string description;
    Json        parameters_schema = Json::object();
};

struct Message {
    MessageId   id = 0;
    Role        role = Role::User;
    std::string content;

    // Role::Assistant — tool calls the model asked for.
    std::vector<ToolCall> tool_calls;

    // Role::Tool — which call this message answers.
    std::string tool_call_id;
    std::string name;                        ///< tool name (Role::Tool) or speaker label

    Timestamp   created_at{};
    Json        metadata = Json::object();

    static Message system(std::string text)    { Message m; m.role = Role::System;    m.content = std::move(text); return m; }
    static Message user(std::string text)      { Message m; m.role = Role::User;      m.content = std::move(text); return m; }
    static Message assistant(std::string text) { Message m; m.role = Role::Assistant; m.content = std::move(text); return m; }
};

// ---------------------------------------------------------------------------
// Generation bookkeeping
// ---------------------------------------------------------------------------

enum class FinishReason { Stop, Length, ToolCalls, Cancelled, Error };

std::string_view to_string(FinishReason r) noexcept;

struct TokenUsage {
    std::uint32_t prompt_tokens     = 0;
    std::uint32_t completion_tokens = 0;
    std::uint32_t total() const noexcept { return prompt_tokens + completion_tokens; }

    TokenUsage& operator+=(const TokenUsage& o) noexcept {
        prompt_tokens += o.prompt_tokens;
        completion_tokens += o.completion_tokens;
        return *this;
    }
};

// ---------------------------------------------------------------------------
// nlohmann ADL hooks (defined in Types.cpp)
// ---------------------------------------------------------------------------

void to_json(Json& j, const ToolCall& v);
void from_json(const Json& j, ToolCall& v);
void to_json(Json& j, const ToolResult& v);
void from_json(const Json& j, ToolResult& v);
void to_json(Json& j, const ToolSpec& v);
void from_json(const Json& j, ToolSpec& v);
void to_json(Json& j, const Message& v);
void from_json(const Json& j, Message& v);

} // namespace agentic
