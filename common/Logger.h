#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <thread>

#include "common/Types.h"

namespace agentic {

struct LogConfig;   // see common/Config.h

enum class LogLevel { Trace, Debug, Info, Warn, Error, Critical, Off };

std::string_view to_string(LogLevel l) noexcept;

struct LogRecord {
    LogLevel        level = LogLevel::Info;
    std::string     component;
    std::string     message;
    const char*     file = nullptr;
    int             line = 0;
    Timestamp       time{};
    std::thread::id thread;
};

/// Output destination. Implementations must be thread-safe (the Logger serialises
/// calls per sink, but sinks may be shared between loggers).
class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void write(const LogRecord& record) = 0;
    virtual void flush() {}
};

/// stderr sink with optional ANSI colours.
class ConsoleSink final : public ILogSink {
public:
    explicit ConsoleSink(bool color = true);
    ~ConsoleSink() override;

    void write(const LogRecord& record) override;
    void flush() override;

private:
    bool color_;
};

/// Size-rotating file sink: app.log, app.log.1, app.log.2, ...
class FileSink final : public ILogSink {
public:
    FileSink(std::filesystem::path path, std::size_t max_bytes = 10u * 1024u * 1024u, int max_files = 3);
    ~FileSink() override;

    FileSink(const FileSink&)            = delete;
    FileSink& operator=(const FileSink&) = delete;

    void write(const LogRecord& record) override;
    void flush() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/// Process-wide logger (Meyers singleton). Thread-safe.
class Logger {
public:
    static Logger& instance();

    Logger(const Logger&)            = delete;
    Logger& operator=(const Logger&) = delete;

    void     set_level(LogLevel level) noexcept;
    LogLevel level() const noexcept;
    bool     should_log(LogLevel level) const noexcept;

    void add_sink(std::shared_ptr<ILogSink> sink);
    void clear_sinks();

    void log(LogLevel level, std::string_view component, std::string message,
             const char* file = nullptr, int line = 0);
    void flush();

private:
    Logger();
    ~Logger();

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/// Configure the global Logger (level + console/file sinks) from config.
void init_logging(const LogConfig& cfg);

} // namespace agentic

// Level check happens before the message expression is evaluated.
#define AGENTIC_LOG(lvl, component, msg)                                                  \
    do {                                                                                  \
        if (::agentic::Logger::instance().should_log(lvl)) {                              \
            ::agentic::Logger::instance().log((lvl), (component), (msg), __FILE__, __LINE__); \
        }                                                                                 \
    } while (0)

#define AGENTIC_LOG_TRACE(component, msg) AGENTIC_LOG(::agentic::LogLevel::Trace,    component, msg)
#define AGENTIC_LOG_DEBUG(component, msg) AGENTIC_LOG(::agentic::LogLevel::Debug,    component, msg)
#define AGENTIC_LOG_INFO(component, msg)  AGENTIC_LOG(::agentic::LogLevel::Info,     component, msg)
#define AGENTIC_LOG_WARN(component, msg)  AGENTIC_LOG(::agentic::LogLevel::Warn,     component, msg)
#define AGENTIC_LOG_ERROR(component, msg) AGENTIC_LOG(::agentic::LogLevel::Error,    component, msg)
#define AGENTIC_LOG_CRIT(component, msg)  AGENTIC_LOG(::agentic::LogLevel::Critical, component, msg)
