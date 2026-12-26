# FPMBedrock review (phase 1b)

Target asked for: Minecraft Bedrock Android 1.26.62.1 (26.62), LeviLauncher Android 1.7.3.

## 1. Build status

| Check | Result |
|---|---|
| `src/main.cpp` compiles (aarch64, preloader-android 0.2.2 headers, fmt 11.2.0) | Fixed: failed as uploaded (see 2a). Now compiles to an AArch64 ELF object. |
| `tests/logic_test.cpp` static asserts (host g++, C++20) | Pass |
| CMake configure against preloader-android 0.2.2 | Fixed (see 2b). Not run: needs the Android NDK. |
| Android `.so` link, load in LeviLauncher, hooks resolving | **Not verified.** No NDK and no device in this sandbox. |

Build caveat: the compile check used the glibc aarch64 target with a stub `android/log.h`, because the Android NDK is not reachable from this sandbox. It proves the port's own C++ is valid. It does not prove the Android link or runtime.

## 2. Fixes applied in this copy

a. `src/main.cpp`: `Logger::getOrCreate()` returns a reference in preloader 0.2.2, but the code used `->` in two places (compile error). Changed to `.`, and `auto` to `auto&` to avoid copying the logger.

b. `CMakeLists.txt`: `SOURCE_SUBDIR cmake/preloader-sdk` does not exist in preloader-android 0.2.2, 0.2.1, or 0.2.3. The CMake project is at the repo root. Also `pl/Gloss.h` lives under `src/`, so that include path is now added. The unused nlohmann/pfr/magic_enum/fmt declarations were removed; preloader fetches what it needs itself.

## 3. Version risk (NOT fixed, needs your signatures)

- The 9 hook/actor signatures in `src/main.cpp` come from BetterViewBobbing and HeadHide for **MC 1.26.45.1**. They are not verified for 1.26.62.1, and the game code has changed since then.
- `manifest.json` has `"minecraft_versions": ["1.26.4*"]`. That pattern does **not** match `1.26.62.1`, so LeviLauncher will probably refuse to load the mod. Change it to `1.26.62*` only after the signatures are re-verified.
- The loader is all-or-nothing: if any signature misses, it logs `failed: <name>` and hooks nothing. That is the safe failure mode, but the mod will do nothing.
- Re-scan with the 1.26.62.1 `libminecraftpe.so`. Check `actorFlag`, `perspective`, `renderPlayerModel`, `crosshair`, `firstPersonObjects` and `getBoneOrientations`, plus the offsets used by `hHandObjects` (`screen+0x170`) and the bone layout (`+0x70`, `+0x7C`, `+0x88`, `+0xD0`).
- `kPlayerRenderScale` (0.9375) is marked "verify on device".
- The `probe()` bone logger writes up to 6000 log lines. Remove it before release.

## 4. Resources present in the Java FPM but missing from this port

Compared with `src/` and `FPVersionless/` in this repo:

1. **Config file (`config/firstperson.json`)**. The Java mod stores `xOffset`, `sneakXOffset`, `sitXOffset`, `enabledByDefault`, `renderStuckFeatures`, `vanillaHandsMode`, `dynamicMode`, `vanillaHandsSkipSwimming`, `autoVanillaHands`, `autoToggleModItems`, `hiddenLayers`, with a config upgrader. The port hard-codes constants in `Logic.hpp`.
2. **Toggle key (F6, `key.firstperson.toggle`) and the enabled state.** The port is always on, with no key.
3. **Vanilla hands modes.** Java has OFF / ALL / ALL_DOUBLE / ITEMS, dynamic mode, and a skip-while-swimming option. The port hard-codes vanilla hands OFF.
4. **Auto vanilla hands and disable-items lists** (antique atlas, filled maps, Create tools, Exposure camera, and so on). Not in the port.
5. **Arrows and stings** (`renderStuckFeatures`, `StuckInBodyLayerMixin`). Not handled.
6. **Activation cases.** Sleeping, riptide / auto spin attack, swim transition, and spyglass (scoping) are TODO in `active()`. Scoping is the one to fix first: without it, the body stays in view while you aim the spyglass.
7. **Body offsets for swimming, crawling, and vehicles.** `Logic.hpp` has the constants, but nothing uses them. Sitting uses the same `kVehicle` value and has no sit offset setting.
8. **Fishing bobber position** (`FishingBobberRendererMixin`). Not ported, so the line may anchor to the wrong hand.
9. **Armor and custom head layer hiding** (`ArmorFeatureRendererMixin`, `CustomHeadLayerMixin`). The port relies on HeadHide bone hiding only; check helmets and custom heads on device.
10. **Entity scale and rider body rotation** (`calculateBodyRot`, `getEntityScale`). Not ported.
11. **Mod support and public API.** Freecam and PlayerAnimator support, and the `FirstPersonAPI` offset and activation handlers. Not ported.
12. **Config screen, Mod Menu entry, and 10 translations.** Not ported. The README lists the config menu as not done.
13. **Hidden layers ("Show Layers") and the tests.** The Java unit tests (`src/test`) and the Bedrock `tests/logic_test.cpp` are not wired into CMake, so only the static asserts run, and only when compiled by hand.

## 5. Next steps

1. Re-verify the signatures against the 1.26.62.1 `libminecraftpe.so`, then update `manifest.json` and the README version.
2. Test on device with the Levi 1.7.3 log (`adb logcat | grep FPM`). Look for `failed:` lines first.
3. Add scoping, sleeping, and riptide checks; then the config and vanilla-hands modes.

## 6. 26.62 update (unverified)

The 26.62 drop changed the hook signatures and offsets, which were re-located by hand, not against a 26.62 binary:
- `perspective` signature: two bytes changed (`B9 42 F9` to `B5 42 F9`, `E1 41 F9` to `E5 41 F9`).
- `renderPlayerModel`, `firstPersonObjects`: one byte each changed.
- `crosshair`, `getBoneOrientations`: longer tails appended to the signatures.
- Vtable index for the local player: `0x100` to `0xF8`.
- Hand-visibility screen offset: `0x170` to `0x1A0`.
- A `diag()` log line was added to check these at runtime (logs `FPM diag ...`).

Compile fixes kept from the previous version: `Logger` is a reference (`.`, not `->`), and the CMake layout is preloader 0.2.2's root project. The 26.62 drop had reverted both.

Still need a device check: `failed: <name>` lines in the Levi log, or `diag` lines confirming the actor and perspective values.
