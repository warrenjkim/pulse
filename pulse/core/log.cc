#include "pulse/core/log.h"

#include <cstdio>
#include <mutex>
#include <source_location>
#include <string>
#include <string_view>

namespace pulse {

namespace {

class DefaultStderrLogSink final : public LogSink {
 public:
  void Write(std::source_location loc, std::string_view message) override {
    const std::string line = FormatLogLine(loc, message);
    std::fwrite(line.data(), 1, line.size(), stderr);
    std::fflush(stderr);
  }
};

struct LogState {
  std::mutex mu;
  LogSink* sink = &StderrLogSink();
};

LogState& State() {
  static LogState* const state = new LogState();
  return *state;
}

}  // namespace

std::string FormatLogLine(std::source_location loc, std::string_view message) {
  const std::string_view file = loc.file_name();
  const std::string line_number = std::to_string(loc.line());
  std::string line;
  line.reserve(file.size() + line_number.size() + message.size() + 5);
  line += '[';
  line += file;
  line += ':';
  line += line_number;
  line += "] ";
  line += message;
  line += '\n';
  return line;
}

LogSink& StderrLogSink() {
  static DefaultStderrLogSink* const sink = new DefaultStderrLogSink();
  return *sink;
}

LogSink* SetLogSink(LogSink* sink) {
  LogState& state = State();
  std::lock_guard<std::mutex> lock(state.mu);
  LogSink* previous = state.sink;
  state.sink = sink != nullptr ? sink : &StderrLogSink();
  return previous;
}

Log::~Log() {
  if (sink_ != nullptr) {
    sink_->Write(loc_, buf_);
    return;
  }

  LogState& state = State();
  std::lock_guard<std::mutex> lock(state.mu);
  state.sink->Write(loc_, buf_);
}

}  // namespace pulse
