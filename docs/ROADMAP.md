# Messiah på PS4

## Mål och nuläge den 19 november 2026

En ny spelare ska kunna börja ett nytt spel, besätta och lämna kroppar, lösa uppdragen, byta nivå, spara och ladda, och nå originalets slutsekvens. Framsteg mäts i sammanhängande spelförlopp. Linux används för snabba jämförelser, shadPS4 för den byggda Orbis-koden och fysisk PS4 för slutlig verifiering.

Den spelbara referenssträckan är fortfarande en del av Shipping Sector i City1. Originalets åtta SCN-register refererar till 319 olika 3DX-filer och alla namnen finns i den lokala installationen. City1 har 118 poster, City2 90, redlite 51, city3 35, C3_Mz 18, cryo 5 samt priest och satan en var. Detta mäter resurstillgång. City1-starten är fortfarande vald i spelkoden.

## Delsystem och närmaste bevis

| Delsystem | Vad finns | Vad måste visas härnäst |
|---|---|---|
| Resurser och motor | Gemensam C-kärna för CMP, SCN, 3DX, modeller, ljud och fasta simuleringstick. SDL/OpenGL på Linux och OpenOrbis/Vulkan med pad och ljud på PS4. | Aktivera nästa rum via originalets dörr, med rätt ingång, kropp, aktörer och ägarskap. Återvänd och kontrollera bestående tillstånd. |
| Skript, uppdrag och triggers | CMP-tolk, delade missionvariabler, aktörslokaler, triggergeometri, kamerascript och inlästa uppdragstexter. En del anrop och aktörstyper väntar på stöd. | Följ den första verkliga blockeringen i spelarens normala skriptväg. Registrera aktör, skript, position i CMP och operation. |
| Spelare, AI och strid | Besittning och återgång, vaktens gång/sprint och flera originalhopp, sikt- och målkontroller, partiellt stöd för attacker och skador. | Verifiera vaktens reaktion, död, återgång till Bob och en uppgift som kräver rätt kropp i samma körning. Jämför även andra kroppstyper. |
| Kollision och kamera | Scensvep, trappstöd, följkamera och delar av City1-introt. | Jämför position och kamerabild vid dörr, hiss, låg takhöjd och avbrutet kroppsskifte. |
| Bild | Originaltexturer, RGB-rutnät, poser och djup. Ljusets blandningsfaktor och den mjuka kontaktskuggan är approximationer. Materialstödet skiljer sig mellan renderarna. | Samma kamera och tid i originalet och porten. Kontrollera dynamiska ljus, avståndsdämpning, genomskinliga lager, dimma, färgrymd och ritordning var för sig. |
| Ljud och effekter | Bankinläsning, musik- och ljudanrop, delar av partikelkonstruktion och uppspelning. | Jämför ljudstart, position, klippens slut och synliga effekter under samma skripthändelse. Kontrollera frigöring vid rumsbyte. |
| Gränssnitt och film | Uppdragstext kan läsas in och introts kameraspår kan köras. Localiserade språkfiler och MVE-filmer finns. | Uppdragsknapp och originalets textlager, därefter meny, paus, undertexter och uppspelning av intro- och slutfilm med ljudsynk. |
| Sparning och kampanj | Scenregister och delar av tillståndet finns i motorn. En genomspelad kampanj och en återställd sparpunkt saknar verifiering. | Ladda om i annan process, kontrollera kropp, rum, uppdragsflaggor, AI, öppnade dörrar och fortsatt spelbar väg. |
| Stabilitet och leverans | CTest, sanitizerbygge, originaljämförelser och privata körningar med speldata. En Orbis-SELF är körbar i shadPS4. | Upprepade rumsbyten och långa pass med bildtider, minne och felräknare. Paketera och prova samma identifierade bygge på fysisk PS4. |

## Ordning för utvecklingen

1. **En sammanhängande spelväg i City1.** Starta normalt, besätt vakten, gå till trappan och korsa originalets engångstrigger HaloGo. Kontrollera uppmaningen, uppdragsknappen, CopMessageFromGod för vakten eller BobWorshipsGod för Bob, gult ljus och text vid GodTimer 120, kvittering och återställd styrning. Testa även att passera utanför triggern. Befintliga gång- och hopprov finns kvar för regression.
2. **Första bestående rumsbytet.** Följ ett nåbart dörrskript, dokumentera nästa SCN-post och jämför båda färdriktningarna med originalet. Prova laddningsfel utan att förlora det spelbara rummet. Använd samma mekanism för nästa dörr och hiss.
3. **En hel mission.** Spela från ny start till missionens verkliga slutvillkor. Lägg till fysik, AI, strid, ljud och presentation enligt den första händelse som blockerar förloppet. Verifiera omstart samt sparning och laddning mitt i missionen.
4. **Hela kampanjen.** För varje mission dokumenteras ingång, nödvändiga kroppar, uppdrag, filmsekvenser, sparpunkt och utgång till nästa mission. Kör sedan hela kedjan inklusive slutsekvensen.
5. **Konsolprov.** Jämför manuell kontroll, läsbarhet, ljud och bildtider på TV. Kontrollera kallstart, omstart, sparfil och längre spelpass på fysisk PS4.

