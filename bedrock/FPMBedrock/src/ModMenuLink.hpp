// Runtime link to LeviLauncher's Mod Menu (the preloader's pl::modmenu API).
//
// Same approach as Do a Barrel Roll: the preloader is found at runtime and every
// function is looked up with dlsym. Nothing is linked against the menu, so when a
// symbol is missing the connect simply fails and the mod keeps running.
// The menu is registered from load(), never from enable() (that crashed the launcher).
#pragma once

#include <dlfcn.h>

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace fpm::menu {

// Field order matches the preloader's ModuleInfo / ConfigEntry layout.
enum class ConfigType { Toggle, SliderInt, SliderFloat, Radio, Color, Keybind, Text, Button };

struct ConfigEntry {
    std::string key;
    std::string displayName;
    ConfigType type{};
    std::string defaultValue;
    std::string minValue;
    std::string maxValue;
    std::string dependsOn;
};

struct ModuleInfo {
    std::string moduleId;
    std::string displayName;
    std::string description;
    std::string modId;
    bool defaultEnabled{};
    bool hideInHudEditor{};
    std::vector<ConfigEntry> configs;
    std::function<void(std::string_view moduleId, bool enabled)> onToggle;
    std::function<void(std::string_view moduleId, std::string_view key, std::string_view value)> onConfigChanged;
    std::function<void(std::string_view moduleId, std::string_view key, bool isDown)> onKeybind;
};

class Link {
public:
    // Resolves the menu functions. False if the preloader or any symbol is missing.
    bool connect();
    // Registers the module and its JSON schema (categories, sliders, dropdowns).
    bool registerModule(const ModuleInfo& info, const std::string& schemaJson);
    void setSchema(std::string_view moduleId, const std::string& schemaJson);
    void setEnabled(std::string_view moduleId, bool enabled);
    void unregisterModule(std::string_view moduleId);
    void disconnect();
    bool registered() const { return mRegistered; }

private:
    void* mHandle{};
    bool mRegistered{};
    std::string mModuleId;
    bool (*mRegister)(const ModuleInfo&){};
    void (*mUnregister)(std::string_view){};
    void (*mSetEnabled)(std::string_view, bool){};
    bool (*mSetSchema)(std::string_view, std::string_view){};
};

}  // namespace fpm::menu
