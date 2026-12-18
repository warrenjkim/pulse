#include "pulse/core/error.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"

#ifndef PULSE_ERROR_CODE_TABLE
#error "PULSE_ERROR_CODE_TABLE must be defined"
#endif

#ifdef ERROR_CODE_TABLE
#error "ERROR_CODE_TABLE must not be defined"
#endif

namespace pulse {

namespace {

using ::testing::Eq;

template <typename T>
concept HasOkCode = requires { T::kOk; };

TEST(ErrorTest, CodeHasNoOkEnumerator) {
  enum class WithOk { kOk };
  static_assert(HasOkCode<WithOk>);
  static_assert(!HasOkCode<Error::Code>);
}

TEST(ErrorTest, CodeToString) {
  EXPECT_THAT(ToString(Error::Code::kUnknown), Eq("UNKNOWN"));
  EXPECT_THAT(ToString(Error::Code::kInvalidArgument), Eq("INVALID_ARGUMENT"));
  EXPECT_THAT(ToString(Error::Code::kNotFound), Eq("NOT_FOUND"));
  EXPECT_THAT(ToString(Error::Code::kAlreadyExists), Eq("ALREADY_EXISTS"));
  EXPECT_THAT(ToString(Error::Code::kFailedPrecondition),
              Eq("FAILED_PRECONDITION"));
  EXPECT_THAT(ToString(Error::Code::kUnavailable), Eq("UNAVAILABLE"));
  EXPECT_THAT(ToString(Error::Code::kInternal), Eq("INTERNAL"));
}

TEST(ErrorTest, ToStringFormatsError) {
  EXPECT_THAT(
      ToString(Error{.code = Error::Code::kNotFound, .message = "missing"}),
      Eq("Error{.code=NOT_FOUND,.message=missing}"));
  EXPECT_THAT(ToString(Error{.code = Error::Code::kInternal, .message = ""}),
              Eq("Error{.code=INTERNAL,.message=}"));
}

TEST(ErrorTest, Equality) {
  const Error base{.code = Error::Code::kNotFound, .message = "missing"};
  const Error same{.code = Error::Code::kNotFound, .message = "missing"};
  const Error different_code{.code = Error::Code::kInternal,
                             .message = "missing"};
  const Error different_message{.code = Error::Code::kNotFound,
                                .message = "other"};

  EXPECT_TRUE(base == same);
  EXPECT_FALSE(base != same);

  EXPECT_FALSE(base == different_code);
  EXPECT_TRUE(base != different_code);

  EXPECT_FALSE(base == different_message);
  EXPECT_TRUE(base != different_message);
}

}  // namespace

}  // namespace pulse
