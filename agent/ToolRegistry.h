#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::agent {

/// Per-invocation context handed to tool handlers.
struct ToolContext {
    ConversationId            conversation_id;
    CancellationToken         cancel;
    std::chrono::milliseconds timeout{30000};
};

/// Lightweight tool: a lambda plus a spec.
using ToolHandler = std::function<Result<Json>(const Json& arguments, const ToolContext& ctx)>;

/// Class-based tool, for tools that carry state or dependencies.
class ITool {
public:
    virtual ~ITool() = default;

    virtual ToolSpec          spec() const = 0;
    virtual Result<Json>      execute(const Json& arguments, const ToolContext& ctx) = 0;
};

/// Observer fired after every tool execution (logging, UI, metrics).
using ToolExecutionObserver =
    std::function<void(const ToolCall& call, const ToolResult& result, std::chrono::milliseconds elapsed)>;

/// Thread-safe registry of the tools the agent (and the MCP server) can run.
class ToolRegistry {
public:
    ToolRegistry();
    ~ToolRegistry();

    ToolRegistry(const ToolRegistry&)            = delete;
    ToolRegistry& operator=(const ToolRegistry&) = delete;

    // --- registration --------------------------------------------------------
    /// Fails with AlreadyExists if a tool with the same name is registered.
    Result<void> register_tool(ToolSpec spec, ToolHandler handler);
    Result<void> register_tool(std::shared_ptr<ITool> tool);
    bool         unregister_tool(const std::string& name);

    // --- lookup --------------------------------------------------------------
    bool                    has_tool(const std::string& name) const;
    std::optional<ToolSpec> find(const std::string& name) const;
    std::vector<ToolSpec>   list() const;
    std::size_t             size() const;

    /// Tool list as an OpenAI-style `tools` array:
    /// [{"type":"function","function":{"name","description","parameters"}}, ...]
    Json to_function_schema() const;

    // --- execution -----------------------------------------------------------
    /// Never throws; failures (unknown tool, bad args, handler error, timeout)
    /// come back as ToolResult{is_error = true}.
    ToolResult execute(const ToolCall& call, const ToolContext& ctx) const;

    /// Executes in order, or concurrently when `parallel` is true.
    /// Results preserve the order of `calls`.
    std::vector<ToolResult> execute_all(const std::vector<ToolCall>& calls,
                                        const ToolContext&           ctx,
                                        bool                         parallel = false) const;

    void set_execution_observer(ToolExecutionObserver observer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::agent
