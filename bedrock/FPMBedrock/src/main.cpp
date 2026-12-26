// Phase 1: local body visible in first person, head hidden.
// Signatures/layout: MC 26.62 arm64, re-located from BetterViewBobbing 2.4.0
// (TheRealBatu) and HeadHide (MIT).
#include <atomic>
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

void* localPlayer(void* client) {
    if (!client) return nullptr;
    auto vt = *reinterpret_cast<void***>(client);
    return reinterpret_cast<void* (*)(void*)>(vt[0xF8 / 8])(client);
}

// Runtime check for offsets that static analysis could not confirm.
void diag(void* client, void* actor) {
    static std::atomic<unsigned> calls{0};
    unsigned n = calls.fetch_add(1);
    if (n % 2000 != 0 || n >= 40000) return;
    pl::log::Logger::getOrCreate("FPM").info(
        "diag client={} actor={} ui={} persp={} glide={}", client != nullptr, actor != nullptr,
        actor ? headhide::actorIsUi(actor) : false, gPerspective.load(),
        actor ? gActorFlag(static_cast<char*>(actor) + 8, 32) : false);
}

bool active(void* client) {
    void* actor = localPlayer(client);
    diag(client, actor);
    if (!actor || headhide::actorIsUi(actor)) return false;
    fpm::State s{};
    s.firstPerson = gPerspective.load() == 0;
    s.gliding = gActorFlag(static_cast<char*>(actor) + 8, 32);
    // TODO: sleeping / riptide / swim transition / spyglass (flags not verified)
    return fpm::isActive(s);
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
    if (!active(client)) return v;
    return tCrosshairDepth == 0; // false inside crosshair pass, so it still draws
}
void hCrosshair(void* a, void* b, void* c, void* d, int e) {
    ++tCrosshairDepth;
    oCrosshair(a, b, c, d, e);
    --tCrosshairDepth;
}
bool hHandObjects(void* screen, void* levelRenderer) {
    if (screen && active(*reinterpret_cast<void**>(static_cast<char*>(screen) + 0x1A0)))
        return false; // FPM default: vanilla hands OFF
    return oHandObjects(screen, levelRenderer);
}
// Read-only probe: logs bone fields so the body offset can be written safely.
void probe(void* vec) {
    static std::atomic<unsigned> calls{0};
    unsigned n = calls.fetch_add(1);
    if (n % 600 != 0 || n >= 6000) return;
    auto* v = static_cast<headhide::BoneVector*>(vec);
    if (!v->begin || v->end <= v->begin) return;
    size_t bytes = v->end - v->begin;
    if (bytes % headhide::kBoneStride || bytes / headhide::kBoneStride > 128) return;
    auto& log = pl::log::Logger::getOrCreate("FPM");
    for (char* b = v->begin; b != v->end; b += headhide::kBoneStride) {
        char name[23] = {};
        for (int off : {0x08, 0x10}) {
            unsigned char len = static_cast<unsigned char>(b[off]);
            if (!(len & 1) && len > 0 && (len >> 1) <= 22) { std::memcpy(name, b + off + 1, len >> 1); break; }
        }
        float f[12];
        std::memcpy(f, b + 0x70, 9 * sizeof(float));      // +70 pos?, +7C rot?, +88 scale
        std::memcpy(f + 9, b + 0xD0, 3 * sizeof(float));  // pivot
        log.info("#{} {} 70=({},{},{}) 7C=({},{},{}) 88=({},{},{}) pivot=({},{},{})", n / 600, name,
                  f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11]);
    }
}
void* hBones(void* self, int hierarchy, int missingOk) {
    void* vec = oBones(self, hierarchy, missingOk);
    void* client = gClient.load();
    if (vec && self && active(client) && headhide::animHoldsActor(self, localPlayer(client)))
    {
        probe(vec); // before hiding, so head values are still intact
        headhide::hideHeadBones(vec);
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
 {"getBoneOrientations",
  "FD 7B BF A9 FD 03 00 91 09 70 41 F9 69 06 00 B4 20 01 67 9E 28 7C 40 93 00 58 20 0E 00 38 30 2E 0C 00 26 1E 9F 05 00 F1",
  (void*)hBones, (void**)&oBones, nullptr},
};
constexpr const char* kActorFlagSig = "09 04 40 F9 6A DE 84 52 8A CE B8 72 2B A1 43 A9";

class FpmMod {
public:
    bool load() {
        GlossInit(true);
        gActorFlag = reinterpret_cast<bool (*)(void*, int)>(
            pl::memory::resolveSignature(kActorFlagSig, kGame));
        if (!gActorFlag) return fail("actorFlag");
        for (auto& h : gHooks) {
            h.target = reinterpret_cast<void*>(pl::memory::resolveSignature(h.sig, kGame));
            if (!h.target) return fail(h.name); // all or nothing
        }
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
    bool unload() { return disable(); }
private:
    static bool fail(const char* what) {
        pl::log::Logger::getOrCreate("FPM").error("failed: {}", what);
        return false;
    }
};
FpmMod gMod;
}
PL_REGISTER_MOD(FpmMod, gMod)
