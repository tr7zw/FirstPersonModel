# HeadHide

Esconde um osso do jogador (cabeça ou outro) no Minecraft Bedrock nativo. Sem resource pack.

Provado em `libminecraftpe.so` 1.26.44 / 1.26.45 ARM64.

MIT. Copie para qualquer mod LeviLauncher.

## Hook

`AnimationComponent::getBoneOrientations`. Depois do retorno, case `head` / `hat` / `helmet` e zere o 4x4 e o TRS.

Headers: `include/headhide/`. Exemplo: `example/GetBoneOrientationsHook.cpp`.

## License

MIT.

## Contributors

- [RadiantByte](https://github.com/RadiantByte)
- [Viablecobra](https://github.com/Viablecobra)
