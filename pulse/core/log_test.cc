#include "pulse/core/log.h"

#include <cstddef>
#include <cstdint>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"

namespace pulse {

namespace {

using ::testing::ElementsAre;
using ::testing::Eq;

struct Opaque {};

struct Widget {
  int id;
};

struct ViewLike {
  std::string_view text;
  operator std::string_view() const { return text; }
};

struct Entry {
  std::string file;
  std::uint_least32_t line;
  std::string message;
};

class RecordingSink final : public LogSink {
 public:
  void Write(std::source_location loc, std::string_view message) override {
    entries_.push_back(Entry{
        .file = std::string(loc.file_name()),
        .line = loc.line(),
        .message = std::string(message),
    });
  }

  const std::vector<Entry>& entries() const { return entries_; }

  std::string LastMessage() const {
    return entries_.empty() ? "" : entries_.back().message;
  }

 private:
  std::vector<Entry> entries_;
};

template <typename T>
concept Loggable = requires(Log& log, const T& value) { log << value; };

}  // namespace

template <>
struct Stringify<Widget> {
  static std::string ToString(const Widget& value) {
    return "Widget(" + std::to_string(value.id) + ")";
  }
};

template <>
struct Stringify<ViewLike> {
  static std::string ToString(const ViewLike& value) {
    return "ViewLike(" + std::string(value.text) + ")";
  }
};

namespace {

TEST(LogTest, IsNonCopyableAndNonMovable) {
  static_assert(!std::is_copy_constructible_v<Log>);
  static_assert(!std::is_copy_assignable_v<Log>);
  static_assert(!std::is_move_constructible_v<Log>);
  static_assert(!std::is_move_assignable_v<Log>);
  static_assert(!std::is_copy_constructible_v<ScopedLogSink>);
  static_assert(!std::is_copy_assignable_v<ScopedLogSink>);
  static_assert(!std::is_move_constructible_v<ScopedLogSink>);
  static_assert(!std::is_move_assignable_v<ScopedLogSink>);
}

TEST(LogTest, RejectsUnstringifiableTypes) {
  static_assert(!Loggable<Opaque>);
  static_assert(Loggable<Widget>);
  static_assert(Loggable<ViewLike>);
}

TEST(LogTest, DefaultsToCallSiteSourceLocation) {
  RecordingSink sink;
  const std::source_location before = std::source_location::current();
  Log(sink) << "hello";
  ASSERT_THAT(sink.entries().size(), Eq(1u));
  EXPECT_THAT(sink.entries()[0].file, Eq(before.file_name()));
  EXPECT_THAT(sink.entries()[0].line, Eq(before.line() + 1));
  EXPECT_THAT(sink.entries()[0].message, Eq("hello"));
}

TEST(LogTest, EmptyLogEmitsEmptyMessageWithSourceLocation) {
  RecordingSink sink;
  const std::source_location loc = std::source_location::current();
  Log{sink, loc};
  ASSERT_THAT(sink.entries().size(), Eq(1u));
  EXPECT_THAT(sink.entries()[0].file, Eq(loc.file_name()));
  EXPECT_THAT(sink.entries()[0].line, Eq(loc.line()));
  EXPECT_THAT(sink.entries()[0].message, Eq(""));
}

TEST(LogTest, LogsStringLiteralUnquoted) {
  RecordingSink sink;
  Log(sink) << R"(raw "literal"\path)";
  EXPECT_THAT(sink.LastMessage(), Eq(R"(raw "literal"\path)"));
}

TEST(LogTest, LogsConstCharPointerAndNullptr) {
  RecordingSink sink;
  const char* text = "const-cstr";
  const char* null_text = nullptr;
  Log(sink) << text << " " << null_text << " " << nullptr;
  EXPECT_THAT(sink.LastMessage(), Eq("const-cstr nullptr nullptr"));
}

TEST(LogTest, LogsMutableCharArrayAndPointerUnquoted) {
  RecordingSink sink;
  char buf[] = "mutable-cstr";
  char* ptr = buf;
  char* null_ptr = nullptr;
  Log(sink) << buf << " " << ptr << " " << null_ptr;
  EXPECT_THAT(sink.LastMessage(), Eq("mutable-cstr mutable-cstr nullptr"));
}

TEST(LogTest, LogsStdStringAndStringViewUnquoted) {
  RecordingSink sink;
  const std::string owned = R"(owned "str")";
  Log(sink) << owned << " " << std::string("temp") << " "
            << std::string_view(R"(raw "view")");
  EXPECT_THAT(sink.LastMessage(), Eq(R"(owned "str" temp raw "view")"));
}

TEST(LogTest, PrefersStringViewOverStringifyForConvertibleTypes) {
  RecordingSink sink;
  Log(sink) << ViewLike{.text = "plain"};
  EXPECT_THAT(sink.LastMessage(), Eq("plain"));
}

TEST(LogTest, LogsCharUnquoted) {
  RecordingSink sink;
  Log(sink) << 'a' << '"' << '\\';
  EXPECT_THAT(sink.LastMessage(), Eq(R"(a"\)"));
}

TEST(LogTest, LogsIntegersAndDoubles) {
  RecordingSink sink;
  Log(sink) << 0 << " " << 42 << " " << -7 << " "
            << static_cast<std::size_t>(100) << " "
            << static_cast<std::uint8_t>(42) << " " << 1.5;
  EXPECT_THAT(sink.LastMessage(), Eq("0 42 -7 100 42 " + std::to_string(1.5)));
}

TEST(LogTest, LogsBool) {
  RecordingSink sink;
  Log(sink) << true << " " << false;
  EXPECT_THAT(sink.LastMessage(), Eq("true false"));
}

TEST(LogTest, LogsVoidPointersAsHexAddress) {
  RecordingSink sink;
  int value = 0;
  const std::string expected = ToString(static_cast<const void*>(&value));
  Log(sink) << static_cast<void*>(&value) << " "
            << static_cast<const void*>(&value);
  EXPECT_THAT(sink.LastMessage(), Eq(expected + " " + expected));
}

TEST(LogTest, LogsCustomStringifiableType) {
  RecordingSink sink;
  Log(sink) << "item=" << Widget{.id = 7};
  EXPECT_THAT(sink.LastMessage(), Eq("item=Widget(7)"));
}

TEST(LogTest, ChainsMixedOperandsIntoSingleRecord) {
  RecordingSink sink;
  Log(sink) << "id=" << 7 << " ok=" << true << " msg=" << std::string("done")
            << '!';
  EXPECT_THAT(sink.LastMessage(), Eq("id=7 ok=true msg=done!"));
}

TEST(LogTest, FormatLogLineFormatsPrefixAndTrailingNewline) {
  const std::source_location loc = std::source_location::current();
  EXPECT_THAT(FormatLogLine(loc, "hello"),
              Eq("[" + std::string(loc.file_name()) + ":" +
                 std::to_string(loc.line()) + "] hello\n"));
}

TEST(LogTest, GlobalSinkRedirectsAndRestoresWithScopedLogSink) {
  RecordingSink outer;
  {
    ScopedLogSink outer_guard(&outer);
    Log() << "outer-1";
    {
      RecordingSink inner;
      ScopedLogSink inner_guard(&inner);
      Log() << "inner";
      EXPECT_THAT(inner.entries().size(), Eq(1u));
      EXPECT_THAT(inner.LastMessage(), Eq("inner"));
    }

    Log() << "outer-2";
  }

  ASSERT_THAT(outer.entries().size(), Eq(2u));
  EXPECT_THAT(std::vector<std::string>(
                  {outer.entries()[0].message, outer.entries()[1].message}),
              ElementsAre("outer-1", "outer-2"));
}

TEST(LogTest, SetLogSinkNullRestoresStderrLogSink) {
  RecordingSink custom;
  LogSink* original = SetLogSink(&custom);
  EXPECT_THAT(original, Eq(&StderrLogSink()));
  EXPECT_THAT(SetLogSink(nullptr), Eq(&custom));
  EXPECT_THAT(SetLogSink(nullptr), Eq(&StderrLogSink()));
}

TEST(LogTest, ExplicitSinkBypassesGlobalSink) {
  RecordingSink global_sink;
  RecordingSink local_sink;
  ScopedLogSink guard(&global_sink);
  Log(local_sink) << "direct";
  EXPECT_THAT(global_sink.entries().size(), Eq(0u));
  EXPECT_THAT(local_sink.LastMessage(), Eq("direct"));
}

TEST(LogTest, DefaultStderrSinkWritesFormattedLineToStderr) {
  const std::source_location loc = std::source_location::current();
  testing::internal::CaptureStderr();
  Log(loc) << "stderr-check";
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              Eq(FormatLogLine(loc, "stderr-check")));
}

}  // namespace

}  // namespace pulse
