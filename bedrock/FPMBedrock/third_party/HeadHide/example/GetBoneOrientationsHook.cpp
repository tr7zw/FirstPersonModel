

#include <headhide/BoneHide.hpp>
#include <headhide/Identity.hpp>
#include <headhide/Signatures.hpp>

using GetBoneOrientationsFn = void* (*)(void* self, int hierarchyIndex, int missingIsOkay);

static GetBoneOrientationsFn orig = nullptr;

extern void* g_localPlayer;
extern float g_headX, g_headY, g_headZ;
extern bool  g_uiRender;

extern "C" void* getBoneOrientations_hook(void* self, int hierarchyIndex, int missingIsOkay) {
    void* vec = orig ? orig(self, hierarchyIndex, missingIsOkay) : nullptr;
    if (headhide::isLocalWorldHead(self, vec, g_localPlayer,
                                   g_headX, g_headY, g_headZ, g_uiRender)) {
        headhide::hideHeadBones(vec);
    }
    return vec;
}

