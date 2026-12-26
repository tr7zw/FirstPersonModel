// Phase 1: local body visible in first person, head hidden.
// Signatures/layout: MC 26.62 arm64, re-located from BetterViewBobbing 2.4.0
// (TheRealBatu) and HeadHide (MIT).
#include <atomic>
#include <cmath>
#include <filesystem>
#include <mutex>
#include <string>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "pl/Gloss.h"
#include "pl/Logger.hpp"
#include "pl/Mod.hpp"
#include "pl/memory/Hook.hpp"
#include "pl/memory/Signature.hpp"

#include "../third_party/HeadHide/include/headhide/BoneHide.hpp"
#include "../third_party/HeadHide/include/headhide/Identity.hpp"
#include "Logic.hpp"
#include "ModMenuLink.hpp"
#include "Settings.hpp"

namespace {
constexpr const char* kGame = "libminecraftpe.so";

std::atomic<void*> gClient{nullptr};
std::atomic<int> gPerspective{0};      // 0 = first person
thread_local int tCrosshairDepth = 0;

int  (*oPerspective)(const void*);
bool (*oRenderModel)(void*);
bool (*oHandObjects)(void*, void*);
void (*oCrosshair)(void*, void*, void*, void*, int);
void* (*oBones)(void*, int, int);
bool (*gActorFlag)(void*, int);

std::mutex gLock;            // menu thread vs render thread
fpm::Settings gCfg;
std::string gCfgPath;
enum Mode { kBody, kOff, kVanillaHands };
std::atomic<int> gMode{kBody};

void (*oSetupCamera)(void*, void*, float);
bool (*oDitherMobs)(void*);
float* (*gMatrixTop)(void*);
void (*gCameraDeps)(void*);
void* (*gItemName)(void*);   // returns a pointer whose first field is const char*

void* localPlayer(void* client) {
    if (!client) return nullptr;
    auto vt = *reinterpret_cast<void***>(client);
    return reinterpret_cast<void* (*)(void*)>(vt[0xF8 / 8])(client);
}

bool active(void* client) {
    void* actor = localPlayer(client);
    if (!actor || headhide::actorIsUi(actor)) return false;
    if (gMode.load() == kOff) return false;
    fpm::State s{};
    s.firstPerson = gPerspective.load() == 0;
    s.gliding = gActorFlag(static_cast<char*>(actor) + 8, 32);
    // TODO: sleeping / riptide / swim transition / spyglass (flags not verified)
    return fpm::isActive(s);
}

// Once per frame: pick the mode from the held item.
// Held-item lists are OFF: reading the held item crashed the game (no log) on 26.62.
constexpr bool kEnableItemLists = false;

void updateMode(void* client) {
    if (!kEnableItemLists) { gMode = kBody; return; }
    int mode = kBody;
    std::string name;
    if (void* actor = localPlayer(client)) {
        auto vt = *reinterpret_cast<void***>(actor);
        void* stack = reinterpret_cast<void* (*)(void*)>(vt[0x270 / 8])(actor);
        if (stack) {
            auto* ref = static_cast<const char* const*>(gItemName(stack));
            if (ref && *ref) name.assign(*ref, strnlen(*ref, 96));
        }
    }
    std::lock_guard lock(gLock);
    if (!gCfg.enabled || fpm::listHas(gCfg.disableItems, name)) mode = kOff;
    else if (fpm::listHas(gCfg.handItems, name)) mode = kVanillaHands;
    gMode = mode;
    static std::string last;
    if (name != last) { // lets the player copy item names into the lists
        last = name;
        pl::log::Logger::getOrCreate("FPM").info("held item: '{}'", name);
    }
}

// Column-major view matrix: move the camera by a yaw-relative world offset.
void moveCamera(float* v, float right, float up, float forward) {
    float rx = v[0], rz = v[8];                 // camera right, always horizontal
    const float len = std::sqrt(rx * rx + rz * rz);
    if (!(len > 0.001f)) return;
    rx /= len; rz /= len;
    const float dx = right * rx + forward * rz; // forward = up x right
    const float dz = right * rz - forward * rx;
    for (int r = 0; r < 3; ++r) v[12 + r] -= v[r] * dx + v[4 + r] * up + v[8 + r] * dz;
}

void hSetupCamera(void* self, void* camera, float dt) {
    oSetupCamera(self, camera, dt); // vanilla rebuilds the matrices every call
    if (!self || !camera) return;
    auto* base = static_cast<char*>(self);
    void* client = *reinterpret_cast<void**>(base + 0x10F8);
    if (!client || !active(client)) return;
    float x, y, z;
    { std::lock_guard lock(gLock); x = gCfg.x; y = gCfg.y - 1.62f; z = gCfg.z; }
    if (x == 0.0f && y == 0.0f && z == 0.0f) return;
    if (float* view = gMatrixTop(camera)) moveCamera(view, x, y, z);
    moveCamera(reinterpret_cast<float*>(base + 0xEB0), x, y, z);
    gCameraDeps(camera);
}

bool hDitherMobs(void* options) {
    { std::lock_guard lock(gLock); if (gCfg.enabled && gCfg.noDither) return false; }
    return oDitherMobs(options);
}

int hPerspective(const void* api) {
    int v = oPerspective(api);
    if (api) gClient = *reinterpret_cast<void* const*>(static_cast<const char*>(api) + 8);
    gPerspective = v;
    return v;
}
bool hRenderModel(void* client) {
    gClient = client;
    bool v = oRenderModel(client);
    updateMode(client);
    if (!active(client)) return v;
    return tCrosshairDepth == 0; // false inside crosshair pass, so it still draws
}
void hCrosshair(void* a, void* b, void* c, void* d, int e) {
    ++tCrosshairDepth;
    oCrosshair(a, b, c, d, e);
    --tCrosshairDepth;
}
bool hHandObjects(void* screen, void* levelRenderer) {
    if (screen && gMode.load() == kBody && active(*reinterpret_cast<void**>(static_cast<char*>(screen) + 0x1A0)))
        return false; // FPM default: vanilla hands OFF
    return oHandObjects(screen, levelRenderer);
}
void* hBones(void* self, int hierarchy, int missingOk) {
    void* vec = oBones(self, hierarchy, missingOk);
    void* client = gClient.load();
    if (vec && self && active(client) && headhide::animHoldsActor(self, localPlayer(client)))
    {
        headhide::hideHeadBones(vec);
        if (gMode.load() == kVanillaHands)
            for (const char* bone : {"leftArm", "rightArm", "leftSleeve", "rightSleeve", "leftItem", "rightItem",
                                     "leftarm", "rightarm", "leftsleeve", "rightsleeve", "leftitem", "rightitem"})
                headhide::hideNamedBone(vec, bone);
    }
    return vec;
}

struct Entry { const char* name; const char* sig; void* detour; void** original; void* target; };

Entry gHooks[] = {
 {"perspective",
  "FD 7B BF A9 FD 03 00 91 00 04 40 F9 08 00 40 F9 08 B5 42 F9 00 01 3F D6 08 00 40 F9 01 E5 41 F9 FD 7B C1 A8 20 00 1F D6",
  (void*)hPerspective, (void**)&oPerspective, nullptr},
 {"renderPlayerModel",
  "FF C3 01 D1 FD 7B 04 A9 F5 2B 00 F9 F4 4F 06 A9 FD 03 01 91 55 D0 3B D5 A8 16 40 F9 A8 83 1F F8 00 D4 40 F9 08 00 40 F9",
  (void*)hRenderModel, (void**)&oRenderModel, nullptr},
 {"crosshair",
  "E9 23 B9 6D FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF 43 12 D1 5C D0 3B D5 F4 03 00 AA",
  (void*)hCrosshair, (void**)&oCrosshair, nullptr},
 {"firstPersonObjects",
  "FF 83 01 D1 FD 7B 03 A9 F5 23 00 F9 F4 4F 05 A9 FD C3 00 91 55 D0 3B D5 F3 03 00 AA A8 16 40 F9 A8 83 1F F8 08 C8 40 F9",
  (void*)hHandObjects, (void**)&oHandObjects, nullptr},
 {"setupCamera",
  "FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9 FD C3 02 91 59 D0 3B D5 F3 03 00 AA E0 03 01 AA 28 17 40 F9 F7 03 01 AA",
  (void*)hSetupCamera, (void**)&oSetupCamera, nullptr},
 {"ditherMobs",
  "FD 7B BF A9 FD 03 00 91 08 00 40 F9 A1 47 80 52 08 09 40 F9 00 01 3F D6 FD 7B C1 A8 ?? ?? ?? 14",
  (void*)hDitherMobs, (void**)&oDitherMobs, nullptr},
 {"getBoneOrientations",
  "FD 7B BF A9 FD 03 00 91 09 70 41 F9 69 06 00 B4 20 01 67 9E 28 7C 40 93 00 58 20 0E 00 38 30 2E 0C 00 26 1E 9F 05 00 F1",
  (void*)hBones, (void**)&oBones, nullptr},
};
constexpr const char* kActorFlagSig = "09 04 40 F9 6A DE 84 52 8A CE B8 72 2B A1 43 A9";

template <class T>
bool resolve(T& out, const char* sig) {
    out = reinterpret_cast<T>(pl::memory::resolveSignature(sig, kGame));
    return out != nullptr;
}

fpm::menu::Link gMenu;
constexpr const char* kMenuId = "fpmbedrock.main";

std::string jq(std::string_view s) { return "\"" + std::string(s) + "\""; }
std::string numText(float f) { return fpm::Settings::fmtNum(f); }
std::string boolText(bool b) { return b ? "true" : "false"; }

// Current values as the menu shows them. Taken under gLock.
fpm::Settings snapshot() { std::lock_guard lock(gLock); return gCfg; }

std::string itemOptions() {
    std::string out = "[{\"value\":\"none\",\"label\":\"None\"}";
    for (const char* item : fpm::kItemChoices)
        out += std::string(",{\"value\":\"") + item + "\",\"label\":\"" + item + "\"}";
    return out + "]";
}

std::string node(std::string_view key, std::string_view title, std::string_view description,
                 std::string_view category, std::string_view type, std::string current,
                 std::string def, std::string_view extra = {}) {
    return "{\"id\":" + jq(key) + ",\"key\":" + jq(key) + ",\"title\":" + jq(title) +
           ",\"description\":" + jq(description) + ",\"category\":" + jq(category) +
           ",\"type\":" + jq(type) + ",\"default_value\":" + jq(def) +
           ",\"current_value\":" + jq(current) + std::string(extra) + "}";
}

std::string sliderExtra(float lo, float hi) {
    return ",\"min_value\":" + jq(numText(lo)) + ",\"max_value\":" + jq(numText(hi)) + ",\"step\":\"0.01\"";
}

// Mod Menu schema: categories, sliders, toggles and item dropdowns.
std::string buildSchema(const fpm::Settings& c) {
    const fpm::Settings d;
    const std::string items = ",\"style\":\"dropdown\",\"options\":" + itemOptions();
    std::string nodes;
    auto add = [&](const std::string& n) { nodes += (nodes.empty() ? "" : ",") + n; };
    add(node("camX", "Camera X (right)", "Moves the camera left or right. 0 = default.", "camera", "slider_float",
             numText(c.x), numText(d.x), sliderExtra(-1.0f, 1.0f)));
    add(node("camY", "Camera Y (height)", "Eye height. 1.62 = default, so the view does not move.", "camera",
             "slider_float", numText(c.y), numText(d.y), sliderExtra(1.0f, 2.2f)));
    add(node("camZ", "Camera Z (forward)", "Moves the camera forward or back. 0.25 = default.", "camera",
             "slider_float", numText(c.z), numText(d.z), sliderExtra(-0.5f, 1.0f)));
    add(node("handItems", "Vanilla Hands item",
             "Holding this item shows vanilla hands and arms in first person. The FPM body stays on.", "items",
             "choice", c.handItems.empty() ? "none" : c.handItems, "none", items));
    add(node("disableItems", "Disable Mods item",
             "Holding this item turns the whole FPM view off, as if the mod were disabled.", "items", "choice",
             c.disableItems.empty() ? "none" : c.disableItems, "none", items));
    add(node("noDither", "Disable mob dithering", "Stops mobs from fading out close to the camera.", "misc",
             "toggle", boolText(c.noDither), boolText(d.noDither)));
    add(node("enabled", "Enabled", "Turns the First Person Model view on or off.", "misc", "toggle",
             boolText(c.enabled), boolText(d.enabled)));
    return "{\"version\":2,\"default_category\":\"camera\",\"categories\":["
           "{\"id\":\"camera\",\"title\":\"Camera\"},{\"id\":\"items\",\"title\":\"Items\"},"
           "{\"id\":\"misc\",\"title\":\"Misc\"}],\"nodes\":[" + nodes + "]}";
}

void onConfig(std::string_view, std::string_view key, std::string_view value) {
    bool changed = false;
    {
        std::lock_guard lock(gLock);
        changed = gCfg.set(key, value);
        if (changed && !gCfg.save(gCfgPath))
            pl::log::Logger::getOrCreate("FPM").error("cannot save {}", gCfgPath);
    }
    if (changed) gMenu.setSchema(kMenuId, buildSchema(snapshot()));
}
void onToggle(std::string_view id, bool on) { onConfig(id, "enabled", on ? "true" : "false"); }

class FpmMod {
public:
    bool load() {
        GlossInit(true);
        const std::filesystem::path dir = mSelf.getConfigDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        gCfgPath = (dir / "fpm.cfg").string();
        gCfg.load(gCfgPath);
        if (!resolve(gActorFlag, kActorFlagSig)) return fail("actorFlag");
        if (!resolve(gMatrixTop, "0A ?? 42 A9 E8 03 00 AA 0B 04 40 F9 29 01 0A 8B")) return fail("matrixTop");
        if (!resolve(gCameraDeps, "FF 43 05 D1 FD 7B 11 A9 FC 93 00 F9 F6 57 13 A9 F4 4F 14 A9 FD 43 04 91 55 D0 3B D5 F3 03 00 AA A8 16 40 F9 A8 83 1F F8 ?? ?? ?? ?? E8 03 01 91 ?? ?? ?? ?? E0 07 42 AD 76 F2 04 91 E3 33 40 FD")) return fail("cameraDeps");
        if (!resolve(gItemName, "FD 7B BE A9 F3 0B 00 F9 FD 03 00 91 08 04 40 F9 28 01 00 B4 13 01 40 F9 F3 00 00 B4 E0 03 13 AA")) return fail("itemName");
        for (auto& h : gHooks) {
            h.target = reinterpret_cast<void*>(pl::memory::resolveSignature(h.sig, kGame));
            if (!h.target) return fail(h.name); // all or nothing
        }
        registerMenu(); // non-fatal: a missing menu never stops the hooks
        return true;
    }
    bool enable() {
        for (auto& h : gHooks)
            if (pl::memory::hook(h.target, h.detour, h.original) != 0) {
                disable();
                return fail(h.name);
            }
        return true;
    }
    bool disable() {
        for (auto& h : gHooks)
            if (h.target && *h.original) {
                pl::memory::unhook(h.target, h.detour);
                *h.original = nullptr;
            }
        return true;
    }
    bool unload() { gMenu.disconnect(); return disable(); }
    pl::mod::NativeMod& mSelf = *pl::mod::NativeMod::current();

