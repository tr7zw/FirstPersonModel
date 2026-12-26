#include "ModMenuLink.hpp"

namespace fpm::menu {
namespace {
// Mangled names of the preloader's pl::modmenu functions (exported by libpreloader.so).
constexpr const char* kRegister = "_ZN2pl7modmenu14registerModuleERKNS0_10ModuleInfoE";
constexpr const char* kUnregister = "_ZN2pl7modmenu16unregisterModuleENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEE";
constexpr const char* kSetEnabled = "_ZN2pl7modmenu16setModuleEnabledENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEEb";
constexpr const char* kSetSchema = "_ZN2pl7modmenu19setConfigSchemaJsonENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEES5_";

template <class T>
T find(void* handle, const char* name) {
    return reinterpret_cast<T>(dlsym(handle, name));
}
}  // namespace

bool Link::connect() {
    if (mRegistered) return true;
    // The game already has libpreloader.so loaded, so NOLOAD only takes a handle.
    mHandle = dlopen("libpreloader.so", RTLD_NOW | RTLD_NOLOAD);
    if (!mHandle) return false;
    mRegister = find<decltype(mRegister)>(mHandle, kRegister);
    mUnregister = find<decltype(mUnregister)>(mHandle, kUnregister);
    mSetEnabled = find<decltype(mSetEnabled)>(mHandle, kSetEnabled);
    mSetSchema = find<decltype(mSetSchema)>(mHandle, kSetSchema);
    if (!mRegister || !mUnregister || !mSetEnabled || !mSetSchema) {
        disconnect();
        return false;
    }
    return true;
}

bool Link::registerModule(const ModuleInfo& info, const std::string& schemaJson) {
    if (!mRegister || !mSetSchema) return false;
    if (!mRegister(info)) return false;
    mRegistered = true;
    mModuleId = info.moduleId;
    mSetSchema(info.moduleId, schemaJson);
    return true;
}

void Link::setSchema(std::string_view moduleId, const std::string& schemaJson) {
    if (mRegistered && mSetSchema) mSetSchema(moduleId, schemaJson);
}

void Link::setEnabled(std::string_view moduleId, bool enabled) {
    if (mRegistered && mSetEnabled) mSetEnabled(moduleId, enabled);
}

void Link::unregisterModule(std::string_view moduleId) {
    if (mRegistered && mUnregister) mUnregister(moduleId);
    mRegistered = false;
}

void Link::disconnect() {
    if (mRegistered) unregisterModule(mModuleId);
    if (mHandle) dlclose(mHandle);
    mHandle = nullptr;
    mRegister = nullptr;
    mUnregister = nullptr;
    mSetEnabled = nullptr;
    mSetSchema = nullptr;
}

}  // namespace fpm::menu
