#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "common/Result.h"

struct sqlite3;        // forward declarations keep <sqlite3.h> out of includers
struct sqlite3_stmt;

namespace agentic::storage {

class Database;

struct DatabaseOptions {
    std::filesystem::path path = "agentic.db";   ///< ":memory:" for an in-memory DB
    bool create_if_missing = true;
    bool read_only         = false;
    bool wal               = true;               ///< journal_mode=WAL
    bool foreign_keys      = true;
    int  busy_timeout_ms   = 5000;
};

/// Versioned schema step. Applied in ascending order inside a transaction,
/// tracked with PRAGMA user_version.
struct Migration {
    int         version = 0;
    std::string sql;
};

/// RAII prepared statement. Bind indices are 1-based, column indices 0-based (SQLite convention).
class Statement {
public:
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&& other) noexcept;
    ~Statement();

    Statement(const Statement&)            = delete;
    Statement& operator=(const Statement&) = delete;

    Result<void> bind_int(int index, std::int64_t value);
    Result<void> bind_double(int index, double value);
    Result<void> bind_text(int index, std::string_view value);
    Result<void> bind_blob(int index, const void* data, std::size_t size);
    Result<void> bind_floats(int index, const std::vector<float>& value);   ///< embedding helper
    Result<void> bind_null(int index);

    /// Advances one row. Returns true if a row is available, false when done.
    Result<bool> step();
    Result<void> reset();               ///< rewind for re-execution (keeps bindings)
    Result<void> clear_bindings();

    int                       column_count() const noexcept;
    bool                      column_is_null(int index) const noexcept;
    std::int64_t              column_int(int index) const noexcept;
    double                    column_double(int index) const noexcept;
    std::string               column_text(int index) const;
    std::vector<std::uint8_t> column_blob(int index) const;
    std::vector<float>        column_floats(int index) const;

private:
    friend class Database;
    explicit Statement(sqlite3_stmt* stmt) noexcept;

    sqlite3_stmt* stmt_ = nullptr;
};

/// RAII transaction: rolls back on destruction unless commit() succeeded.
class Transaction {
public:
    Transaction(Transaction&& other) noexcept;
    Transaction& operator=(Transaction&& other) noexcept;
    ~Transaction();

    Transaction(const Transaction&)            = delete;
    Transaction& operator=(const Transaction&) = delete;

    Result<void> commit();
    void         rollback() noexcept;
    bool         active() const noexcept { return db_ != nullptr; }

private:
    friend class Database;
    explicit Transaction(Database* db) noexcept : db_(db) {}

    Database* db_ = nullptr;
};

/// Thin RAII wrapper around a SQLite connection.
/// A single connection is shared by all stores; take lock() around multi-statement
/// sequences (the mutex is recursive, so nested locking is fine).
class Database {
public:
    enum class TxMode { Deferred, Immediate, Exclusive };

    static Result<std::shared_ptr<Database>> open(const DatabaseOptions& options);

    ~Database();

    Database(const Database&)            = delete;
    Database& operator=(const Database&) = delete;

    Result<void>      exec(const std::string& sql);                 ///< no-result statements
    Result<Statement> prepare(const std::string& sql);
    Result<Transaction> begin_transaction(TxMode mode = TxMode::Deferred);

    Result<void> migrate(const std::vector<Migration>& migrations);
    int          schema_version() const;

    std::int64_t last_insert_rowid() const noexcept;
    int          changes() const noexcept;                          ///< rows affected by last statement

    [[nodiscard]] std::unique_lock<std::recursive_mutex> lock() const;

    sqlite3* handle() noexcept;                                     ///< escape hatch (extensions)

private:
    friend class Transaction;
    Database();

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::storage
