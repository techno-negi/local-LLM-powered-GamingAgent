#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::storage {

class Database;

struct ConversationInfo {
    ConversationId id;
    std::string    title;
    Timestamp      created_at{};
    Timestamp      updated_at{};
    std::size_t    message_count = 0;
    Json           metadata      = Json::object();
};

/// Fired after a message has been durably stored.
using MessageAppendedCallback =
    std::function<void(const ConversationId& conversation, const Message& message)>;

/// Chat history persistence. Interface so the agent can be tested with an in-memory fake.
class IConversationStore {
public:
    virtual ~IConversationStore() = default;

    virtual Result<ConversationId> create_conversation(std::string title = {},
                                                       Json metadata = Json::object()) = 0;
    virtual Result<ConversationInfo>              info(const ConversationId& id) const = 0;
    virtual Result<std::vector<ConversationInfo>> list(std::size_t limit = 50,
                                                       std::size_t offset = 0) const = 0;
    virtual Result<void> rename(const ConversationId& id, const std::string& title) = 0;
    virtual Result<void> delete_conversation(const ConversationId& id) = 0;

    /// Persists the message and returns its assigned id.
    virtual Result<MessageId> append(const ConversationId& id, const Message& message) = 0;

    /// Oldest-first. limit == 0 means "all". `before` (exclusive) pages backwards from a message id.
    virtual Result<std::vector<Message>> messages(const ConversationId& id,
                                                  std::size_t limit = 0,
                                                  MessageId before  = 0) const = 0;
    virtual Result<std::vector<Message>> last_messages(const ConversationId& id,
                                                       std::size_t n) const = 0;

    /// Context compaction: atomically replaces every message with id <= up_to_inclusive
    /// by a single summary message.
    virtual Result<void> replace_range_with_summary(const ConversationId& id,
                                                    MessageId up_to_inclusive,
                                                    const Message& summary) = 0;

    /// Full-text search across all conversations.
    virtual Result<std::vector<Message>> search(const std::string& query,
                                                std::size_t limit = 20) const = 0;

    virtual void set_append_observer(MessageAppendedCallback callback) = 0;
};

/// SQLite implementation (tables: conversations, messages, messages_fts).
class ConversationStore final : public IConversationStore {
public:
    /// Creates/migrates the schema, then returns the store.
    static Result<std::unique_ptr<ConversationStore>> open(std::shared_ptr<Database> db);

    ~ConversationStore() override;

    ConversationStore(const ConversationStore&)            = delete;
    ConversationStore& operator=(const ConversationStore&) = delete;

    Result<ConversationId> create_conversation(std::string title = {},
                                               Json metadata = Json::object()) override;
    Result<ConversationInfo>              info(const ConversationId& id) const override;
    Result<std::vector<ConversationInfo>> list(std::size_t limit = 50,
                                               std::size_t offset = 0) const override;
    Result<void> rename(const ConversationId& id, const std::string& title) override;
    Result<void> delete_conversation(const ConversationId& id) override;

    Result<MessageId> append(const ConversationId& id, const Message& message) override;
    Result<std::vector<Message>> messages(const ConversationId& id,
                                          std::size_t limit = 0,
                                          MessageId before  = 0) const override;
    Result<std::vector<Message>> last_messages(const ConversationId& id,
                                               std::size_t n) const override;
    Result<void> replace_range_with_summary(const ConversationId& id,
                                            MessageId up_to_inclusive,
                                            const Message& summary) override;
    Result<std::vector<Message>> search(const std::string& query,
                                        std::size_t limit = 20) const override;

    void set_append_observer(MessageAppendedCallback callback) override;

private:
    explicit ConversationStore(std::shared_ptr<Database> db);

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::storage
