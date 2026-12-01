#pragma once

#include <jsi/jsi.h>

#include <string>

namespace facebook::react {

void reproLog(const char *format, ...);

void logForeignThrow(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    jsi::Runtime &errorRuntime,
    const jsi::JSError &error);

void logReactNativeReadOfForeignError(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    const jsi::JSError &error);

} // namespace facebook::react
