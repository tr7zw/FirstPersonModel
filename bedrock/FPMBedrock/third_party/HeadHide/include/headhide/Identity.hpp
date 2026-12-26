#pragma once

#include "BoneHide.hpp"

#include <cstddef>
#include <cstdint>
#include <cmath>

namespace headhide {

inline constexpr std::size_t kAnimGroup     = 0x304;
inline constexpr std::size_t kAnimOwner     = 0x308;
inline constexpr std::size_t kAnimSizeServer = 0x330;
inline constexpr std::size_t kAnimSizeClient = 0x380;
inline constexpr std::size_t kActorUiFlag   = 0x16c;

inline bool actorIsUi(void* actor) {
    if (!actor) return false;
    return *reinterpret_cast<unsigned char*>(
               reinterpret_cast<std::uintptr_t>(actor) + kActorUiFlag) != 0;
}

inline bool animHoldsActor(void* anim, void* actor) {
    if (!anim || !actor) return false;
    const auto group = *reinterpret_cast<std::uint32_t*>(
        reinterpret_cast<char*>(anim) + kAnimGroup);
    std::size_t bytes = kAnimSizeServer;
    if (group <= 5 && group != 2) bytes = kAnimSizeClient;
    auto* words = reinterpret_cast<void**>(anim);
    const std::size_t n = bytes / sizeof(void*);
    for (std::size_t i = 0; i < n; ++i) {
        if (words[i] == actor) return true;
    }
    return false;
}

inline bool translationNear(float x, float y, float z,
                            float hx, float hy, float hz,
                            float maxDistSq = 4.0f) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
    if (!std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz)) return false;
    const float dx = x - hx;
    const float dy = y - hy;
    const float dz = z - hz;
    return (dx * dx + dy * dy + dz * dz) <= maxDistSq;
}

inline bool headBoneNearWorld(char* bone, float hx, float hy, float hz,
                              float maxDistSq = 4.0f) {
    auto* m = reinterpret_cast<float*>(bone + kBoneMatrix);
    if (translationNear(m[12], m[13], m[14], hx, hy, hz, maxDistSq)) return true;
    if (translationNear(m[3],  m[7],  m[11], hx, hy, hz, maxDistSq)) return true;
    auto* t = reinterpret_cast<float*>(bone + kBoneWorld);
    return translationNear(t[0], t[1], t[2], hx, hy, hz, maxDistSq);
}

inline bool vectorHeadNearWorld(void* vectorPtr, float hx, float hy, float hz,
                                float maxDistSq = 4.0f) {
    if (!vectorPtr) return false;
    auto* view = reinterpret_cast<BoneVector*>(vectorPtr);
    if (!view->begin || !view->end || view->end <= view->begin) return false;
    const std::size_t bytes = static_cast<std::size_t>(view->end - view->begin);
    if (bytes % kBoneStride != 0) return false;
    const std::size_t count = bytes / kBoneStride;
    if (count == 0 || count > kMaxBones) return false;
    for (std::size_t i = 0; i < count; ++i) {
        char* bone = view->begin + i * kBoneStride;
        if (isHeadBone(bone) && headBoneNearWorld(bone, hx, hy, hz, maxDistSq)) {
            return true;
        }
    }
    return false;
}

inline bool isLocalWorldHead(void* anim, void* vectorPtr, void* localActor,
                             float hx, float hy, float hz,
                             bool uiRenderScope,
                             float maxDistSq = 4.0f) {
    if (uiRenderScope) return false;
    if (localActor && actorIsUi(localActor)) return false;
    if (animHoldsActor(anim, localActor) && !actorIsUi(localActor)) return true;
    return vectorHeadNearWorld(vectorPtr, hx, hy, hz, maxDistSq);
}

}