## Arbetsloop och bevis

Utgå från första skillnaden mot en originalkörning. Spara startsituation, input och kameravinkel. Följ resursen eller skriptanropet, rätta den gemensamma mekanismen och prova både den förväntade händelsen och ett närliggande fall där den ska utebli. Bygg båda plattformarna när gemensam kod ändras. Ange byggidentitet, testläge, drivrutin och vad som observerats. Automatisk förflyttning, manuell styrning och konsolprov redovisas separat.

Tidigare City1-resultat finns i [gameplayplanen](GAMEPLAY-PLAN.md) och [utvecklingsloggen](../HANDOFF.md). Jump-fixturen jämför fyra hopp med PC-originalet. Trappkörningen klarade 1880 tick med en paus på 60 tick och noll tick utan markkontakt under sträckan. [Bild från shadPS4](../artifacts/city1-ljus-trappa-shadps4.png). Denna bild gäller RTX 4090. Lokal mjukvarurendering i shadPS4 gav urtvättade texturer även på det tidigare bygget.

## Verifierade utvecklingssteg den 19 november

- **Resurser.** Geometri- och materialgranskningen passerade 319 av 319 filer. Porten väljer nu startpost från SCN-fältet initial_spawn och kontrollerar den laddade geometrin mot registrets filnamn. Samtliga åtta register hade en sådan post. City1 gav post 55 (nollbaserat), S1R4. Avvisning av fel storlek eller ändrat innehåll provas även efter aktivering. [Inventering](../artifacts/roadmap-3dx.json) och [startposter](../artifacts/roadmap-scn-spawns.log).
- **AI.** I introt hade vakt 1464 kvar en kontakt med Bob efter att hans kropp hade tagits bort från aktörslistan vid besittning. Ett försök att välja den kontakten stoppade skriptet vid call 206, CMP-offset 4318769. Målvalet kontrollerar nu att kontakten fortfarande tillhör den aktiva listan. Samma 1000-tickssträcka passerade på Linux och shadPS4. [Linux](../artifacts/roadmap-ai-linux.log) och [shadPS4](../artifacts/roadmap-ai-final-guest.log).
- **Rendering.** Aktörsljuset samplas på interpolerade hudpunkter. Tidigare fick en hel materialdel färgen från första triangelns hörn. Materialgrupperna indexeras stabilt och AI:s kollisionssvep återanvänder den aktiva scenens arbetsminne. Slutbilderna från samma Linuxförlopp var byte-identiska före och efter de båda optimeringarna. Originalets exakta ljusstyrka återstår att mäta. [Spelbild](../artifacts/roadmap-ai-linux.png).
- **Mätning.** Vardera bakänden rapporterar FPS samt medel-, p95- och maximal bildtid över 300 faktiska bildintervall före simuleringens tidsbegränsning. Linux loggar även processens högsta RSS. Ett konstant toppvärde räcker inte som läcktest. shadPS4-loggen för 1000 tick gav p95 mellan 84,0 och 84,4 ms på testmaskinen. Detta inkluderar väntan på presentation.
- **Meddelanden.** Missionens befintliga objektivlista och språkavkodning används nu också av aktörsskriptens tjänster för MissionObjective och ClearDMessage. Originalets Panel1 är CMP-subrutin 2717. Ett separat test kör dess bytekod, ersätter City1:s fem rader och kontrollerar tolv rader med ursprungliga layout- och tidsparametrar. [Privat testkörning](../artifacts/roadmap-panel.log).

### Reproducerbara prov och första avvikelsen

