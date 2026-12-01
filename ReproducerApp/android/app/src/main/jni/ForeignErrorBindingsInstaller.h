#pragma once

#include <fbjni/fbjni.h>
#include <jsi/jsi.h>

#include <functional>
#include <memory>

namespace facebook::react {

class BindingsInstallerBase {
 public:
  virtual std::function<void(jsi::Runtime &runtime)> getBindingsInstallFunc() {
    return nullptr;
  }
};

class ForeignErrorBindingsInstaller
    : public jni::HybridClass<ForeignErrorBindingsInstaller>,
      public BindingsInstallerBase {
 public:
  static constexpr auto kJavaDescriptor =
      "Lcom/reproducerapp/ForeignErrorBindingsInstaller;";

  static jni::local_ref<jhybriddata> initHybrid(jni::alias_ref<jclass>);
  static void setStartupVariant(
      jni::alias_ref<jclass>,
      jni::alias_ref<jni::JString> variant);
  static void registerNatives();

  std::function<void(jsi::Runtime &runtime)> getBindingsInstallFunc() override;

 private:
  friend HybridBase;

  std::shared_ptr<jsi::Runtime> secondRuntime_;
};

} // namespace facebook::react
