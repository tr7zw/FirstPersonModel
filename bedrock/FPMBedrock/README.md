# FPMBedrock (phase 1 for 26.62, not yet tested on a device)
Client-only native mod. Target: MC Bedrock 26.62 arm64, LeviLauncher.

## Build (no PC toolchain needed)
1. Create a PRIVATE GitHub repo and upload the contents of this folder (including `.github`).
2. Actions tab > build > Run workflow. Download the `FPMBedrock` artifact.

Install: mods/FPMBedrock/{manifest.json, libFPMBedrock.so}
Disable BetterViewBobbing while testing (same functions are hooked).

## Device test
1. Body visible, head/helmet hidden in first person.
2. Crosshair visible; third person and paper doll keep their head.
3. Gliding returns to vanilla view.

## Bone log
    adb logcat | grep FPM
Stand for a while, then sneak, and send the log. (Or use the launcher's log viewer.)

## Not done
- Body pull-back offset (values in src/Logic.hpp; bone position field unverified)
- Sleeping / riptide / swim transition / spyglass checks
- Vanilla hands modes, dynamic hands, config menu

## Credits
First Person Model (tr7zw, MIT), HeadHide (MIT), signatures from BetterViewBobbing (TheRealBatu).
