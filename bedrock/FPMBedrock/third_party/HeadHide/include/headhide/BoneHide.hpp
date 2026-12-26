#pragma once

#include "Hash.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace headhide {

inline constexpr std::size_t kBoneStride = 0xE0;
inline constexpr std::size_t kBoneHash   = 0x08;
inline constexpr std::size_t kBoneMatrix = 0x30;
inline constexpr std::size_t kBoneWorld  = 0x70;
inline constexpr std::size_t kMaxBones   = 128;

inline bool ssoEquals(const char* p, std::string_view want) {
    const auto b0 = static_cast<unsigned char>(p[0]);
    if (b0 & 1u) return false;
    const std::size_t n = static_cast<std::size_t>(b0 >> 1);
    if (n != want.size() || n == 0 || n > 22) return false;
    return std::string_view(p + 1, n) == want;
}

inline bool ssoLooksLikeHead(const char* p) {
    return ssoEquals(p, "head") || ssoEquals(p, "hat") || ssoEquals(p, "helmet")
        || ssoEquals(p, "Head") || ssoEquals(p, "Hat") || ssoEquals(p, "Helmet");
}

inline bool isHeadBone(char* bone) {
    const auto hash0 = *reinterpret_cast<std::uint64_t*>(bone);
    const auto hash8 = *reinterpret_cast<std::uint64_t*>(bone + kBoneHash);
    if (isHeadHash(hash0) || isHeadHash(hash8)) return true;
    return ssoLooksLikeHead(bone + 0x08) || ssoLooksLikeHead(bone + 0x10);
}

inline bool boneNameIs(char* bone, std::string_view name) {
    const std::uint64_t want = fnv1(name);
    if (*reinterpret_cast<std::uint64_t*>(bone) == want) return true;
    if (*reinterpret_cast<std::uint64_t*>(bone + kBoneHash) == want) return true;
    return ssoEquals(bone + 0x08, name) || ssoEquals(bone + 0x10, name);
}

inline void collapseBone(char* bone) {
    std::memset(bone + kBoneMatrix, 0, 0x40);
    std::memset(bone + kBoneWorld, 0, 0x28);
}

struct BoneVector {
    char* begin;
    char* end;
};

template <typename Match>
inline void hideBones(void* vectorPtr, Match&& match) {
    if (!vectorPtr) return;
    auto* view = reinterpret_cast<BoneVector*>(vectorPtr);
    if (!view->begin || !view->end || view->end <= view->begin) return;

    const std::size_t bytes = static_cast<std::size_t>(view->end - view->begin);
    if (bytes % kBoneStride != 0) return;
    const std::size_t count = bytes / kBoneStride;
    if (count == 0 || count > kMaxBones) return;

    for (std::size_t i = 0; i < count; ++i) {
        char* bone = view->begin + i * kBoneStride;
        if (match(bone)) collapseBone(bone);
    }
}

inline void hideHeadBones(void* vectorPtr) {
    hideBones(vectorPtr, [](char* bone) { return isHeadBone(bone); });
}

inline void hideNamedBone(void* vectorPtr, std::string_view name) {
    hideBones(vectorPtr, [&](char* bone) { return boneNameIs(bone, name); });
}

}
