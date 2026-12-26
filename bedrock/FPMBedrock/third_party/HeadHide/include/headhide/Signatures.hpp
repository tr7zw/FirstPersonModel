#pragma once

#include <string_view>

namespace headhide {

inline constexpr std::string_view kGetBoneOrientations_12645 =
    "FD 7B BF A9 FD 03 00 91 09 70 41 F9 69 06 00 B4 20 01 67 9E 28 7C 40 93 00 58 20 0E 00 38 30 2E ?? 00 26 1E 9F 05 00 F1";

inline constexpr std::string_view kGetBoneOrientations =
    "FD 7B BF A9 FD 03 00 91 09 70 41 F9 69 06 00 B4 20 01 67 9E 28 7C 40 93 00 58 20 0E 00 38 30 2E 0C 00 26 1E";

inline constexpr std::string_view kActorUiRender =
    "FF C3 07 D1 EA BB 00 FD E9 23 18 6D FD 7B 19 A9 FC 6F 1A A9 FA 67 1B A9 F8 5F 1C A9 F6 57 1D A9 F4 4F 1E A9 FD 43 06 91 5C D0 3B D5 29 00 80 52 F6 03 03 AA";

inline constexpr std::string_view kPaperDollRender =
    "FF 43 0D D1 E2 1B 00 F9 48 D0 3B D5 F3 03 00 AA E8 13 00 F9 E0 03 03 AA F4 03 06 AA 08 15 40 F9 F8 03 05 AA F7 03 04 AA";

inline constexpr std::string_view kDataDrivenRender =
    "E8 0F 19 FC FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF 03 0F D1 E2 57 00 F9";

}
