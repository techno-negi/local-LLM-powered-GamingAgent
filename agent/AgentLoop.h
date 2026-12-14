#pragma once

#include <chrono>
#include <cstddef>
#include <future>
#include <memory>
#include <string>
#include <vector>
#include "common/Result.h"
#include "common/Types.h"
#include "inference/LLMEngine.h"   // SamplingParams

namespace agentic::agent   { class ToolRegistry; class ContextBuilder; }
namespace agentic::storage { class IConversationStore; class IAgentStateStore; }

namespace agentic::agent {

enum class AgentState { Idle, Thinking, ExecutingTools, Cancelling, Failed };

std::string_view to_string(AgentState s) noexcept;

struct AgentLoopOptions {
    int                       max_iterations          = 8;   ///< model<->tool round-trips per turn
    int                       max_tool_calls_per_turn = 8;
    std::chrono::milliseconds tool_timeout{30000};
    bool                      parallel_tool_calls     = false;
    bool                      persist_checkpoints     = true; ///< write AgentCheckpoint each iteration
    inference::SamplingParams sampling;
};

struct TurnResult {
    Message                final_message;     ///< last assistant message
    std::vector<Message>   new_messages;      ///< everything appended this turn (assistant + tool)
    TokenUsage             usage;
    int                    iterations = 0;
    FinishReason           finish_reason = FinishReason::Stop;
};

/// Observer for UIs / transports. All callbacks default to no-ops.
/// Callbacks run on the thread executing the turn: keep them fast, never block.
class AgentObserver {
public:
    virtual ~AgentObserver() = default;

    virtual void on_state_changed(AgentState /*state*/) {}
    virtual void on_turn_started(const ConversationId&, const Message& /*user_message*/) {}
    virtual void on_token(const ConversationId&, std::string_view /*piece*/) {}
    virtual void on_tool_call(const ConversationId&, const ToolCall&) {}
    virtual void on_tool_result(const ConversationId&, const ToolResult&) {}
    virtual void on_turn_finished(const ConversationId&, const TurnResult&) {}
    virtual void on_error(const ConversationId&, const Error&) {}
};

/// The agent runtime: prompt -> generate -> (parse tool calls -> execute -> repeat) -> reply.
/// One turn runs at a time (the engine is single-threaded); concurrent callers queue.
class AgentLoop {
public:
    struct Dependencies {
        std::shared_ptr<inference::LLMEngine>        engine;
        std::shared_ptr<ToolRegistry>                tools;
        std::shared_ptr<ContextBuilder>              context;
        std::shared_ptr<storage::IConversationStore> conversations;
        std::shared_ptr<storage::IAgentStateStore>   state;          ///< optional (checkpoints)
    };

    AgentLoop(Dependencies deps, AgentLoopOptions options);
    ~AgentLoop();

    AgentLoop(const AgentLoop&)            = delete;
    AgentLoop& operator=(const AgentLoop&) = delete;

    /// Blocking turn. Persists the user message, assistant messages and tool results.
    Result<TurnResult> run_turn(const ConversationId&  conversation,
                                std::string            user_input,
                                const CancellationToken& cancel = {});

    /// Same, on a worker thread.
    std::future<Result<TurnResult>> run_turn_async(const ConversationId&  conversation,
                                                   std::string            user_input,
                                                   const CancellationToken& cancel = {});

    /// Resume an interrupted turn from its last durable checkpoint.
    Result<TurnResult> resume(const ConversationId& conversation,
                              const CancellationToken& cancel = {});

    /// Request cancellation of the turn currently running (if any).
    void cancel_current() noexcept;

    AgentState state() const noexcept;

    /// Observers are held weakly; expired ones are dropped automatically.
    void add_observer(const std::shared_ptr<AgentObserver>& observer);
    void remove_observer(const AgentObserver* observer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::agent
