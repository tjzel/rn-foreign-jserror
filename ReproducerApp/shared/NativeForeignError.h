#pragma once

#include <AppSpecsJSI.h>

#include <memory>
#include <string>

namespace facebook::react {

class NativeForeignError : public NativeForeignErrorCxxSpec<NativeForeignError> {
 public:
  explicit NativeForeignError(std::shared_ptr<CallInvoker> jsInvoker);

  void throwFromSecondRuntimeInScheduledTask(jsi::Runtime &rt);
  void throwFromSecondRuntimeInMethod(jsi::Runtime &rt);
  void throwFromDestroyedRuntimeInScheduledTask(jsi::Runtime &rt);
  void throwConvertedInScheduledTask(jsi::Runtime &rt);
  void throwConvertedInMethod(jsi::Runtime &rt);
  std::string getStartupVariant(jsi::Runtime &rt);

 private:
  std::shared_ptr<jsi::Runtime> secondRuntime_;
};

} // namespace facebook::react
