# Mateo Tape Pro

Dwukanałowa wtyczka efektowa (VST3, Windows 64-bit) emulująca profesjonalny studyjny
magnetofon szpulowy. Startuje od czystego, fabrycznie skalibrowanego toru taśmy, a Ty decydujesz,
jak mocno go nasycić lub zdegradować.

Czerwony pokład, drewniana skrzynia, żółte mierniki VU, pokrętła i przyciski 3D, logo M,
6 rodzajów taśm Mateo z własnymi szpulami oraz **AI TAPE ASSIST**.

![Mateo Tape Pro](docs/screenshot.png)

![Taśmy Mateo](docs/tapes.png)

## Budowanie przez GitHub

1. Utwórz nowe repozytorium (np. `MateoTapePro`).
2. Wgraj **całą zawartość** folderu, razem z ukrytym folderem `.github`.
3. Zakładka **Actions**: kompilacja startuje sama (ok. 10–15 min).
4. Pobierz artefakt **Mateo-Tape-Pro-Windows-VST3**:
   - `Mateo Tape Pro.vst3` – wtyczka,
   - `Mateo Tape Pro.exe` – wersja samodzielna,
   - `Mateo-Tape-Pro-Setup.exe` – instalator (jeśli Inno Setup był dostępny).
5. Uruchom instalator albo skopiuj `Mateo Tape Pro.vst3` do `C:\Program Files\Common Files\VST3`.

## Ścieżka sygnału i tryby odsłuchu (osobno dla L i R)

| MONITOR | Działanie |
|---|---|
| INPUT | czysty sygnał wejściowy, przed stopniami taśmy |
| SYNC | odsłuch z głowicy zapisującej: węższe pasmo, mniej dołu, więcej ziarna i przesłuchu |
| REPRO | pełny tor taśmy: pełne pasmo, head bump, pełny charakter analogowy |

Wszystkie tryby mają to samo opóźnienie, więc przełączanie nie przesuwa ścieżki w czasie.

## Kontrola i kalibracja

- **UNCAL** (osobno L/R) – RECORD, REPRODUCE i BIAS są zablokowane na kalibracji fabrycznej
  (czerwone znaczniki, napis CAL). Włączenie UNCAL odblokowuje:
  - **RECORD** – wysterowanie taśmy (−18 … +12 dB),
  - **REPRODUCE** – poziom odczytu (−24 … +6 dB),
  - **BIAS** – w lewo jaśniej i więcej zniekształceń, w prawo ciemniej i czyściej.
- **15 / 30 IPS** (globalnie) – 15: więcej ciepła, head bump ok. 50 Hz, łagodniejsza góra;
  30: większa precyzja, bump ok. 100 Hz, otwarta góra.
- **AUTO-LEVEL** – utrzymuje stałą głośność wyjściową nawet przy mocnym wysterowaniu.
- **LINK / UNLINK** – identyczne kanały albo różne tekstury L i R.
- **EMPHASIS EQ: NAB / CCIR** – charakterystyka emfazy (zmienia sposób nasycania się góry i dołu).
- **TAPE / CAL / HEAD** (żółty wyświetlacz) – rodzaj taśmy, poziom kalibracji +3/+6/+7.5/+9
  (wyżej = więcej nasycenia, mniej szumu), szerokość głowicy 1/4" / 1/2" / 1" (szersza = mniej szumu, pełniejszy dół).
- **NOISE** – szum taśmy (zależny od taśmy, prędkości, głowicy, kalibracji i zużycia).
- **WEAR** – zużycie taśmy: wow & flutter, utrata góry, szum, zaniki. 0 = nowa taśma.
- **METER IN/OUT** – miernik VU pokazuje wejście albo wyjście; czerwona dioda = szczyt powyżej −1 dBFS.
- **POWER** – bypass.

## Taśmy Mateo

| Taśma | Charakter |
|---|---|
| M-1 VINTAGE | ciepła, miękka, wcześnie się nasyca, więcej szumu |
| M-2 STUDIO | klasyczna taśma studyjna, mocny środek i uderzenie |
| M-3 HOT | wysoki poziom wyjściowy, czysta i otwarta |
| M-4 MASTER | największy zapas, najczystsza, do masteringu |
| M-5 RED | agresywna, ziarnista, szybko się przesterowuje |
| M-6 NOIR | ciemna, gładka, gęsty dół, zaokrąglona góra |

Przy zmianie taśmy zmieniają się szpule (kolor, nazwa), a na pokładzie pojawia się nazwa i opis taśmy.

## AI TAPE ASSIST

1. Wybierz **TARGET** (Lead Vocal, Backing Vocals, Vocal Bus, Drums, Bass, Guitars/Keys, Mix Bus, Mastering)
   i **CHARACTER** (Clean / Warm / Saturated / Lo-Fi).
2. Odtwórz utwór i kliknij **AI LISTEN** – AI nagrywa 6 s sygnału (cisza jest pomijana).
3. AI porównuje barwę materiału (dół, środek, góra, powietrze) z profilem celu i dopasowuje brzmienie:
   taśmę, prędkość, emfazę, szerokość głowicy, kalibrację i bias. Następnie **symuluje magnetofon na nagranym
   fragmencie** i dobiera RECORD tak, żeby uzyskać docelowe nasycenie (Clean ≈ 0,4 dB, Warm ≈ 1,2 dB,
   Saturated ≈ 2,8 dB, Lo-Fi ≈ 4,5 dB). Auto-Level wyrównuje głośność.
4. Wynik pojawia się jako preset „AI · …” z opisem decyzji. **UNDO** cofa zmiany.

AI działa lokalnie, bez internetu – to algorytm analizy i symulacji, nie model w chmurze.

## Presety

20 presetów fabrycznych: od czystych (Factory Calibrated, Mastering Silk) po mocne zniszczenie
(Worn Tape Vibes, Total Tape Meltdown), w tym Split Texture z różnymi trybami L/R.
**SAVE/LOAD** – presety użytkownika (`.mtppreset`) w `Dokumenty\Mateo\Mateo Tape Pro\Presets`, **A/B** – porównanie.

## Technicznie

- JUCE 8.0.9, C++17, CMake, statyczny runtime MSVC.
- Przetwarzanie z nadpróbkowaniem 4x; opóźnienie ok. 3 ms (zgłaszane do DAW, kompensowane automatycznie).
- Okno skalowalne (prawy dolny róg), rozmiar zapamiętywany.
