# EutherPort · Messiah PS4 Installer

Publik, 100% ren PS4-installer (`IV0000-EPRT00001_00-MESSIAHINSTALL01.pkg`, titel-ID `EPRT00001`) byggd på `OrbisRecompProvisioner` enligt samma modell som *Gradius V* och *Sonic Unleashed EutherPort*.

Installern innehåller **0 byte upphovsrättsskyddad spelkod eller speldata** (varken `MessiahD3D.exe`, rekompilerad x86-kod eller spelresurser). All x86→C99-översättning (`python.wasm` + ren Python x86-avkodare), kompilering (`wasm-clang`), länkning (`lld`) och FSELF-konvertering (`create-fself.wasm`) sker lokalt i spelarens webbläsare (Firefox/Chrome) från spelarens egen lagliga **Messiah (GOG/PC)**-mapp.

## Funktioner
- **Ny originalmusik ("Faktura Ascension")**: 4-kanals ProTracker `.mod` på PS4 (`Triangel` = mute/unmute) + Ogg Vorbis med **live FFT-equalizer** i PC-webbläsaren.
- **Grafik & demoscene-känsla på både PS4 och PC**: 60 FPS cracktro + QR-kod + artwork på PS4, och fullskärms-backdrop + omslagsbild + animerat cyberpunk-rutnät + musikkontroll i webbläsaren.
- **Smart dataöverföring**: Hoppar automatiskt över filer som redan finns i `/data/messiah/` på PS4:an och cachelagrar kompilerade objekt i webbläsarens IndexedDB.
- **Inbyggt i det färdiga spelet**: Äkta 16:9 widescreen (`854×480`), `L3 + R3` snabbmeny (växla 16:9 ↔ 4:3 + fuskmeny), 60 FPS Vulkan/OpenGNM, DualShock 4, SFX + Ogg-musik.

## Användning på PS4
1. Installera och starta **EutherPort Messiah Installer** (`EPRT00001`) på PS4.
2. Öppna adressen på TV:n (`http://eutherport.local` eller `http://<PS4_IP>:8080`, eller skanna QR-koden) i Firefox/Chrome på en dator på samma nätverk.
3. Klicka på **Välj Messiah-mapp** och peka ut din lagliga Messiah-mapp (`MessiahD3D.exe`, `pc/`, `Music/`, m.fl.).
4. Webbläsaren verifierar `MessiahD3D.exe`, översätter och kompilerar alla 17 C99-enheter parallellt, länkar `eboot.bin` och skickar spelfiler + `eboot.bin` över LAN till PS4:an.
5. PS4:an bygger det verifierade slutpaketet `/data/pkg/EutherPort-Messiah.pkg` (AES-XTS + SHA-256). Öppna GoldHEN Package Installer och installera det!

## Bygga om installern lokalt
```bash
# 1. Förbered ren runtime + WASM-verktygskedja + referens-EBOOT
python3 recomp/eutherport/browser/prepare_inputs.py
python3 recomp/eutherport/browser/compile_all.py
(cd recomp/build-eutherport/browser-compiler && node ../../eutherport/browser/link_game.cjs)

# 2. Bygg och validera ren installer-PKG
python3 recomp/eutherport/build_installer.py /sökväg/till/OrbisRecompProvisioner
```
Resultat: `recomp/build-eutherport/installer-pkg/IV0000-EPRT00001_00-MESSIAHINSTALL01.pkg`.
