#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::inference { class LLMEngine; }
namespace agentic::storage   { class IConversationStore; class IMemoryStore; }
namespace agentic::agent     { class ToolRegistry; }

namespace agentic::agent {

struct ContextOptions {
    std::string   system_prompt        = "You are a helpful local assistant.";
    std::uint32_t max_context_tokens   = 4096;   ///< usually the engine's n_ctx
    std::uint32_t reserve_for_reply    = 512;    ///< tokens kept free for generation
    std::size_t   memory_top_k         = 5;      ///< 0 disables semantic-memory injection
    float         memory_min_score     = 0.25f;
    bool          include_tool_specs   = true;   ///< describe registered tools in the system prompt
};

/// Result of prompt construction.
struct BuiltContext {
    std::vector<Message>  messages;              ///< final, budget-trimmed message list
    std::string           prompt;                ///< rendered with the model's chat template
    std::size_t           prompt_tokens    = 0;
    std::size_t           dropped_messages = 0;  ///< oldest history trimmed to fit the budget
    std::vector<MemoryId> injected_memories;
    bool                  truncated        = false;
};

/// Assembles the model input: system prompt + tool specs + extra sections +
/// recalled memories + as much recent history as fits the token budget.
class ContextBuilder {
public:
    struct Dependencies {
        std::shared_ptr<inference::LLMEngine>      engine;         ///< token counting + chat template
        std::shared_ptr<ToolRegistry>              tools;          ///< optional
        std::shared_ptr<storage::IConversationStore> conversations;
        std::shared_ptr<storage::IMemoryStore>     memory;         ///< optional
    };

    /// Extra system-prompt section (e.g. current date, user profile, workspace info).
    using SectionProvider = std::function<std::string(const ConversationId&)>;

    ContextBuilder(Dependencies deps, ContextOptions options);
    ~ContextBuilder();

    ContextBuilder(const ContextBuilder&)            = delete;
    ContextBuilder& operator=(const ContextBuilder&) = delete;

    /// Build for a new user turn. The user message is included but NOT persisted here.
    Result<BuiltContext> build(const ConversationId& conversation,
                               const std::string&    user_input) const;

    /// Rebuild from stored history only (e.g. after tool results were appended).
    Result<BuiltContext> build(const ConversationId& conversation) const;

    void           set_system_prompt(std::string prompt);
    void           set_options(ContextOptions options);
    ContextOptions options() const;

    void add_section_provider(std::string name, SectionProvider provider);
    void remove_section_provider(const std::string& name);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::agent
