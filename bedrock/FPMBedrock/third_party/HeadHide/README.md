# HeadHide

Hide a player bone (head, or any other) on Minecraft Bedrock native. No resource pack.

Proven on `libminecraftpe.so` 1.26.44 / 1.26.45 ARM64.

MIT. Copy into any LeviLauncher mod.

## Hook

`AnimationComponent::getBoneOrientations`. After it returns, match `head` / `hat` / `helmet` and zero the 4x4 and TRS.

```cpp
void* hook(void* self, int hierarchy, int missingOk) {
    void* vec = orig(self, hierarchy, missingOk);
    if (headhide::isLocalWorldHead(self, vec, localPlayer, hx, hy, hz, uiScope))
        headhide::hideHeadBones(vec);
    return vec;
}
```

Headers: `include/headhide/`. Example: `example/GetBoneOrientationsHook.cpp`.

## License

MIT.

## Contributors

- [RadiantByte](https://github.com/RadiantByte)
- [Viablecobra](https://github.com/Viablecobra)
