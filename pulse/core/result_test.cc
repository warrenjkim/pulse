#include "pulse/core/result.h"

#include <memory>
#include <utility>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/error.h"

namespace pulse {

namespace {

using ::testing::Eq;

struct Point final {
  int x;
  int y;
};

TEST(ResultTest, ValueAccess) {
  Result<int> res = 42;
  ASSERT_TRUE(res.ok());
  EXPECT_THAT(*res, Eq(42));

  *res = 99;
  EXPECT_THAT(*res, Eq(99));

  const Result<int> const_res = 7;
  ASSERT_TRUE(const_res.ok());
  EXPECT_THAT(*const_res, Eq(7));

  Result<Point> point = Point{.x = 1, .y = 2};
  ASSERT_TRUE(point.ok());
  point->x = 10;
  EXPECT_THAT(point->x, Eq(10));
  EXPECT_THAT(point->y, Eq(2));

  const Result<Point> const_point = Point{.x = 3, .y = 4};
  ASSERT_TRUE(const_point.ok());
  EXPECT_THAT(const_point->x, Eq(3));
  EXPECT_THAT(const_point->y, Eq(4));
}

TEST(ResultTest, MoveOnlyValueAccess) {
  Result<std::unique_ptr<int>> res = std::make_unique<int>(123);
  ASSERT_TRUE(res.ok());

  std::unique_ptr<int> ptr = *std::move(res);
  ASSERT_NE(ptr, nullptr);
  EXPECT_THAT(*ptr, Eq(123));
}

TEST(ResultTest, ErrorAccess) {
  Result<int> res = Error{
      .code = Error::Code::kNotFound,
      .message = "missing",
  };
  ASSERT_FALSE(res.ok());
  EXPECT_THAT(res.error().code, Eq(Error::Code::kNotFound));
  EXPECT_THAT(res.error().message, Eq("missing"));

  Error moved = std::move(res).error();
  EXPECT_THAT(moved.code, Eq(Error::Code::kNotFound));
  EXPECT_THAT(moved.message, Eq("missing"));
}

TEST(ResultTest, ConstexprAccess) {
  static_assert([]() constexpr {
    Result<int> res = 42;
    *res = 55;
    return res.ok() && *res == 55;
  }());

  static_assert([]() constexpr {
    const Result<Point> res = Point{.x = 3, .y = 4};
    return res.ok() && res->x == 3 && (*res).y == 4;
  }());

  static_assert([]() constexpr {
    Result<Point> res = Point{.x = 1, .y = 2};
    res->x = 8;
    return res.ok() && res->x == 8;
  }());

  static_assert([]() constexpr { return *Result<int>(11) == 11; }());

  static_assert([]() constexpr {
    Result<int> res = Error{
        .code = Error::Code::kInternal,
        .message = "err",
    };
    return !res.ok() && res.error().code == Error::Code::kInternal &&
           res.error().message == "err";
  }());

  static_assert([]() constexpr {
    Result<int> res = Error{
        .code = Error::Code::kNotFound,
        .message = "gone",
    };
    Error moved = std::move(res).error();
    return moved.code == Error::Code::kNotFound && moved.message == "gone";
  }());
}

TEST(ResultTest, OkIsNoexcept) {
  Result<int> value = 1;
  int target = 2;
  Result<int&> ref = target;
  Result<void> unit;

  static_assert(noexcept(value.ok()));
  static_assert(noexcept(ref.ok()));
  static_assert(noexcept(unit.ok()));

  EXPECT_TRUE(value.ok());
  EXPECT_TRUE(ref.ok());
  EXPECT_TRUE(unit.ok());
}

TEST(ResultRefTest, ReferenceAccess) {
  int target = 10;
  Result<int&> res = target;
  ASSERT_TRUE(res.ok());
  EXPECT_THAT(&(*res), Eq(&target));

  *res = 20;
  EXPECT_THAT(target, Eq(20));

  Point point{.x = 1, .y = 2};
  Result<Point&> point_res = point;
  ASSERT_TRUE(point_res.ok());
  point_res->x = 30;
  EXPECT_THAT(point.x, Eq(30));

  const Point const_point{.x = 4, .y = 5};
  Result<const Point&> const_ref = const_point;
  ASSERT_TRUE(const_ref.ok());
  EXPECT_THAT(const_ref->y, Eq(5));
  EXPECT_THAT(&(*const_ref), Eq(&const_point));
}

TEST(ResultRefTest, ErrorAccess) {
  Result<int&> res = Error{
      .code = Error::Code::kInvalidArgument,
      .message = "bad ref",
  };
  ASSERT_FALSE(res.ok());
  EXPECT_THAT(res.error().code, Eq(Error::Code::kInvalidArgument));
  EXPECT_THAT(res.error().message, Eq("bad ref"));

  Error moved = std::move(res).error();
  EXPECT_THAT(moved.code, Eq(Error::Code::kInvalidArgument));
  EXPECT_THAT(moved.message, Eq("bad ref"));
}

TEST(ResultRefTest, ConstexprAccess) {
  static_assert([]() constexpr {
    Point point{.x = 1, .y = 2};
    Result<Point&> res = point;
    res->x = 9;
    return res.ok() && (*res).x == 9 && point.x == 9;
  }());

  static_assert([]() constexpr {
    Result<int&> res = Error{
        .code = Error::Code::kInternal,
        .message = "ref err",
    };
    return !res.ok() && res.error().code == Error::Code::kInternal;
  }());

  static_assert([]() constexpr {
    Result<int&> res = Error{
        .code = Error::Code::kNotFound,
        .message = "ref gone",
    };
    Error moved = std::move(res).error();
    return moved.code == Error::Code::kNotFound && moved.message == "ref gone";
  }());
}

TEST(ResultVoidTest, OkAndErrorAccess) {
  Result<void> ok;
  EXPECT_TRUE(ok.ok());

  Result<void> err = Error{
      .code = Error::Code::kUnavailable,
      .message = "down",
  };
  ASSERT_FALSE(err.ok());
  EXPECT_THAT(err.error().code, Eq(Error::Code::kUnavailable));
  EXPECT_THAT(err.error().message, Eq("down"));

  Error moved = std::move(err).error();
  EXPECT_THAT(moved.code, Eq(Error::Code::kUnavailable));
  EXPECT_THAT(moved.message, Eq("down"));
}

TEST(ResultVoidTest, ConstexprAccess) {
  static_assert([]() constexpr {
    Result<void> ok;
    return ok.ok();
  }());

  static_assert([]() constexpr {
    Result<void> err = Error{
        .code = Error::Code::kInternal,
        .message = "void err",
    };
    return !err.ok() && err.error().code == Error::Code::kInternal;
  }());

  static_assert([]() constexpr {
    Result<void> err = Error{
        .code = Error::Code::kAlreadyExists,
        .message = "dup",
    };
    Error moved = std::move(err).error();
    return moved.code == Error::Code::kAlreadyExists && moved.message == "dup";
  }());
}

TEST(ResultDeathTest, ValueDereferenceOnError) {
  Result<int> err = Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(*err),
               "pulse::Result: operator\\* called on error Result");

