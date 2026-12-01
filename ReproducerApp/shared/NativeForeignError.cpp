#include "NativeForeignError.h"
#include "ForeignErrorLog.h"
#include "StartupVariant.h"

#include <hermes/hermes.h>
#include <jsi/instrumentation.h>

namespace facebook::react {

namespace {

std::string variantOr(const char *fallback);
void throwOnSecondRuntimeLogged(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    jsi::Runtime &secondRuntime,
    bool logReactNativeRead);
void throwOnSecondRuntime(jsi::Runtime &secondRuntime);
void throwOnSecondRuntimeConverted(
    jsi::Runtime &rnRuntime,
    jsi::Runtime &secondRuntime);

} // namespace

NativeForeignError::NativeForeignError(std::shared_ptr<CallInvoker> jsInvoker)
    : NativeForeignErrorCxxSpec(std::move(jsInvoker)),
      secondRuntime_(facebook::hermes::makeHermesRuntime()) {}

void NativeForeignError::throwFromSecondRuntimeInScheduledTask(jsi::Runtime &) {
  jsInvoker_->invokeAsync(
      [secondRuntime = secondRuntime_](jsi::Runtime &rnRuntime) {
        throwOnSecondRuntimeLogged("A", rnRuntime, *secondRuntime, false);
      });
}

void NativeForeignError::throwFromSecondRuntimeInMethod(jsi::Runtime &rnRuntime) {
  auto variant = variantOr("B");
  throwOnSecondRuntimeLogged(
      variant, rnRuntime, *secondRuntime_, variant == "F");
}

void NativeForeignError::throwFromDestroyedRuntimeInScheduledTask(
    jsi::Runtime &) {
  jsInvoker_->invokeAsync([](jsi::Runtime &rnRuntime) {
    auto temporaryRuntime = facebook::hermes::makeHermesRuntime();
    throwOnSecondRuntimeLogged("C", rnRuntime, *temporaryRuntime, false);
  });
}

void NativeForeignError::throwFromDestroyedRuntimeInMethod(
    jsi::Runtime &rnRuntime) {
  auto temporaryRuntime = facebook::hermes::makeHermesRuntime();
  throwOnSecondRuntimeLogged(
      variantOr("F2"), rnRuntime, *temporaryRuntime, false);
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

void NativeForeignError::installGlobalThrower(
    jsi::Runtime &rnRuntime,
    bool destroyRuntime,
    std::string variant) {
  reproLog(
      "%s: installing global.__throwForeign on rnRuntime=%p",
      variant.c_str(),
      static_cast<void *>(&rnRuntime));
  auto throwForeign = jsi::Function::createFromHostFunction(
      rnRuntime,
      jsi::PropNameID::forAscii(rnRuntime, "__throwForeign"),
      0,
      [secondRuntime = secondRuntime_, destroyRuntime, variant](
          jsi::Runtime &runtime,
          const jsi::Value &,
          const jsi::Value *,
          size_t) -> jsi::Value {
        reproLog(
            "%s: global.__throwForeign entered on runtime=%p",
            variant.c_str(),
            static_cast<void *>(&runtime));
        if (destroyRuntime) {
          auto temporaryRuntime = facebook::hermes::makeHermesRuntime();
          throwOnSecondRuntimeLogged(variant, runtime, *temporaryRuntime, false);
        } else {
          throwOnSecondRuntimeLogged(
              variant, runtime, *secondRuntime, variant == "H");
        }
        return jsi::Value::undefined();
      });
  rnRuntime.global().setProperty(
      rnRuntime, "__throwForeign", std::move(throwForeign));
}

void NativeForeignError::collectGarbage(jsi::Runtime &rnRuntime) {
  auto variant = variantOr("GC");
  reproLog(
      "%s: collecting garbage on rnRuntime=%p",
      variant.c_str(),
      static_cast<void *>(&rnRuntime));
  rnRuntime.instrumentation().collectGarbage("ForeignErrorRepro");
  reproLog("%s: garbage collection finished", variant.c_str());
}

void NativeForeignError::log(jsi::Runtime &, std::string message) {
  reproLog("JS: %s", message.c_str());
}

std::string NativeForeignError::getStartupVariant(jsi::Runtime &) {
  return facebook::react::getStartupVariant();
}

namespace {

std::string variantOr(const char *fallback) {
  auto variant = facebook::react::getStartupVariant();
  return variant.empty() ? fallback : variant;
}

void throwOnSecondRuntimeLogged(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    jsi::Runtime &secondRuntime,
    bool logReactNativeRead) {
  try {
    throwOnSecondRuntime(secondRuntime);
  } catch (const jsi::JSError &error) {
    logForeignThrow(variant, rnRuntime, secondRuntime, error);
    if (logReactNativeRead) {
      logReactNativeReadOfForeignError(variant, rnRuntime, error);
    }
    reproLog(
        "%s: rethrowing the jsi::JSError of the second runtime",
        variant.c_str());
    throw;
  }
}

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

} // namespace facebook::react
