#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::storage {

class Database;

/// Snapshot of an in-flight turn so it can be resumed after a crash/restart.
struct AgentCheckpoint {
    ConversationId        conversation_id;
    int                   iteration = 0;
    std::string           phase;                    ///< e.g. "thinking", "executing_tools"
    std::vector<ToolCall> pending_tool_calls;
    Json                  extra = Json::object();
    Timestamp             saved_at{};
};

/// Durable agent state: scoped key/value settings plus per-conversation checkpoints.
class IAgentStateStore {
public:
    virtual ~IAgentStateStore() = default;

    // --- scoped key/value (scope = "global", a conversation id, a tool name, ...) ---
    virtual Result<void>                        put(const std::string& scope, const std::string& key,
                                                    const Json& value) = 0;
    virtual Result<std::optional<Json>>         get(const std::string& scope,
                                                    const std::string& key) const = 0;
    virtual Result<void>                        erase(const std::string& scope, const std::string& key) = 0;
    virtual Result<std::vector<std::string>>    keys(const std::string& scope) const = 0;
    virtual Result<void>                        clear_scope(const std::string& scope) = 0;

    // --- checkpoints ---------------------------------------------------------
    virtual Result<void>                        save_checkpoint(const AgentCheckpoint& checkpoint) = 0;
    virtual Result<std::optional<AgentCheckpoint>> load_checkpoint(const ConversationId& id) const = 0;
    virtual Result<void>                        clear_checkpoint(const ConversationId& id) = 0;
};

/// SQLite implementation.
class AgentStateStore final : public IAgentStateStore {
public:
    static Result<std::unique_ptr<AgentStateStore>> open(std::shared_ptr<Database> db);

    ~AgentStateStore() override;

    AgentStateStore(const AgentStateStore&)            = delete;
    AgentStateStore& operator=(const AgentStateStore&) = delete;

    Result<void>                     put(const std::string& scope, const std::string& key,
                                         const Json& value) override;
    Result<std::optional<Json>>      get(const std::string& scope, const std::string& key) const override;
    Result<void>                     erase(const std::string& scope, const std::string& key) override;
    Result<std::vector<std::string>> keys(const std::string& scope) const override;
    Result<void>                     clear_scope(const std::string& scope) override;

    Result<void> save_checkpoint(const AgentCheckpoint& checkpoint) override;
    Result<std::optional<AgentCheckpoint>> load_checkpoint(const ConversationId& id) const override;
    Result<void> clear_checkpoint(const ConversationId& id) override;

private:
    explicit AgentStateStore(std::shared_ptr<Database> db);

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::storage
