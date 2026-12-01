#include "ForeignErrorLog.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <vector>

#ifdef __ANDROID__
#include <android/log.h>
#endif

namespace facebook::react {

namespace {

struct Mapping {
  uintptr_t start;
  uintptr_t end;
  std::string perms;
  std::string name;
};

struct PointerValuePeek : jsi::Runtime {
  using jsi::Runtime::getPointerValue;
};

void logCompressedField(
    const std::string &variant,
    const char *field,
    uint32_t compressed,
    uintptr_t errorRuntimeBase,
    uintptr_t rnRuntimeBase,
    const std::vector<Mapping> &mappings);
std::string oneLine(std::string text);
std::vector<Mapping> readMappings();
uintptr_t objectAddress(const jsi::Value &value);
uintptr_t objectAddress(const jsi::Object &object);
uintptr_t addressFromPointerValue(const jsi::Runtime::PointerValue *pointerValue);
uintptr_t runtimeBase(uintptr_t address, const std::vector<Mapping> &mappings);
std::string describe(uintptr_t address, const std::vector<Mapping> &mappings);
std::optional<uint32_t> readU32(
    uintptr_t address,
    const std::vector<Mapping> &mappings);
const Mapping *findMapping(
    uintptr_t address,
    const std::vector<Mapping> &mappings);

} // namespace

void reproLog(const char *format, ...) {
  va_list args;
  va_start(args, format);
#ifdef __ANDROID__
  __android_log_vprint(ANDROID_LOG_INFO, "ForeignErrorRepro", format, args);
#else
  fprintf(stderr, "ForeignErrorRepro: ");
  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");
#endif
  va_end(args);
}

void logForeignThrow(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    jsi::Runtime &errorRuntime,
    const jsi::JSError &error) {
  const char *v = variant.c_str();
  reproLog(
      "%s: throwing a jsi::JSError of another runtime: rnRuntime=%p errorRuntime=%p sameRuntime=%s message=\"%s\"",
      v,
      static_cast<void *>(&rnRuntime),
      static_cast<void *>(&errorRuntime),
      &rnRuntime == &errorRuntime ? "yes" : "no",
      oneLine(error.getMessage()).c_str());
  if (!error.value().isObject()) {
    reproLog("%s: the error value is not an object", v);
    return;
  }
  auto mappings = readMappings();
  uintptr_t errorObject = objectAddress(error.value());
  uintptr_t rnGlobal = objectAddress(rnRuntime.global());
  uintptr_t errorRuntimeBase = runtimeBase(errorObject, mappings);
  uintptr_t rnRuntimeBase = runtimeBase(rnGlobal, mappings);
  reproLog(
      "%s: error object 0x%lx (%s); heap base (vm::Runtime) of the error runtime 0x%lx, of the RN runtime 0x%lx (RN global object 0x%lx)",
      v,
      static_cast<unsigned long>(errorObject),
      describe(errorObject, mappings).c_str(),
      static_cast<unsigned long>(errorRuntimeBase),
      static_cast<unsigned long>(rnRuntimeBase),
      static_cast<unsigned long>(rnGlobal));
  if (!errorRuntimeBase || !rnRuntimeBase) {
    return;
  }
  auto *fields = reinterpret_cast<const uint32_t *>(errorObject);
  reproLog("%s: error object kindAndSize=0x%x", v, fields[0]);
  logCompressedField(
      variant, "parent", fields[2], errorRuntimeBase, rnRuntimeBase, mappings);
  logCompressedField(
      variant, "clazz", fields[3], errorRuntimeBase, rnRuntimeBase, mappings);
  logCompressedField(
      variant,
      "propStorage",
      fields[4],
      errorRuntimeBase,
      rnRuntimeBase,
      mappings);
  auto storedInRnHeap = static_cast<uint32_t>(errorObject - rnRuntimeBase);
  uintptr_t decodedByRn = rnRuntimeBase + storedInRnHeap;
  reproLog(
      "%s: storing the error object in an RN heap cell encodes it as 0x%x, which the RN runtime decodes as 0x%lx (%s)",
      v,
      storedInRnHeap,
      static_cast<unsigned long>(decodedByRn),
      describe(decodedByRn, mappings).c_str());
}

void logReactNativeReadOfForeignError(
    const std::string &variant,
    jsi::Runtime &rnRuntime,
    const jsi::JSError &error) {
  const char *v = variant.c_str();
  try {
    auto ErrorConstructor =
        rnRuntime.global().getPropertyAsFunction(rnRuntime, "Error");
    jsi::Value copy(rnRuntime, error.value());
    bool isError = copy.isObject() &&
        copy.getObject(rnRuntime).instanceOf(rnRuntime, ErrorConstructor);
    jsi::JSError readByRn(rnRuntime, std::move(copy));
    reproLog(
        "%s: the RN runtime reads the foreign value as: instanceof Error=%s message=\"%s\" stack=\"%s\"",
        v,
        isError ? "true" : "false",
        oneLine(readByRn.getMessage()).c_str(),
        oneLine(readByRn.getStack()).c_str());
  } catch (const std::exception &e) {
    reproLog(
        "%s: reading the foreign value on the RN runtime threw: %s",
        v,
        oneLine(e.what()).c_str());
  }
}

namespace {

void logCompressedField(
    const std::string &variant,
    const char *field,
    uint32_t compressed,
    uintptr_t errorRuntimeBase,
    uintptr_t rnRuntimeBase,
    const std::vector<Mapping> &mappings) {
  uintptr_t inErrorRuntime = errorRuntimeBase + compressed;
  uintptr_t inRnRuntime = rnRuntimeBase + compressed;
  auto errorHeader = readU32(inErrorRuntime, mappings);
  auto rnHeader = readU32(inRnRuntime, mappings);
  std::ostringstream rnHeaderText;
  if (rnHeader) {
    rnHeaderText << "0x" << std::hex << *rnHeader;
  } else {
    rnHeaderText << "unreadable";
  }
  reproLog(
      "%s: %s=0x%x; error runtime decodes 0x%lx (%s, header 0x%x); RN runtime decodes 0x%lx (%s, header %s)",
      variant.c_str(),
      field,
      compressed,
      static_cast<unsigned long>(inErrorRuntime),
      describe(inErrorRuntime, mappings).c_str(),
      errorHeader.value_or(0),
      static_cast<unsigned long>(inRnRuntime),
      describe(inRnRuntime, mappings).c_str(),
      rnHeaderText.str().c_str());
}

std::string oneLine(std::string text) {
  std::string result;
  for (char c : text) {
    if (c == '\n') {
      result += "\\n";
    } else {
      result += c;
    }
  }
  return result;
}

std::vector<Mapping> readMappings() {
  std::vector<Mapping> mappings;
  std::ifstream maps("/proc/self/maps");
  std::string line;
  while (std::getline(maps, line)) {
    std::istringstream stream(line);
    std::string range, perms, offset, device, inode, name;
    stream >> range >> perms >> offset >> device >> inode;
    std::getline(stream, name);
    auto nameStart = name.find_first_not_of(' ');
    name = nameStart == std::string::npos ? "" : name.substr(nameStart);
    auto dash = range.find('-');
    Mapping mapping{
        static_cast<uintptr_t>(std::stoull(range.substr(0, dash), nullptr, 16)),
        static_cast<uintptr_t>(std::stoull(range.substr(dash + 1), nullptr, 16)),
        perms,
        name};
    mappings.push_back(mapping);
  }
  return mappings;
}

uintptr_t objectAddress(const jsi::Value &value) {
  return addressFromPointerValue(PointerValuePeek::getPointerValue(value));
}

uintptr_t objectAddress(const jsi::Object &object) {
  return addressFromPointerValue(PointerValuePeek::getPointerValue(object));
}

uintptr_t addressFromPointerValue(
    const jsi::Runtime::PointerValue *pointerValue) {
  auto rawHermesValue = *reinterpret_cast<const uint64_t *>(
      reinterpret_cast<const char *>(pointerValue) + 16);
  return static_cast<uintptr_t>(rawHermesValue & ((1ULL << 48) - 1));
}

uintptr_t runtimeBase(uintptr_t address, const std::vector<Mapping> &mappings) {
  uintptr_t base = 0;
  for (const auto &mapping : mappings) {
    if (mapping.name.find("hermes-rt") != std::string::npos &&
        mapping.start <= address && mapping.start > base) {
      base = mapping.start;
    }
  }
  return base;
}

std::string describe(uintptr_t address, const std::vector<Mapping> &mappings) {
  const Mapping *mapping = findMapping(address, mappings);
  if (!mapping) {
    return "unmapped";
  }
  return mapping->perms + " " +
      (mapping->name.empty() ? "<anonymous>" : mapping->name);
}

std::optional<uint32_t> readU32(
    uintptr_t address,
    const std::vector<Mapping> &mappings) {
  const Mapping *mapping = findMapping(address, mappings);
  if (!mapping || mapping->perms.empty() || mapping->perms[0] != 'r' ||
      address + sizeof(uint32_t) > mapping->end) {
    return std::nullopt;
  }
  return *reinterpret_cast<const uint32_t *>(address);
}

const Mapping *findMapping(
    uintptr_t address,
    const std::vector<Mapping> &mappings) {
  for (const auto &mapping : mappings) {
    if (mapping.start <= address && address < mapping.end) {
      return &mapping;
    }
  }
  return nullptr;
}

} // namespace

} // namespace facebook::react