Samma Orbis-binär (SHA-256 `069c3be44328edc70860063ed4c309816f5bf85d45affd577efa68a9d62c15fa`) klarade intro på 1000 tick, fyra hopp på 1380 tick och trappa på 1880 tick. Hopprovet slutade med fyra hopp och fem landningar inklusive första markkontakten. Trapprovet loggade 60 vilotick och noll lufttick på sista sträckan. Gästens slutmarkör och emulatorns rapport om gästexit 0 kom före tvångsstängning av emulatorprocessen. Repetera med `python3 tools/check_shad_gameplay.py /sökväg/till/shadps4 jumps --config build/gpu-ps4/emulator-run/user/config.json` från projektroten; använd även fallen `intro` och `stairs`. Varje försök får egen gästlogg, emulatorlogg och result.json under build/shad-checks. Ett negativt körprov utan gästslutmarkör underkändes. Rörelsekontrollen underkände även inspelade loggar med ändrat hoppantal eller extra lufttick.

Originalets trigger HALOGO är en sfär i S1R4 med radie cirka 300,51. Trapprovet med den besatta vaktens kollisionskropp passerar sfärens gräns en gång in och en gång ut i vardera riktningen, även under sanitizers. [Testlogg](../artifacts/roadmap-trigger-asan.log). I scene2.hxx aktiveras grenen när Help17 är satt och spelaren träffar triggern. Den sätter Incoming, Godtimer, BobMessage och ScriptMark, anropar Panel1 och förbrukar Help17. play_model_resident_tick hoppar i dag över körning av den besatta kroppens skript. Detta är en konkret skillnad att undersöka före finjustering av triggerns radie eller animationens tid.

Den första blinkande textraden använder CMP-operation 49 vid offset 6331966 med språkindex 151, höjd 80 och livslängd 2. Originalprogrammets dialogfunktion vid 0x43e830 anropar 0x43e7b0 som söker bland 64 poster och väljer den första med samma höjd eller ledig tid. De två ursprungliga operationerna kör nu genom tolken mot missionens språkbank. Regressionen provar båda textraderna, återanvändning, förfall efter två bildpass och rensning. Originalets x86-rutin kördes separat med samma typer av skrivningar och bekräftade radval, tidsfilter och rensning. Värdet 850 består vid nedräkning i originalets presentationskod. Bokstavsritning och avsändaretikett saknas ännu. [Portens prov](../artifacts/ringing-test.log) och [x86-prov](../artifacts/ringing-original.log). Panel1-provet ovan verifierar uppdragstexterna separat.

Linuxkörningen på 3600 tick i samma rum slutade med markkontakt, noll återställningar och noll registrerade aktörs- eller effektskriptstopp. I sista mätfönstret var bildtiden p95 61,17 ms och processens högsta RSS 257164 KiB. Förloppet inkluderade uppvärmning men inget rumsbyte. [Körlogg](../artifacts/roadmap-3600-linux.log).

### När arbetet återupptas

Ett isolerat anrop av den besatta aktörens riktiga skript direkt efter manuellt kroppsskifte till 1464 stannar vid call 212, CMP-offset 4293319, före första färdiga operationen. Originalet kallar den AIcheckforonpath. Funktionen 0x4bc740 använder en aktörstimer per anropsplats, uppdaterar den med intervall och slump, söker i scenens navigationsnoder med klassmask vid 0x4cfde0 och sätter eller rensar AI-bit 0x20000 beroende på sökresultatet. Reproducera med play_model_run_resident_script på residentindex 2 direkt efter det första lyckade kroppsskiftet i check_city1_possession i tests/test_play_world.c. Implementera och jämför sökningen inklusive gränsfall innan hela spelarens skript körs i ordinarie uppdatering. [Isolerad körning](../artifacts/controlled-script-probe.log).

Första öppna gameplaykedjan är spelarkroppens körning av scenens HaloGo-gren i scene2.hxx. Följ samma input från före och efter tröskeln i originalet och porten. Registrera val av trigger, Incoming, BobMessage, Dazed, GodTimer och aktuell action. Börja vid första avvikelsen. Kontrollera både Bob och besatt vakt samt återgång till normal styrning. Godkänt kräver att prompt, knapp, kamera, animation, ljus och text uppträder i rätt ordning i vanlig spelkörning. Kontrollera därefter dörrens verkliga destination i SCN-registret.

I längre prov följs sessionslängd, scenbyten, antal levande aktörer och resurser, aktuell minnesanvändning samt enskilda långsamma bildrutor. Jämför lika långa varv efter uppvärmning. GPU-tider, gästminne och en fysisk PS4-mätning är fortfarande öppna. Den lokala WaylandForge-värden har WFEX för externa kärnor; Messiah har i nuläget SDL/OpenGL och inbyggd Orbis/Vulkan som spelbara ingångar.