    void registerMenu() {
        if (!gMenu.connect()) {
            pl::log::Logger::getOrCreate("FPM").warn("mod menu not available; settings still come from fpm.cfg");
            return;
        }
        const fpm::Settings c = snapshot();
        fpm::menu::ModuleInfo info;
        info.moduleId = kMenuId;
        info.displayName = "First Person Model";
        info.description = "Camera position, Vanilla Hands and Disable Mods items. Held-item options need item detection.";
        info.modId = mSelf.getId();
        info.defaultEnabled = c.enabled;
        info.hideInHudEditor = true;
        info.onToggle = onToggle;
        info.onConfigChanged = onConfig;
        using T = fpm::menu::ConfigType;
        info.configs = {
            {"camX", "Camera X (right)", T::SliderFloat, numText(c.x), "-1.00", "1.00", ""},
            {"camY", "Camera Y (height)", T::SliderFloat, numText(c.y), "1.00", "2.20", ""},
            {"camZ", "Camera Z (forward)", T::SliderFloat, numText(c.z), "-0.50", "1.00", ""},
            {"handItems", "Vanilla Hands item", T::Radio, c.handItems.empty() ? "none" : c.handItems, "", "", ""},
            {"disableItems", "Disable Mods item", T::Radio, c.disableItems.empty() ? "none" : c.disableItems, "", "", ""},
            {"noDither", "Disable mob dithering", T::Toggle, boolText(c.noDither), "", "", ""},
        };
        if (!gMenu.registerModule(info, buildSchema(c))) {
            gMenu.disconnect();
            pl::log::Logger::getOrCreate("FPM").warn("mod menu registration failed; settings still come from fpm.cfg");
        }
    }
    static bool fail(const char* what) {
        pl::log::Logger::getOrCreate("FPM").error("failed: {}", what);
        return false;
    }
};
FpmMod& getModInstance() { static FpmMod mod; return mod; }
}
PL_REGISTER_MOD(FpmMod, getModInstance())
