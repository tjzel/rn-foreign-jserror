#include "ForeignErrorBindingsInstaller.h"

#include <ForeignErrorLog.h>
#include <StartupVariant.h>
#include <hermes/hermes.h>

namespace facebook::react {

jni::local_ref<ForeignErrorBindingsInstaller::jhybriddata>
ForeignErrorBindingsInstaller::initHybrid(jni::alias_ref<jclass>) {
  return makeCxxInstance();
}

void ForeignErrorBindingsInstaller::setStartupVariant(
    jni::alias_ref<jclass>,
    jni::alias_ref<jni::JString> variant) {
  facebook::react::setStartupVariant(variant->toStdString());
}

void ForeignErrorBindingsInstaller::registerNatives() {
  registerHybrid({
      makeNativeMethod("initHybrid", ForeignErrorBindingsInstaller::initHybrid),
      makeNativeMethod(
          "setStartupVariant", ForeignErrorBindingsInstaller::setStartupVariant),
  });
}

std::function<void(jsi::Runtime &runtime)>
ForeignErrorBindingsInstaller::getBindingsInstallFunc() {
  if (facebook::react::getStartupVariant() != "G") {
    return nullptr;
  }
  if (!secondRuntime_) {
    secondRuntime_ = facebook::hermes::makeHermesRuntime();
  }
  return [secondRuntime = secondRuntime_](jsi::Runtime &rnRuntime) {
    reproLog(
        "G: bindings installer running on rnRuntime=%p",
        static_cast<void *>(&rnRuntime));
    try {
      secondRuntime->evaluateJavaScript(
          std::make_shared<jsi::StringBuffer>(
              "throw new Error('thrown on the second runtime');"),
          "second-runtime.js");
    } catch (const jsi::JSError &error) {
      logForeignThrow("G", rnRuntime, *secondRuntime, error);
      reproLog("G: rethrowing the jsi::JSError of the second runtime");
      throw;
    }
  };
}

} // namespace facebook::react
