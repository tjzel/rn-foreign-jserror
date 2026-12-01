#include "NativeForeignError.h"
#include "StartupVariant.h"

#include <hermes/hermes.h>

namespace facebook::react {

namespace {

void throwOnSecondRuntime(jsi::Runtime &secondRuntime) {
  secondRuntime.evaluateJavaScript(
      std::make_shared<jsi::StringBuffer>(
          "throw new Error('thrown on the second runtime');"),
      "second-runtime.js");
}

void throwOnSecondRuntimeConverted(
    jsi::Runtime &rnRuntime,
    jsi::Runtime &secondRuntime) {
  try {
    throwOnSecondRuntime(secondRuntime);
  } catch (const jsi::JSError &error) {
    throw jsi::JSError(rnRuntime, error.getMessage());
  }
}

} // namespace

NativeForeignError::NativeForeignError(std::shared_ptr<CallInvoker> jsInvoker)
    : NativeForeignErrorCxxSpec(std::move(jsInvoker)),
      secondRuntime_(facebook::hermes::makeHermesRuntime()) {}

void NativeForeignError::throwFromSecondRuntimeInScheduledTask(jsi::Runtime &) {
  jsInvoker_->invokeAsync(
      [secondRuntime = secondRuntime_](jsi::Runtime &) {
        throwOnSecondRuntime(*secondRuntime);
      });
}

void NativeForeignError::throwFromSecondRuntimeInMethod(jsi::Runtime &) {
  throwOnSecondRuntime(*secondRuntime_);
}

void NativeForeignError::throwFromDestroyedRuntimeInScheduledTask(
    jsi::Runtime &) {
  jsInvoker_->invokeAsync([](jsi::Runtime &) {
    auto temporaryRuntime = facebook::hermes::makeHermesRuntime();
    throwOnSecondRuntime(*temporaryRuntime);
  });
}

void NativeForeignError::throwConvertedInScheduledTask(jsi::Runtime &) {
  jsInvoker_->invokeAsync(
      [secondRuntime = secondRuntime_](jsi::Runtime &rnRuntime) {
        throwOnSecondRuntimeConverted(rnRuntime, *secondRuntime);
      });
}

void NativeForeignError::throwConvertedInMethod(jsi::Runtime &rnRuntime) {
  throwOnSecondRuntimeConverted(rnRuntime, *secondRuntime_);
}

std::string NativeForeignError::getStartupVariant(jsi::Runtime &) {
  return facebook::react::getStartupVariant();
}

} // namespace facebook::react
