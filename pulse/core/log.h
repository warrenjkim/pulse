#pragma once

#include <concepts>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>

#include "pulse/core/stringify.h"

namespace pulse {

// Destination for log records emitted by `Log`.
//
// Implementations invoked via the global sink must not re-enter `Log` or
// `SetLogSink` from `Write`, which executes while holding the internal sink
// mutex.
class LogSink {
 public:
  virtual ~LogSink() = default;

  virtual void Write(std::source_location loc, std::string_view message) = 0;
};

// Formats a log record as `[<file>:<line>] <message>\n`.
std::string FormatLogLine(std::source_location loc, std::string_view message);

// Returns the default process-wide sink, which writes formatted lines to stderr
// via a single `std::fwrite` and `std::fflush`.
LogSink& StderrLogSink();

// Installs `sink` as the process-wide log destination (`nullptr` restores
// `StderrLogSink()`) and returns the previously active sink.
LogSink* SetLogSink(LogSink* sink);

// RAII guard that installs `sink` for the current scope and restores the
// previous sink on destruction.
class [[nodiscard]] ScopedLogSink {
 public:
  explicit ScopedLogSink(LogSink* sink) : previous_(SetLogSink(sink)) {}

  ~ScopedLogSink() { SetLogSink(previous_); }

  ScopedLogSink(const ScopedLogSink&) = delete;
  ScopedLogSink& operator=(const ScopedLogSink&) = delete;

 private:
  LogSink* previous_;
};

// Buffers a single log record and emits it to a `LogSink` on destruction,
// defaulting to the active global sink (`StderrLogSink()`).
//
// Usage:
//
//   pulse::Log() << "your log line";
//   pulse::Log() << "parse error: " << err.message;
//
// NOTE: No trailing '\n' needed; sinks append line endings as needed.
class Log {
 public:
  explicit Log(std::source_location loc = std::source_location::current())
      : loc_(loc) {}

  explicit Log(LogSink& sink,
               std::source_location loc = std::source_location::current())
      : loc_(loc), sink_(&sink) {}

  ~Log();

  // Not movable or copyable.
  Log(const Log&) = delete;
  Log& operator=(const Log&) = delete;

  Log& operator<<(std::string_view value) {
    buf_ += value;
    return *this;
  }

  Log& operator<<(const std::string& value) {
    buf_ += value;
    return *this;
  }

  Log& operator<<(const char* value) {
    buf_ += value == nullptr ? "nullptr" : value;
    return *this;
  }

  Log& operator<<(char value) {
    buf_ += value;
    return *this;
  }

  template <Stringifiable T>
    requires(!std::same_as<T, char> && !std::same_as<std::decay_t<T>, char*> &&
             !std::same_as<std::decay_t<T>, const char*> &&
             !std::convertible_to<const T&, std::string_view>)
  Log& operator<<(const T& value) {
    buf_ += pulse::ToString(value);
    return *this;
  }

 private:
  std::source_location loc_;
  LogSink* sink_ = nullptr;
  std::string buf_;
};

}  // namespace pulse
