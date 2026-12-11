# Build & patch notes

## Build

Use MSVC x64, Git, and Fatal Bullet UE4SS source at `17e30d5c`. Initialize the `deps/first/Unreal` submodule and use the matching Shipping x64 `UE4SS.dll`.

```powershell
.\build.ps1 -Ue4ssSource 'C:\src\RE-UE4SS' -Ue4ssDll 'C:\game\ue4ss\UE4SS.dll'
```

The script writes the ZIP to `dist/`. Pass `-ModsDirectory` to also install into an existing UE4SS Mods directory.

## Patch behavior

- Removes `BrightModulationColor` from `HairBase00` in memory. It doesn't replace `MeshVisualCustomizeData` or modify other palettes.
- If a replacement asset puts another parameter after `BrightModulationColor`, the patch skips it to preserve the remaining colors.
- Check `ue4ss/UE4SS.log` for `[Better Graphics]`. To disable the patch, remove `BetterGraphics/enabled.txt` and restart the game.

## Credits

- **eluwave** — Better Graphics.
- **Sol 6.2**
- **UE4SS Team** — UE4SS.
