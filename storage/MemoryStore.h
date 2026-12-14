#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::storage {

class Database;

/// A durable fact / preference / episode the agent can recall later.
struct MemoryEntry {
    MemoryId                 id = 0;
    std::string              text;
    std::string              kind;                 ///< e.g. "fact", "preference", "episode"
    std::vector<std::string> tags;
    float                    importance = 0.5f;    ///< 0..1, used by pruning/ranking
    Json                     metadata   = Json::object();
    Timestamp                created_at{};
    Timestamp                last_accessed_at{};
    std::uint32_t            access_count = 0;
    std::vector<float>       embedding;            ///< filled only when explicitly requested
};

struct MemoryHit {
    MemoryEntry entry;
    float       score = 0.0f;                      ///< cosine similarity (higher = closer)
};

struct MemorySearchOptions {
    std::size_t              top_k     = 5;
    float                    min_score = 0.0f;
    std::string              kind;                 ///< empty = any
    std::vector<std::string> tags;                 ///< match any
    bool                     touch     = true;     ///< bump last_accessed_at / access_count
};

/// Produces an embedding vector for text (typically bound to LLMEngine::embed).
/// Decouples storage from the inference layer.
using EmbedFunction = std::function<Result<std::vector<float>>(const std::string& text)>;

/// Semantic (vector) memory.
class IMemoryStore {
public:
    virtual ~IMemoryStore() = default;

    /// Embeds entry.text (unless entry.embedding is already set) and stores it.
    virtual Result<MemoryId>    add(MemoryEntry entry) = 0;
    virtual Result<MemoryEntry> get(MemoryId id) const = 0;
    virtual Result<void>        update(const MemoryEntry& entry) = 0;   ///< re-embeds if text changed
    virtual Result<void>        remove(MemoryId id) = 0;

    virtual Result<std::vector<MemoryHit>> search(const std::string& query,
                                                  const MemorySearchOptions& options = {}) const = 0;
    virtual Result<std::vector<MemoryHit>> search_by_embedding(const std::vector<float>& embedding,
                                                               const MemorySearchOptions& options = {}) const = 0;

    virtual Result<std::size_t> count() const = 0;

    /// Delete low-value entries: keeps at most `max_entries`, never removes
    /// entries with importance >= min_importance_to_keep. Returns number removed.
    virtual Result<std::size_t> prune(std::size_t max_entries,
                                      float min_importance_to_keep = 0.8f) = 0;
};

struct SqliteMemoryStoreOptions {
    std::size_t embedding_dim     = 384;
    bool        use_vec_extension = false;   ///< sqlite-vec if available, else brute-force cosine
};

/// SQLite implementation (embeddings stored as float32 BLOBs).
class MemoryStore final : public IMemoryStore {
public:
    static Result<std::unique_ptr<MemoryStore>> open(std::shared_ptr<Database> db,
                                                     EmbedFunction embed,
                                                     SqliteMemoryStoreOptions options);

    ~MemoryStore() override;

    MemoryStore(const MemoryStore&)            = delete;
    MemoryStore& operator=(const MemoryStore&) = delete;

    Result<MemoryId>    add(MemoryEntry entry) override;
    Result<MemoryEntry> get(MemoryId id) const override;
    Result<void>        update(const MemoryEntry& entry) override;
    Result<void>        remove(MemoryId id) override;

    Result<std::vector<MemoryHit>> search(const std::string& query,
                                          const MemorySearchOptions& options = {}) const override;
    Result<std::vector<MemoryHit>> search_by_embedding(const std::vector<float>& embedding,
                                                       const MemorySearchOptions& options = {}) const override;

    Result<std::size_t> count() const override;
    Result<std::size_t> prune(std::size_t max_entries, float min_importance_to_keep = 0.8f) override;

private:
    MemoryStore(std::shared_ptr<Database> db, EmbedFunction embed, SqliteMemoryStoreOptions options);

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::storage
