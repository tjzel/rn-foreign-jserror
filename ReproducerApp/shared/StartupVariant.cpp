#include "StartupVariant.h"

#include <mutex>

namespace facebook::react {

namespace {

std::mutex &startupVariantMutex() {
  static std::mutex mutex;
  return mutex;
}

std::string &startupVariant() {
  static std::string variant;
  return variant;
}

} // namespace

void setStartupVariant(std::string variant) {
  std::lock_guard<std::mutex> lock(startupVariantMutex());
  startupVariant() = std::move(variant);
}

std::string getStartupVariant() {
  std::lock_guard<std::mutex> lock(startupVariantMutex());
  return startupVariant();
}

} // namespace facebook::react
