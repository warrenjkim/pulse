#pragma once

#include <concepts>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "pulse/core/error.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace pulse::internal {

[[noreturn]] inline void AbortResultAccess(const char* message) noexcept {
  std::fputs(message, stderr);
  std::fflush(stderr);
  std::abort();
}

}  // namespace pulse::internal

namespace pulse {

template <typename T>
class [[nodiscard]] Result {
  static_assert(!std::same_as<std::remove_cvref_t<T>, Error>,
                "Result<Error> is forbidden");

 public:
  constexpr Result(T value) : data_(std::move(value)) {}

  constexpr Result(Error error) : data_(std::move(error)) {}

  constexpr bool ok() const noexcept {
    return std::holds_alternative<T>(data_);
  }

  constexpr const Error& error() const& {
    if (const Error* err = std::get_if<Error>(&data_)) {
      return *err;
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

  constexpr Error&& error() && {
    if (Error* err = std::get_if<Error>(&data_)) {
      return std::move(*err);
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

  constexpr const T& operator*() const& {
    if (const T* value = std::get_if<T>(&data_)) {
      return *value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator* called on error Result\n");
  }

  constexpr T& operator*() & {
    if (T* value = std::get_if<T>(&data_)) {
      return *value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator* called on error Result\n");
  }

  constexpr T&& operator*() && {
    if (T* value = std::get_if<T>(&data_)) {
      return std::move(*value);
    }

    internal::AbortResultAccess(
        "pulse::Result: operator* called on error Result\n");
  }

  constexpr const T* operator->() const {
    if (const T* value = std::get_if<T>(&data_)) {
      return value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator-> called on error Result\n");
  }

  constexpr T* operator->() {
    if (T* value = std::get_if<T>(&data_)) {
      return value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator-> called on error Result\n");
  }

 private:
  std::variant<T, Error> data_;
};

template <typename T>
class [[nodiscard]] Result<T&> {
  static_assert(!std::same_as<std::remove_cvref_t<T>, Error>,
                "Result<Error> is forbidden");

 public:
  constexpr Result(T& value) : data_(std::addressof(value)) {}

  constexpr Result(Error error) : data_(std::move(error)) {}

  constexpr bool ok() const noexcept {
    return std::holds_alternative<T*>(data_);
  }

  constexpr const Error& error() const& {
    if (const Error* err = std::get_if<Error>(&data_)) {
      return *err;
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

  constexpr Error&& error() && {
    if (Error* err = std::get_if<Error>(&data_)) {
      return std::move(*err);
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

  constexpr T& operator*() const {
    if (T* const* value = std::get_if<T*>(&data_)) {
      return **value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator* called on error Result\n");
  }

  constexpr T* operator->() const {
    if (T* const* value = std::get_if<T*>(&data_)) {
      return *value;
    }

    internal::AbortResultAccess(
        "pulse::Result: operator-> called on error Result\n");
  }

 private:
  std::variant<T*, Error> data_;
};

template <>
class [[nodiscard]] Result<void> {
 public:
  struct Ok {};

  constexpr Result() : data_(Ok{}) {}

  constexpr Result(Error error) : data_(std::move(error)) {}

  constexpr bool ok() const noexcept {
    return std::holds_alternative<Ok>(data_);
  }

  constexpr const Error& error() const& {
    if (const Error* err = std::get_if<Error>(&data_)) {
      return *err;
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

  constexpr Error&& error() && {
    if (Error* err = std::get_if<Error>(&data_)) {
      return std::move(*err);
    }

    internal::AbortResultAccess("pulse::Result: error() called on ok Result\n");
  }

 private:
  std::variant<Ok, Error> data_;
};

}  // namespace pulse

template <typename T>
struct pulse::Stringify<pulse::Result<T>> {
  static std::string ToString(const pulse::Result<T>& result) {
    if (result.ok()) {
      return strings::Cat("Result{.value=", *result, "}");
    }

    return strings::Cat("Result{.error=", result.error(), "}");
  }
};

template <>
struct pulse::Stringify<pulse::Result<void>> {
  static std::string ToString(const pulse::Result<void>& result) {
    if (result.ok()) {
      return "Result{.value=Ok{}}";
    }

    return strings::Cat("Result{.error=", result.error(), "}");
  }
};
