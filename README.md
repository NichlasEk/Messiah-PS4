# Messiah-PS4

A **60 FPS static x86-32 → x86-64 recompilation port of Shiny Entertainment's *Messiah* (2000) for PlayStation 4** (and Linux PC), powered by Vulkan/OpenGNM, ScePad, SceAudioOut, and the clean **EutherPort** browser-based PS4 installer.

![Messiah PS4 Native 16:9 Gameplay](recomp/assets/screenshots/gameplay_16_9.png)

> **Legal Notice:** Neither this repository nor the **EutherPort Messiah Installer** `.pkg` contains any copyrighted game code or game assets from *Messiah*. You must own and supply your own legal **GOG.com PC copy of *Messiah*** (please purchase the game on [GOG.com](https://www.gog.com/en/game/messiah) before installing — only the GOG edition of `MessiahD3D.exe` is supported). All x86 lifting, C99 compilation, linking, and PS4 FSELF packaging happen locally in your web browser from your own files.

---

## Features

- **Full 60 FPS on real PS4 hardware** via Vulkan/OpenGNM (`libvulkan_ps4`) with 7 custom pipelines (opaque, alpha-blend, additive, multiplicative, and overlay passes), hardware Z-buffering, bilinear filtering, and perspective-correct UV mapping.
- **Native 16:9 Widescreen (`854×480`)** with on-the-fly centered 16:9 splash screen padding and **live 4:3 Pillarbox toggle**.
- **In-Game PS4 Quick Menu (`L3 + R3`)** featuring live Aspect Ratio switching (`16:9 WIDE` ↔ `4:3 PILLAR`) and a built-in **Cheat Menu** (God Mode, Cheat Keys, Freeze Enemy AI, Teleport Up/Fly, Teleport Forward, Spawn Weapon/Actor, Wireframe).
- **Full Audio**: DirectSound 3D spatialized sound effects + Audiere Ogg Vorbis music mixed to 48 kHz stereo via `SceAudioOut`.
- **Clean EutherPort Installer (`EPRT00001`)**: Zero copyrighted bytes distributed. Features a 60 FPS PS4 demoscene cracktro + QR code, original cyberpunk tracker soundtrack (*Faktura Ascension* `.mod` / `.ogg`), and a PC browser UI with live FFT equalizer supporting both unpacked folders and `.zip` archives.

---

## Screenshots

| Native 16:9 Gameplay | In-Game PS4 Menu (`L3 + R3`) |
| :---: | :---: |
| ![Gameplay 16:9](recomp/assets/screenshots/gameplay_16_9.png) | ![PS4 Cheat Menu](recomp/assets/screenshots/ps4_cheat_menu.png) |

### EutherPort PS4 Browser Installer
![EutherPort Messiah Installer Web UI](recomp/assets/screenshots/installer_webui.png)

---

## How to Install on PS4 (Recommended — EutherPort Installer)

### Requirements
- A jailbroken PS4 running **GoldHEN** (with Package Installer) on your local network.
- A PC (Windows, Linux, or macOS) with **Firefox** or **Chrome** on the same network.
- Your own legally purchased **GOG.com version of *Messiah*** ([buy it on GOG.com](https://www.gog.com/en/game/messiah) first — other retail CD/Steam builds are not supported because the installer verifies the GOG `MessiahD3D.exe` SHA-256). Supply either the installed/unpacked game folder (`MessiahD3D.exe`, `pc/`, `Music/`) or a `.zip` archive of that folder.

### Step-by-Step Installation (~2 minutes)
1. **Download the clean installer** from the [**Releases**](https://github.com/NichlasEk/Messiah-PS4/releases) page:
   `EutherPort-Messiah-PS4-Installer-v1.0.pkg`
2. **Install & launch** `EutherPort Messiah Installer` on your PS4 via GoldHEN Package Installer.
   - Press **Triangle** on your DualShock 4 at any time to mute/unmute the installer music.
3. On your PC (same Wi-Fi/LAN), open the URL shown on your TV (`http://eutherport.local` or `http://<PS4_IP>:8080`, or scan the QR code) in **Firefox** or **Chrome**.
4. Click **Choose Folder** (select your installed *Messiah* folder containing `MessiahD3D.exe`) **or** click **Choose .ZIP Archive** / drag-and-drop a `.zip` of your *Messiah* folder.
5. Keep the browser tab and PS4 app open (~2 minutes):
   - Your browser verifies `MessiahD3D.exe` (SHA-256), lifts x86-32 → C99 in WASI Python, compiles all 17 units in parallel with WASM Clang (cached in IndexedDB), links `eboot.bin` with WASM LLD + `create-fself`, and transfers the game data to `/data/messiah/` on your PS4.
   - Your PS4 assembles and SHA-256-verifies the final game package at `/data/pkg/EutherPort-Messiah.pkg`.
6. Once the screen reports **DONE**, open **GoldHEN Package Installer** on your PS4 and install **`EutherPort-Messiah.pkg`**.
7. Launch **Messiah** from the PS4 home screen and enjoy!

---

## DualShock 4 Controls

| Button | Action |
| :--- | :--- |
| **Left Stick / D-Pad** | Move / Navigate menus |
| **Right Stick** | Look / Turn |
| **L1 / R1** | Strafe Left / Right |
| **Cross (`X`)** | Jump / Possess / Confirm |
| **Square** | Action / Interact |
| **Circle (`O`)** | Cancel / Dispossess |
| **Triangle** | Crouch |
| **R2** | Shoot / Primary Fire |
| **L2** | Grenade / Secondary |
| **L3** | Walk |
| **R3** | Freelook |
| **Options** | Pause / Game Menu |
| **Touchpad** | Objectives (`F5`) |
| **`L3 + R3`** | **Open Messiah PS4 Quick Menu (16:9 / 4:3 + Cheats)** |

### In-Game Quick Menu (`L3 + R3`)
- **D-Pad Up / Down**: Navigate menu
- **Cross (`X`)**: Toggle option / trigger cheat
- **Circle (`O`)** or **`L3 + R3`**: Close menu

---

## Building from Source (Developers)

See [recomp/README.md](recomp/README.md) for Linux SDL2/OpenGL and PS4 OpenOrbis build instructions, and [recomp/eutherport/README.md](recomp/eutherport/README.md) for rebuilding the clean EutherPort WASM installer package.

Optional PS4 debug logging is disabled by default (zero disk writes). To enable `/data/messiah/boot.log`, create an empty file at `/data/messiah/debug.flag` on the PS4.
