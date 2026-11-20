# Messiah PS4 den 20 november 2026

## Vad går att spela?

I det automatiserade City1-provet tar Bob över Johnson vid tick 3099. Spelaren styr därefter Johnson genom S1R25 och S1R8. Bob lämnar kroppen, flyger genom S1R10, aktiverar brytaren som öppnar dörren i S1R10 och når S1R11 vid tick 5899. Vid tick 6639 har Bob markkontakt. Rutten hade noll återställningar och noll skriptstopp. [Linuxloggen](../artifacts/steam-exit-fade-linux.log).

När Bob går in i S1R11 tonas musiken ut över 60 tick enligt rumsskriptet. Körningarna gjordes med tyst ljudutmatning. Testet läser musikmotorns tillstånd. [Originalskript](../media/extracted/app/MessiahScripts/Stages/scene2.hxx), [logg](../artifacts/steam-feet-linux.log).

## Förändringar och belägg

- Spelmotorn skickar nu markkontakten från kollisionen vidare till skripten. I det stillastående startprovet minskade antalet animationsbyten från 812 till 4. [Startprovet](../artifacts/bob-ground-normal-linux.log).
- Kameraskakningens axlar och tidsförlopp samt ångans kollisionsradie och skada kontrollerades mot körning av originalets PC-rutiner. Regressionen för ångan kontrollerar bland annat att 35 hälsopoäng dras från rätt figur. [Ångprovet](../artifacts/steam-original.log).
- Linux och PS4 väljer nu statisk figurbelysning och dynamiska ljuskällor från rätt rum efter en övergång. Inspelad indata och slutposition är identiska i bildparet. Originalets exakta ljusfärg i samma kameravinkel återstår att jämföra. [Före](../artifacts/steam-exit-last.png), [efter](../artifacts/steam-room-light.png).
- För vakten 1470 i slutbilden mättes modellens lägsta punkt till Y 1199,94 och kollisionsgolvet till Y 1200. Mätningen gäller animation 694 i S1R11. [Fot- och golvmätning](../artifacts/steam-feet-linux.log).
- 16 av 16 automatiska CTest-prov gick igenom. Ett separat prov med extraherade spelresurser gick också igenom. [CTest](../build/steam-final-tests.log), [resursprov](../artifacts/steam-final-world.log).

## Senaste shadPS4-körningen

Bygget med rumsbunden belysning klarade samma 6639 tick med markkontakt vid slutet, noll återställningar, tom lista över skriptstopp och bekräftad gästkod 0. Medianen för mätfönster om 300 bildrutor var 9,89 bilder/s i denna tysta körning på utvecklingsdatorn. Emulatorprocessens slutstatus var −9 efter gästens avslut. Provet fick godkänt och överskred inte tidsgränsen. Den testade filens SHA-256 är `f7790194479b8530302d8e15d6175423b90d6e449959b42c90a19caa5853b302`. [Emulatorresultat](../build/shad-checks/cargo-steam-7kd0853p/result.json), [testad Orbis-fil](../build/actor-room-light-ps4/eboot.bin).

## Strålningsvarningen i S1R11

Den sammanhängande Linuxrutten börjar vid City1-starten. Efter besittningen av Johnson, lastområdet och kanalens brytare kommer fri Bob till S1R11. På den nedre kanten går han in i RADMSG vid tick 6357 och ut vid 6359. Vid tick 6757 går han in igen och vid 6775 går han ut. Vid varje inträde begär originalskriptet ljud 560 och mixern startar en röst. Vid varje utträde återställs Help14. Vid tick 7539 står Bob på marken, med noll återställningar och noll skriptstopp. [Linuxlogg](../artifacts/rad-reentry-linux.log), [slutbild](../artifacts/rad-reentry-linux.png).

Det kortare dykprovet passerar över räcket och når zonen uppifrån. I shadPS4 startar mixern varningen vid tick 6249. Provet slutar medan Bob fortfarande faller. Gästkoden var 0, med 6255 tick och noll skriptstopp. [Emulatorresultat](../build/shad-checks/cargo-radiation-entry-uomknkxr/result.json).

Samma inspelning av återbesöket gick igenom i shadPS4. Alla fyra flaggbyten och båda ljudstarterna skedde vid samma tick som på Linux. Gästkoden var 0 och Bob stod på fast mark vid tick 7539. [Emulatorresultat](../build/shad-checks/cargo-radiation-2em2609r/result.json), [shadPS4 efter andra utträdet](../artifacts/rad-return-full-shad.png).

## Strålskada i S1R13

S1R13 har en egen varning som styrs av RadAlert. När Bob går direkt från varningszonen till S1R13 kan skripten därför begära ljud 560 två gånger. Ljuddefinitionens spärr på 150 tick gör att bara den första begäran startar en röst på den här rutten. Scene2RadiationArea begär 15 hälsopoäng i skada per tick. I det nya spelets testade spelarläge räknar PC-rutinen med 75 procent och heltalsdivision, vilket ger 11. [Rumsskript](../media/extracted/app/MessiahScripts/Stages/scene2.hxx), [körning av PC-rutinen](../artifacts/rad-damage-original.log).

Ett separat resursprov körde den kompilerade originalsubrutinen på sex kombinationer av klass och rang. En strålningsarbetare (forskarklass, rang 1) och en droid undgår skada. En forskare med rang 2 tar skada. Figurerna i detta prov fick sina klass- och rangvärden direkt av testet. En spelad rutt med arbetaren genom anläggningen återstår. [Resursprov](../artifacts/rad-world.log).

