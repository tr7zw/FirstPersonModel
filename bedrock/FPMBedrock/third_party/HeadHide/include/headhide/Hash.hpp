#pragma once

#include <cstdint>
#include <string_view>

namespace headhide {

inline constexpr std::uint64_t fnv1(std::string_view name) {
    if (name.empty()) return 0;
    std::uint64_t hash = 0xCBF29CE484222325ULL;
    for (char c : name) {
        hash = static_cast<std::uint64_t>(static_cast<unsigned char>(c))
             ^ (0x100000001B3ULL * hash);
    }
    return hash;
}

inline constexpr std::uint64_t kHashHead   = fnv1("head");
inline constexpr std::uint64_t kHashHat    = fnv1("hat");
inline constexpr std::uint64_t kHashHelmet = fnv1("helmet");
inline constexpr std::uint64_t kHashHeadC  = fnv1("Head");
inline constexpr std::uint64_t kHashHatC   = fnv1("Hat");

static_assert(kHashHead   == 0xf153217ed86ae247ULL, "FNV-1 head");
static_assert(kHashHat    == 0xd8c4c1186b9b0c08ULL, "FNV-1 hat");
static_assert(kHashHelmet == 0x3b70e40d69930b2eULL, "FNV-1 helmet");

inline bool isHeadHash(std::uint64_t hash) {
    return hash == kHashHead || hash == kHashHat || hash == kHashHelmet
        || hash == kHashHeadC || hash == kHashHatC;
}

}
