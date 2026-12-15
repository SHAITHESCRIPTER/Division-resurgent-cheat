# DivResOverlay

External ESP / aimbot overlay for **Tom Clancy's The Division Resurgence** (PC).
ImGui + DirectX 11, no injection, no driver.

## Features

- Box / skeleton / name / distance / health ESP
- Loot and container ESP
- Aimbot with FOV gate, smoothing, bone selection, optional ControlRotation write
- Auto-jump
- Live `names.txt` and `bones.txt` dumpers for offset discovery
- Every offset and class name configurable from `DivResOverlay.ini`

## Build

### GitHub Actions
Push, then **Actions → build → latest run → Artifacts**.

### Termux (cross-compile)
```sh
pkg install -y cmake ninja git mingw-w64
./build.sh
```

### Visual Studio 2022
```bat
build.bat
```

## First run

1. Run `DivResOverlay.exe` **as administrator**.
2. Launch the game, press `INSERT`.
3. If `GObjects` shows `0x0`, the signature is stale. Find the real address and set
   `RVA_GObjects = address - module_base`.
4. Click **Dump names.txt**, find your player / AI / loot class names, fill in `[game]`.
5. Click **Dump bones.txt** on a live character, copy the head/spine indices into `BoneIndices`.
6. Enable ESP. Only then touch the aimbot.

## Hotkeys

| Key | Action |
|---|---|
| `INSERT` | Toggle menu |
| `END` | Save config and exit |
| `Mouse4` | Hold to aim |

## Offsets

`Actor_Health`, `Actor_Team` and `Mesh_BoneNames` ship as `0x0` — they are per-class
and must be found in ReClass. Health bars, team filtering and bone dumping stay
disabled until you set them.

## Detection

ACE is a kernel driver. External read-only cheats are the low-risk tier; expect
PvE to be safe and Dark Zone to be a coin flip after a ban wave. Use a throwaway
account first.

## Credits

- ImGui — ocornut
- Layout references — UnknownCheats UE4 threads
