# FPMBedrock (phase 1 for 26.62, not yet tested on a device)
Client-only native mod. Target: MC Bedrock 26.62 arm64, LeviLauncher.

## Build (no PC toolchain needed)
1. Create a PRIVATE GitHub repo and upload the contents of this folder (including `.github`).
2. Actions tab > build > Run workflow. Download the `FPMBedrock` artifact.

Install: mods/FPMBedrock/{manifest.json, libFPMBedrock.so}
Disable BetterViewBobbing while testing (same functions are hooked).

## Mod Menu
- Camera X/Y/Z: right, eye height (1.62 = vanilla), forward (0.25 = FPM).
- Items: comma separated, e.g. `torch, ns:glock`. Read names from the log line `held item:`.
- Saved to <mod config dir>/fpm.cfg.

## Device test
1. Change Y, close and reopen the menu, restart the game: value and view must stay the same.
2. Hold a listed item: mod off / vanilla hands.
3. Dithering: body stays solid with the video option left on.
4. Sleeping, gliding, third person, inventory paper doll.

## Credits
First Person Model (tr7zw, MIT), HeadHide (MIT), signatures from BetterViewBobbing (TheRealBatu).
