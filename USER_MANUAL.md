# mellodron user manual

*A tape-inspired ambient instrument for the M-VAVE FM-1*

Version 1.0.1. Download the installable firmware from the [GitHub v1.0.1 release](https://github.com/eduskii/mellodron/releases/tag/v1.0.1). For hardware and package compatibility, see [Installation](INSTALLATION.md). To build from source, see [BUILDING.md](BUILDING.md).

## Getting started

Press HOME to open PLAY. Press HOME again to cycle FLUTE → STRINGS → CHOIR. The PRESETS encoder also selects the primary instrument outside the preset manager, stopping at the ends. MASTER controls both analog and USB recording level. SELECT temporarily pushes or pulls the tape speed, returning toward normal when you let it rest. ALGORITHM sets the internal tempo, 40–240 BPM.

The signal flows from one or two sample banks through the tape and LO-FI stages, delay, reverb and MASTER to analog and stereo USB output. The tape sets are MkII Flute, MkII Violins and 8 Choir. One bank supports up to eight notes. Layer supports up to four notes with two sample heads per note. LENGTH determines whether a held note can loop indefinitely or is subject to the nominal eight-second tape limit.

![HOME in MODEL D](screenshots/model-d-home.png)

![HOME in M400 IVORY](screenshots/ivory-home.png)

## Buttons, encoders and timing

| Button | Normal action | Hold or contextual action |
| --- | --- | --- |
| HOME | Opens PLAY, or advances the primary instrument if already there | In SAVE, loads the highlighted preset |
| SEL | Opens LAYER, or cycles the secondary bank there | In stopped SEQ step recording, inserts a rest and advances. In SAVE, two presses confirm INIT |
| ENV | On release, toggles note HOLD | More than 600 ms held toggles FULL/HALF SPEED, without toggling HOLD |
| LFO | On release, opens or advances TAPE/WEAR | More than 600 ms toggles LO-FI bypass |
| FX | On release, opens or advances the five delay pages | More than 600 ms toggles delay bypass |
| EDIT | On release, opens or advances the three reverb pages | More than 600 ms toggles reverb bypass |
| GLO | Advances SETUP → SOUNDS → MOTOR | |
| ARP | Opens ARP and starts it if off. On its page, toggles it. If already on elsewhere, opens the page with ARP still on | |
| SEQ | Opens the sequencer page | |
| PLAY | Starts or stops the sequencer. Starting begins at step 1 | In SAVE, hold with EDIT for at least 600 ms for PANIC |
| REC | On release, toggles recording and opens SEQ | More than 1,000 ms clears the pattern. A second hold that completes within the five-second undo window restores it. In SAVE, REC instead saves or confirms overwrite |
| SAVE | Opens or closes the preset manager | |
| OCT− | On release, lowers the local keyboard an octave | At 600 ms or more, starts Tape Stop. Release to restart the tape |
| OCT+ | Raises the local keyboard an octave on press | Hold both octave buttons for at least 5 s to enter USB rescue |

The octave range is −2 to +2. ENV's attack and release are on HOME, K3 and K4. HOLD latches notes already down when enabled. On the local keyboard, the first key of a new chord replaces the previous latched chord when the previous keys have been released. Switch HOLD off to release the latch. In SAVE, SELECT browses Factory 01–16 and User 01–16. Elsewhere it is tape motion. The PRESETS encoder does not browse saved slots on the FM-1.

## PLAY, Layer, LO-FI and global parameters

Each row lists K1–K4 in order. Unless a unit is shown, numeric controls are positions on a 0–100 scale rather than calibrated times or physical units. A dash indicates an unused control.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME / PLAY | TONE 0–100 | PITCH −12 to +12 semitones | ATTACK 0–100 | RELEASE 0–100 |
| SEL / LAYER | SOUND OFF, FLUTE, STRINGS, CHOIR | MIX 0–100%; 0 is primary, 100 is secondary, equal-power law | OCTAVE −1 to +1 octave | DETUNE 0–30 cents |
| LFO / TAPE | WOW 0–100 | FLUTTER 0–100 | DRIVE 0–100 | HISS 0–100 |
| LFO / WEAR | AGE 0–100 | DROPOUT 0–100 | DRIFT 0–100 | CRUSH 0–100 |
| GLO / SETUP | LENGTH HELD or 8 SEC | — | COLOUR MINT, BLUE, PURPLE, ORANGE, GREY, BLACK | — |
| GLO / SOUNDS | PLAY SHARED or OWN | — | — | — |
| GLO / MOTOR | THEME MODEL D or IVORY | ANIMATION OFF or ON | STOP 200–5,000 ms in 100 ms steps | START 200–5,000 ms in 100 ms steps |

OWN recalls separate Tone, Pitch, Attack and Release settings by primary bank. SHARED uses the current settings across banks. HOLD and half-speed are separate. Half-speed slows the tape to half its normal rate. Tape Stop and restart use the selected ramps and leave effects running. Animated reels in HOME, ARP and LFO follow the transport when enabled.

## Delay (FX)

Tap FX until the desired page is shown. K1 on DELAY selects OFF → TAPE → BBD → DIGITAL → GRAIN. TAPE is a tape echo, BBD a bucket-brigade-style delay, DIGITAL a filtered digital delay and GRAIN a four-grain delay. The graphic is static.

| Page / mode | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| DELAY 1/5 | MODE | TIME | FEEDBACK 0–100% | MIX 0–100% |
| GRAIN 2/5, standard layout | SIZE 20–500 ms, step 5 | DENSITY 2–40 grains/s | SPRAY 0–100% | PITCH ±24 semitones |
| SPACE 3/5, standard layout | REVERSE 0–100% probability | WIDTH 0–100% | FREEZE RUN / HOLD | MIX 0–100% |
| TAPE 4/5, standard layout | TONE 0–100 | WOW 0–100 | DRIVE 0–100 | MIX 0–100% |
| MOD / TONE 2/5, BBD | TONE 0–100 | MOD RATE 0–100% | DEPTH 0–100% | DRIVE 0–100% |
| MOD / TONE 2/5, DIGITAL | LOW CUT 0–100% | HIGH CUT 0–100% | MOD RATE 0–100% | DEPTH 0–100% |
| DRIVE / MIX 3/5 and 4/5, BBD and DIGITAL | DRIVE 0–100% | MIX 0–100% | — | — |
| PROFILE 5/5 | Turn to reset PEAK, MEAN and LATE | — | — | — |

TIME is 50–2,000 ms in 10 ms steps for TAPE/GRAIN, 20–600 ms in 5 ms steps for BBD and 20–2,900 ms in 10 ms steps for DIGITAL. The standard pages remain visible in modes where some controls are inactive. The grain and space controls act on GRAIN. The TAPE tone, wow and drive controls shape TAPE. Feedback is a control position with algorithm-specific internal limiting.

## Reverb (EDIT)

| Page / algorithm | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| REVERB 1/3 | MODE OFF, SPRING, PLATE, HALL, CLOUD | DECAY 0–100% | PRE 0–180 ms, step 2 | MIX 0–100% |
| COLOUR 2/3 | DAMP 0–100% | SIZE 0–100% | WIDTH 0–100% | MIX 0–100% |
| DETAIL 3/3, SPRING | TENSION 0–100% | RESO 0–100% | — | — |
| DETAIL 3/3, PLATE | DIFFUSE 0–100% | MOD 0–100% | — | — |
| DETAIL 3/3, HALL | DIFFUSE 0–100% | MOD DEPTH 0–100% | MOD RATE 0–100% | LOW CUT 0–100% |
| DETAIL 3/3, CLOUD | GRAIN 20–250 ms, step 5 | DENSITY 2–40 grains/s | PITCH ±24 semitones | FREEZE RUN / HOLD |

SPRING has a mechanical character. PLATE is dense and metallic. HALL suggests a large room. CLOUD is a diffuse, granular ambient reverb. COLOUR and DETAIL refer to the selected reverb, or the last reverb being edited when mode is OFF. DECAY is a control position.

## Freeze, bypass and tails

- **GRAIN Freeze.** Select GRAIN on FX page 1/5. Tap FX to reach SPACE 3/5. Set **K3 FREEZE** to HOLD to capture, and to RUN to release it.
- **CLOUD Freeze.** Select CLOUD on EDIT page 1/3. Tap EDIT to reach DETAIL 3/3. Set **K4 FREEZE** to HOLD to capture, and to RUN to release it.
- Both can run together. Capture requires recorded history and can take time to engage. HOLD on ENV is a note latch and works independently.
- A long FX or EDIT press bypasses the respective processing stage while retaining settings. Ordinary tails can spill over. A frozen effect fades when bypassed and its captured material can return when enabled. To discard it, select OFF or use PANIC.
- Status labels mean ON (enabled), OFF (algorithm off), BYP (bypassed), TAIL (bypassed with an audible tail) and FRZ (frozen). Preset loads clear HOLD and both Freeze states.

## Arpeggiator

Press ARP and play or hold a chord locally or over MIDI. K1 MODE is UP, DOWN, UP+DN (end notes once), RANDOM or PLAYED (input order). K2 RATE is quarter, eighth, eighth-triplet, sixteenth, sixteenth-triplet or thirty-second. K3 OCTAVES is 1–3. K4 GATE is 10–100% in 5-point increments. The first note plays when a chord arrives. Release the chord to stop the arpeggio, or use ENV HOLD for sustained playing. Press ARP again on its page to switch it off. ALGORITHM sets tempo.

## Sequencer

Press SEQ. K1 LENGTH is 1–16 steps, K2 GATE 10–100% in 5-point increments, K3 STEP 1 through the current LENGTH and K4 SWING 0–100% in 5-point increments. Each step is nominally a sixteenth note. Up to four notes can occupy a step.

1. With playback stopped, tap REC to enter STEP REC. Use K3 to choose a step. Play a note or chord. The first note replaces the old contents, and releasing all notes advances the cursor. In STEP REC on the SEQ page, SEL clears the current step and advances as a rest.
2. Tap REC to leave record mode. Press PLAY to start from step 1. Press PLAY again to stop.
3. For live overdub, play the pattern and tap REC. Notes add to the current step in its first half or to the next step in its second half. Tap REC again to exit recording.
4. Hold REC for more than one second to clear the pattern. Hold it again promptly to restore a non-empty pattern within the five-second undo window. Presets can store the pattern.

## Presets

Press SAVE. Scroll with SELECT through 16 FACTORY and 16 USER slots. Press HOME to load the highlighted slot, then SAVE to leave. To save, select a USER slot and press REC. With an occupied slot, press REC again when prompted. The firmware captures the sound and writes it when audio and the effects are quiet. Release notes and HOLD, turn Freeze off and let tails decay. Wait for PRESET SAVED before powering down. FACTORY slots are read-only from the panel.

- **INIT:** In SAVE, press SEL twice. This restores a neutral sound, retaining the primary bank and sequence pattern. It does not overwrite a slot.
- **PANIC:** In SAVE, hold **PLAY + EDIT** together for at least 600 ms. Clears active notes, HOLD, pedal, Freeze and effects tails, and stops sequencer playback and recording. The pattern and stored presets are retained.

## MIDI, recording and PROFILE

USB MIDI and TRS MIDI IN receive notes on any channel. Note Off and Note On with zero velocity release notes. CC1 is accepted by the parser but has no audible mapping in this FM-1 build. CC64 controls sustain (64 and above means on), CC120 and CC123 clear MIDI, pedal and latched note sources. Pitch Bend is nominally ±2 semitones. The FM-1 sample engine does not map note velocity to amplitude. PITCH also transposes incoming notes. USB MIDI sends local-key Note On/Off on channel 1, with fixed Note On velocity 100. The arpeggiator and sequencer use an internal clock. A stored TUNE field is initialized to 0 in this build and has no panel control. No musical Program Change mapping, MIDI clock sync, or sequencer/ARP note transmission is provided.

Class-compliant USB Audio (UAC1) is **stereo 16-bit PCM at 44.1 or 48 kHz**, device-to-host, after the effects and MASTER. USB MIDI and audio can run together. The internal audio rate is 44.1 kHz, with conversion for 48 kHz USB streaming. Select the FM-1 device in your DAW and arm a stereo input track. There is no USB playback input to the synth engine.

In FX, go to PROFILE. PEAK is the highest processing time since reset, MEAN is an exponential block average, and LATE counts blocks that missed their deadline or whose DMA half changed before completion. T is the estimated block period, nominally about 5,805 µs for 256 frames. Percentages use T. K1 resets PEAK, MEAN and LATE. MAIN and IRQ are stack high-water marks since boot and reset on restart. Values are read separately for drawing, so a single transient PEAK/MEAN display can mix observations from adjacent updates. Check a repeated reading before drawing conclusions.

[Quick reference](QUICK_REFERENCE.md) · [Licenses and attribution](LICENSING.md)

## Source references for this edition

Button timing, input routing and panel ranges follow [mel.c](firmware/src/mel.c). Sequencing follows [mel_seq.c](firmware/src/mel_seq.c), preset behavior [mel_preset.c](firmware/src/mel_preset.c), effect status and PROFILE [mel_ui.c](firmware/src/mel_ui.c), and USB capabilities [usb.c](firmware/src/usb.c) and [platform.c](firmware/src/platform.c). The screenshots are simulator frames at the LCD's native 240 × 240 resolution.