I det fullrenderade Linuxprovet nådde fri Bob S1R13 vid tick 6378. Vid tick 6498 hade hans hälsa minskat från 5421 till 4101 under 120 på varandra följande tick. Provet avslutades vid tick 6509 på marken med noll återställningar och noll skriptstopp. [Körlogg](../artifacts/rad-exposure-linux.log), [slutbild i Linux](../artifacts/rad-exposure-linux.png).

shadPS4 följde samma hälsoändringar i S1R13 och avslutade vid tick 6509 med gästkod 0. Samtliga tre emulatorprov använde byte-identisk indata från motsvarande fullrenderade Linuxprov. Alla tre gav noll återställningar och noll skriptstopp. Efter gästens bekräftade avslut fick emulatorprocessen slutstatus −9 i de två S1R11-proven och −5 i S1R13-provet. [Emulatorresultat](../build/shad-checks/cargo-radiation-exposure-g2s9mhac/result.json), [bild från tick 6449–6450](../artifacts/rad-exposure-shad.png).

## Generella motorändringar

Skripten kan nu läsa figurens kollisionsradie, mäta avståndet till en träff i procent, testa en ytas lutning och subtrahera en skalär från en vektors X-, Y- eller Z-komponent. Partikeleffekter kan utgå från det objekt som den valda triggern är knuten till. Jämförelser mot originalets x86-kod omfattar 1 024 avståndsprov, 3 840 lutningsprov och 1 024 prov med partikelkällor knutna till triggerobjekt. [Avstånd och radie](../artifacts/rad-actor-oracle.json), [lutning](../artifacts/rad-slope-oracle.json), [vektorer](../artifacts/rad-vector-original.json), [partikelkälla](../artifacts/rad-emitter-oracle.json).

Det efterföljande bygget med skriptfråga 241 kompilerades för Linux och Orbis. De tre spelrutterna ovan avser de bevarade Orbis-filerna i respektive result.json. Senaste CTest-körningen godkände alla 16 prov. [Bygglogg](../artifacts/rad-final-orbis.log), [CTest](../artifacts/rad-tests.log).

## Reproducera rutterna

Linuxvisaren använder samma startfil och resurskatalog för alla tre prov. Antalet bildrutor inkluderar introt. Variabeln MESSIAH_RECORD_ROUTE skriver indata till en ny fil. shadPS4-provet tar samma fil med alternativet `--route-input`. Samtliga körningar här använde tyst ljudutmatning.

| Prov | Alternativ till Linuxvisaren | Bildrutor i Linux | Fall i check_shad_gameplay.py | Speltick |
| --- | --- | ---: | --- | ---: |
| Dyk till första varningen | `--radiation-entry-demo` | 6616 | `cargo-radiation-entry` | 6255 |
| Två besök vid kanten | `--radiation-demo` | 7900 | `cargo-radiation` | 7539 |
| Ned i strålningsområdet | `--radiation-exposure-demo` | 6870 | `cargo-radiation-exposure` | 6509 |

Exempel för återbesöket, från projektroten på utvecklingsdatorn.

```sh
SDL_AUDIODRIVER=dummy MESSIAH_RECORD_ROUTE=build/city1-rad-return-new.bin \
  build/scanner-release/messiah_viewer build/city1-sector-scientists/pc/3dxprj/S1R4.3dx \
  --play build/city1-sector-scientists 7900 build/city1-rad-return.ppm --radiation-demo
```

## Fortsättningspunkt

I ett separat Linuxprov med glesare rendering flög Bob genom den övre portalen till S1R19 vid Y 2506. Kollisionen bytte rum och motorn rapporterade 26 inlästa figurer totalt. Två skriptstopp återstår där. Bobs skript stannar vid WallBulb(1000) och figur 1444 stannar vid AIpickdest(20). Före rättningen av fråga 241 stannade figur 1444 tidigare när den frågade efter en vald aktör. [Körlogg](../artifacts/rad-s1r19-linux.log).

Det lokala undersökningsprovet för övre portalen kan byggas med `python3 build/rad-upper-flap-fast.py` och köras med `build/scanner-release/rad-fast`, samma startfil och resurskatalog som ovan, 6650 bildrutor, bildfil `-` och alternativet `--radiation-entry-demo`. Detta prov använder en separat testdrivrutin i build-katalogen.

PC-provet visar att WallBulb sparar figurens position och den första radien. Ett nytt anrop flyttar effekten och behåller den återstående radien. Renderuppdateringen drar av 15 och frigör effekten när radien når noll. Börja vid 0x483670 för att fastställa väggarnas bidrag till bilden, och verifiera sedan AIpickdest för figur 1444. [PC-prov](../artifacts/rad-wall-bulb-original.log).

Originalets startskript placerar två strålningsarbetare i S1R19. Den nedre förbindelsen från S1R13 mot S1R14 går via S1R23. Verifiera vilken väg som går att ta i spel och följ strålningsarbetaren genom anläggningen. S1R14 kontrollerar forskarklass och rang vid hissdörren. Jämför ett nekat försök av fri Bob med en behörig arbetares dörröppning och hissens ursprungliga nyckelbild i S1R16. Kontrollera även eventuella skriptstopp när de nya rummen aktiveras. [Rumsskript](../media/extracted/app/MessiahScripts/Stages/scene2.hxx).

En manuell genomspelning, hela uppdragskedjan, filmsekvenser, sparning och laddning samt körning på fysisk PS4 återstår att verifiera. De inspelade rutterna täcker en del av City1. [Utvecklingsplan](ROADMAP.md).