  const Result<int> const_err =
      Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(*const_err),
               "pulse::Result: operator\\* called on error Result");

  EXPECT_DEATH(static_cast<void>(*Result<int>(
                   Error{.code = Error::Code::kInternal, .message = "boom"})),
               "pulse::Result: operator\\* called on error Result");
}

TEST(ResultDeathTest, ValueArrowOnError) {
  Result<Point> err = Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(err->x),
               "pulse::Result: operator-> called on error Result");

  const Result<Point> const_err =
      Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(const_err->x),
               "pulse::Result: operator-> called on error Result");
}

TEST(ResultDeathTest, ValueErrorOnOk) {
  const Result<int> ok = 42;
  EXPECT_DEATH(static_cast<void>(ok.error()),
               "pulse::Result: error\\(\\) called on ok Result");

  EXPECT_DEATH(static_cast<void>(Result<int>(42).error()),
               "pulse::Result: error\\(\\) called on ok Result");
}

TEST(ResultDeathTest, RefDereferenceAndArrowOnError) {
  Result<int&> err = Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(*err),
               "pulse::Result: operator\\* called on error Result");

  Result<Point&> point_err =
      Error{.code = Error::Code::kInternal, .message = "boom"};
  EXPECT_DEATH(static_cast<void>(point_err->x),
               "pulse::Result: operator-> called on error Result");
}

TEST(ResultDeathTest, RefErrorOnOk) {
  int target = 1;
  const Result<int&> ok = target;
  EXPECT_DEATH(static_cast<void>(ok.error()),
               "pulse::Result: error\\(\\) called on ok Result");

  EXPECT_DEATH(static_cast<void>(Result<int&>(target).error()),
               "pulse::Result: error\\(\\) called on ok Result");
}

TEST(ResultDeathTest, VoidErrorOnOk) {
  const Result<void> ok;
  EXPECT_DEATH(static_cast<void>(ok.error()),
               "pulse::Result: error\\(\\) called on ok Result");

  EXPECT_DEATH(static_cast<void>(Result<void>().error()),
               "pulse::Result: error\\(\\) called on ok Result");
}

}  // namespace

}  // namespace pulse
