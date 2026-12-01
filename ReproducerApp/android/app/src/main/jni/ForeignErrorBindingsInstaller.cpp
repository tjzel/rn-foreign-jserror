#include "ForeignErrorBindingsInstaller.h"

#include <StartupVariant.h>
#include <android/log.h>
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
  return [secondRuntime = secondRuntime_](jsi::Runtime &) {
    __android_log_print(
        ANDROID_LOG_INFO,
        "ReproducerApp",
        "running variant G in the bindings installer");
    secondRuntime->evaluateJavaScript(
        std::make_shared<jsi::StringBuffer>(
            "throw new Error('thrown on the second runtime');"),
        "second-runtime.js");
  };
}

} // namespace facebook::react
