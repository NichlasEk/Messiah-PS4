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

## Fortsättningspunkt

Förläng rutten från ingången till S1R11 till den ursprungliga triggern RADMSG vid (-5167, 94, 2370), radie 387,8. Kontrollera att Bob faktiskt når triggern, att skriptet väljer ljud 560 när Help14 är satt och att flaggan sedan rensas. Upprepa inträdet och kontrollera att händelsen bara spelas en gång. [Rumsskriptet](../media/extracted/app/MessiahScripts/Stages/scene2.hxx).

En manuell genomspelning, hela uppdragskedjan, filmsekvenser, sparning och laddning samt körning på fysisk PS4 återstår att verifiera. De inspelade rutterna täcker en del av City1. [Utvecklingsplan](ROADMAP.md).
