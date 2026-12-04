#pragma once

// Bit flags. Swift imports this as an OptionSet: `[.wave, .viewRange]`. Plain enum (not enum class) with a fixed
// underlying type and the attributes below is the form Swift recognizes. The enumerator names in Swift come from
// swift_name, not Swift's prefix stripping, which would keep snake_case names unchanged.
#if defined(__clang__)
  #define APP_OPTIONS_ENUM __attribute__((flag_enum, enum_extensibility(open)))
  #define APP_SWIFT_NAME(n) __attribute__((swift_name(#n)))
#else
  #define APP_OPTIONS_ENUM
  #define APP_SWIFT_NAME(n)
#endif
