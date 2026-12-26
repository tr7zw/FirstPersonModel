// Single source of truth for user settings (also what the menu is filled with).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <string_view>

namespace fpm {
struct Settings {
    bool enabled = true, noDither = true;
    float x = 0.0f, y = 1.62f, z = 0.25f; // right, eye height, forward (FPM stand = 0.25)
    std::string disableItems, handItems;  // "torch, ns:glock"

    bool set(std::string_view key, std::string_view v) {
        const std::string s(v);
        auto num = [&](float& out, float lo, float hi) {
            char* end = nullptr;
            float f = std::strtof(s.c_str(), &end);
            if (end == s.c_str() || f != f) return false;
            out = f < lo ? lo : f > hi ? hi : f; // absolute value, never accumulated
            return true;
        };
        if (key == "camX") return num(x, -1.0f, 1.0f);
        if (key == "camY") return num(y, 1.0f, 2.2f);
        if (key == "camZ") return num(z, -0.5f, 1.0f);
        if (key == "enabled") { enabled = s == "true" || s == "1"; return true; }
        if (key == "noDither") { noDither = s == "true" || s == "1"; return true; }
        if (key == "disableItems") { disableItems = s == "none" ? "" : s; return true; }
        if (key == "handItems") { handItems = s == "none" ? "" : s; return true; }
        return false;
    }
    void load(const std::string& path) {
        std::ifstream in(path);
        for (std::string line; std::getline(in, line);) {
            auto eq = line.find('=');
            if (eq != std::string::npos) set(line.substr(0, eq), line.substr(eq + 1));
        }
    }
    bool save(const std::string& path) const {
        std::ofstream out(path, std::ios::trunc);
        out << "enabled=" << (enabled ? "true" : "false") << "\nnoDither=" << (noDither ? "true" : "false")
            << "\ncamX=" << fmtNum(x) << "\ncamY=" << fmtNum(y) << "\ncamZ=" << fmtNum(z)
            << "\ndisableItems=" << disableItems << "\nhandItems=" << handItems << "\n";
        return out.good();
    }
    static std::string fmtNum(float f) { char b[16]; std::snprintf(b, sizeof b, "%.2f", f); return b; }
};

// Items offered in the Mod Menu dropdowns. "none" (first) means no item.
inline constexpr const char* kItemChoices[] = {
    "torch", "lantern", "shield", "bow", "crossbow", "spyglass", "map", "clock", "compass",
    "fishing_rod", "trident", "totem_of_undying", "firework_rocket", "ender_pearl",
    "flint_and_steel", "bucket", "golden_apple"};

// "ns:name" matches "ns:name"; "name" matches any namespace.
inline bool listHas(std::string_view list, std::string_view item) {
    if (item.empty()) return false;
    const auto colon = item.find(':');
    const auto bare = colon == std::string_view::npos ? item : item.substr(colon + 1);
    while (!list.empty()) {
        const auto cut = list.find_first_of(", ");
        const auto tok = list.substr(0, cut);
        if (!tok.empty() && (tok == item || tok == bare)) return true;
        if (cut == std::string_view::npos) break;
        list.remove_prefix(cut + 1);
    }
    return false;
}
}
