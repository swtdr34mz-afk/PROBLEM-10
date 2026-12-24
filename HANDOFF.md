# HANDOFF – PROBLEM 10

## Stand (18.12.2026, Branch `p10/first-version`, Draft-PR mit Label `hold`)
- Entscheidungen swtdr34mz: Look **nah am Original, Leuchtfarbe Bernstein** (schwarzer Pulverlack, dunkles Nussholz,
  Original-Anordnung des Prophet-10-Panels); Stimmen **5/10 + LAYER/SPLIT** (Split Standard C3).
- Fertig: Engine (`dsp/`), Parameter beider Parts + global, Processor (Programme, MIDI, MPE, MIDI Learn, State),
  Init + 3 SIGNATURE (Poly, Pad, Bass), CMake, Workflows (Tests ohne JUCE). Linux-Build lokal grün, Engine-Tests grün.
- **Panel steht** (18.12., Bild `docs/panel.png`): schwarzer Pulverlack, Nussholz rundum, Bernstein, Knöpfe **von REEVES**
  (swtdr34mz' Wunsch: `src/ui/Render.cpp` rvart::knobBody/knobPointer, Skala drawReevesScale; Körper im Hintergrundbild), Sticker „PROBLEM 10“ unten links, Tag unten
  rechts, ? + Ko-fi Mitte unten. Screenshot-Tool: `-DPROBLEM10_SNAPSHOT=ON`, `Problem10Shot out.png 1 [x y w h zoom.png]`.

## Kalibrierung (18.12.): vorerst PROBLEM 6 (gemessener Prophet-6)
- Hüllkurvenzeiten (envTab: ENV_ATT/DEC/REL), Filter-Decay/Release ×4.2 + 0.05 s, LFO-Rate (LFO_HZ), Cutoff 20 Hz–20 kHz,
  Env Amount bis 9 Oktaven (quadratisch), Resonanz a(0.6+0.4a) – singt ab ~118, Poly Mod wie P6 (FE→Freq A 3 Okt,
  Osc B→Freq A 2 Okt, Filter 7/5 Okt), PW 0 = Rechteck, Mixer linear, Noise quadratisch.
- Bassverlust bei Resonanz 108: REV 3 −3 dB (P6: 3–4 dB), REV 1/2 −1,8 dB (Messwerkzeug: tools/resmeas.cpp im Chat).
- Sobald Jonathans Prophet-10-Aufnahmen da sind: diese Tabellen durch eigene Messung ersetzen.

## Geprüft vor dem Release (18.12., Lehren aus PROBLEM 6)
- Knistern im LAYER-Beispiel: Ursache war der Ausgangs-Limiter, der bei zu heißem Pegel die Lautstärke ritt.
  Jetzt VOICE_GAIN 0.20, LAYER/SPLIT ×0.62 → 4-Ton-Akkord Poly+Pad bleibt unter dem Limiter (Test).
- Alle stufenlosen Regler werden geglättet (25 ms, Engine::ease): kein Zipper, keine Klicks bei Automation,
  großen Puffern oder Programmwechsel (Test: Cutoff-Sprung kommt als Gleiten an).
- Keine hängenden Noten bei gehaltenen Tasten + UNISON-Umschalten + Programmwechsel (Test).
- Nach 1 s Stille rechnet die Engine nichts mehr. L/R ausgeglichen (±0,1 dB).
- Display folgt MIDI-Learn/Automation (swtd::ParamWatch). Render-Threads werden sauber gejoint, Caches beim letzten
  Fenster freigegeben (FL-Studio-Hänger).

## Engine kurz
- Osc A: Saw/Pulse/PW/Sync (an B); Osc B: Saw/Tri/Pulse/PW/Fine/LO FREQ/KEYBD; Mixer A/B/Noise.
- Filter REV 1/2 (SSM: runder, mehr Bass, Hüllkurven 15 % schneller, geradere Attack) / REV 3 (Curtis: Bass dünnt mit
  Resonanz). Beide schwingen bei voller Resonanz selbst. KBD Off/Half/Full.
- POLY-MOD (Filt Env, Osc B → Freq A exp. FM, PW A, Filter), LFO (Saw/Tri/Sqr kombinierbar, 0.022–500 Hz, Init Amt),
  WHEEL-MOD (LFO↔Noise → Freq A/B, PW A/B, Filter), Glide, Unison (Stimmen, Detune 0–8, Key Priority, Chord Memory),
  VINTAGE 4.0–1.0, Vel/AT, Bend 1–12, Release-Schalter global, Voice Spread.
- Pools: 5 Stimmen = Part A 0–4; 10 SINGLE = 0–9; LAYER/SPLIT = A 0–4, B 5–9.
- Host-IDs: Part A = PARAMS-ids, Part B = "B_" + id, global = GLOBALS-ids. Nie mehr ändern nach Release.

## Offen vor dem ersten Release (PR #1 hat `hold`)
- swtdr34mz' Abnahme von Klang und Panel; danach `hold` weg, Label `mac`.
- Manual auf der Homepage (`tools/manuals/content.py`, dann `tips.py problem10 src/TipsText.h`; ManualText.h/TipsText.h
  sind bis dahin handgeschrieben), Homepage-Karte (Synths, „Polysynth in the spirit of the Sequential Prophet-5/-10: …“).
- Mac-App-Icon (eigene Farbe, Kurzname ohne Vokale, z. B. PRBLM 10) wie bei den anderen Plugins.
- pluginval/auval laufen nur in CI.

## Alte Planung des Panels (erledigt)
- Materialien aus FRANZBÄR `src/Art.cpp` + F1VE `src/ui/Look.cpp` (drawButton, Wear, Sheen, Oled) übernehmen.
- Anordnung wie Foto (musictech top-down): links POLY-MOD / LFO / WHEEL-MOD gestapelt; Mitte OSC A über OSC B,
  darunter GLIDE + UNISON, VINTAGE neben OSC B; MIXER oben; FILTER (REV-Taste, Cutoff, Reso, Env Amt, KBD) mit
  Filter-ADSR darunter; rechts MASTER TUNE / A-440 / VELOCITY / AFTERTOUCH, AMPLIFIER-ADSR; unten PROGRAMMER-Leiste
  (Preset, Record, Factory, Group, Bank, 3-stellige LED-Anzeige, 1–8, Globals) → bei uns: Programm-Dropdown/Vor/Zurück,
  WRITE, VOICES 5/10, MODE SINGLE/LAYER/SPLIT, EDIT A/B, SPLIT-Punkt; RELEASE, VOLUME. Nussholz-Seiten, kein Keyboard.
- Kleine schwarze Sequential-Tasten mit LED in der Taste (Bernstein), Pointer-Knöpfe mit Skala.
- ?-Knopf + Tooltips (SwtdHelp), Ko-fi-Knopf, Section Zoom, Fenstergröße, Rechtsklick-Host-Menü/MIDI Learn,
  Welcome-Card, Manual (Homepage `tools/manuals/content.py`), Homepage-Karte.
- Klangreferenz: Jonathan C nimmt seinen Prophet-10 mit C0PYC4T auf → Hüllkurven/Filter danach kalibrieren.
