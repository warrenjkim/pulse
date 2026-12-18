load("//bazel:cc.bzl", "cc_library")

cc_library(
    name = "enum_macros",
    hdrs = ["enum_macros.h"],
    visibility = ["//visibility:public"],
    deps = [":stringify"],
)

cc_library(
    name = "stringify",
    hdrs = ["stringify.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":pretty_function",
        "//pulse/reflect:mirror",
    ],
)

cc_test(
    name = "stringify_test",
    srcs = ["stringify_test.cc"],
    deps = [
        ":stringify",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "log",
    srcs = ["log.cc"],
    hdrs = ["log.h"],
    visibility = ["//visibility:public"],
    deps = [":stringify"],
)

cc_test(
    name = "log_test",
    srcs = ["log_test.cc"],
    deps = [
        ":log",
        ":stringify",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "error",
    hdrs = ["error.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":enum_macros",
        ":stringify",
        "//pulse/strings:cat",
    ],
)

cc_test(
    name = "error_test",
    srcs = ["error_test.cc"],
    deps = [
        ":error",
        ":stringify",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "flags",
    srcs = ["flags.cc"],
    hdrs = ["flags.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":error",
        ":result",
        "//pulse/strings:cat",
    ],
)

cc_test(
    name = "flags_test",
    srcs = ["flags_test.cc"],
    deps = [
        ":error",
        ":flags",
        ":result",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "overload",
    hdrs = ["overload.h"],
    visibility = ["//visibility:public"],
)

cc_library(
    name = "pretty_function",
    hdrs = ["pretty_function.h"],
    visibility = ["//visibility:public"],
)

cc_test(
    name = "pretty_function_test",
    srcs = ["pretty_function_test.cc"],
    deps = [
        ":pretty_function",
        ":result",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "result",
    hdrs = ["result.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":error",
        ":stringify",
        "//pulse/strings:cat",
    ],
)

cc_test(
    name = "result_test",
    srcs = ["result_test.cc"],
    deps = [
        ":error",
        ":result",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "result_or_die",
    hdrs = ["result_or_die.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":error",
        ":log",
        ":result",
        ":stringify",
    ],
)

cc_test(
    name = "result_or_die_test",
    srcs = ["result_or_die_test.cc"],
    deps = [
        ":error",
        ":result",
        ":result_or_die",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "type_list",
    hdrs = ["type_list.h"],
    visibility = ["//visibility:public"],
)

cc_test(
    name = "type_list_test",
    srcs = ["type_list_test.cc"],
    deps = [
        ":type_list",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "type_map",
    hdrs = ["type_map.h"],
    visibility = ["//visibility:public"],
)

cc_test(
    name = "type_map_test",
    srcs = ["type_map_test.cc"],
    deps = [
        ":type_map",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)
