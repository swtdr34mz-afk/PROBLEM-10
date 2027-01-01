# PROBLEM 10 - changes

The newest first. Pull requests put their notes under the Unreleased heading, each point on one line, and leave VERSION alone.

## Unreleased

[minor]
- Measured on a real Prophet-10: the engine now follows the recordings instead of the Prophet-6's numbers
- Pulse width as on the Prophet: the knob is the pulse's share of the cycle, a square in the middle; the pulse adds to the saw
- Cutoff and resonance on the measured curves: the resonance rises fast to the middle and levels off, the bass thins as it rises
- Envelopes measured: decay and release fall on nearly straight and end, much longer at the top (release up to some 20 s)
- LFO from 0.06 to 27.5 Hz; vibrato and Poly-Mod amounts as measured; keyboard tracking counted from the bottom C
- Older programs and projects are carried over, so they keep their pulse width, cutoff, resonance and envelope times
- A five-note chord stays under the output limiter (a little less level per voice)

## 1.5
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.4
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.3
- LAYER and SPLIT are saved with the program, with the split point and the B program inside it: a single program switches the layer off, a layered one switches it on

## 1.2
- Display: with UNISON on it shows how many voices stack on a note (UNISON 3 OF 10) instead of only the polyphony

## 1.1
