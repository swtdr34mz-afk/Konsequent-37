# KONSEQUENT 73 (formerly KONSEQUENT 37) – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.0
- Fix: closing the window while the save dialog is open no longer crashes the DAW <!-- no-announce -->

## 1.9
- Fix: when a DAW resets all controllers (CC 121) the sustain pedal is up again, no note stays held. <!-- no-announce -->

## 1.8
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 1.7
- The panel is kept as one picture and the display is only drawn when what it says changes: far less CPU with the window open. <!-- no-announce -->
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.6
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 1.5
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.4
- The OSC WAVE knobs show the wave by name (TRI, SAW, SQUARE, PULSE, and the mix in between, e.g. SAW > SQUARE 40%) instead of a percentage.
- A synced MOD LFO shows its note value (1/4, 1/8, 1/8T ...) instead of Hz; with HI RANGE on, the Hz shown are the real ones.

## 1.3
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.2
- New: the preset menu opens your preset folder (Explorer, Finder or file manager) and imports presets: .k37 files or a .zip of them. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.14
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.13.0
- Headroom like the hardware: the output now sits about 9 dB lower at the default VOLUME, so MultiDrive can push up to +13 dB like a Sub 37 instead of hitting a ceiling. Turn VOLUME up if you want it louder; your existing projects keep their loudness
- No more hidden squashing: the mixer and VCA stay clean at playing levels, peaks and punch come through (matched to a Sub 37 recorded side by side, thanks Da Bug); a hearing guard at -3 dBFS only catches runaway patches
- MultiDrive's level curve and the oscillators' edges matched to the same recording: low notes have the hardware's shape, the top end is a touch smoother

## 0.12.7
- Smoother knobs: cutoff, resonance and MultiDrive glide over 2 x 25 ms (no more stepping with the resonance up while you turn the cutoff); every other knob glides over 15 ms, switches still jump at once
- Knobs follow the mouse finer on high-resolution screens

## 0.12.6
- Fix: the panel picture for the website and P0RT4L no longer shows the welcome card <!-- no-announce -->

## 0.12.5
- Filter retuned against a full DEEP SCAN of a Sub 37 (thanks Da Bug): resonance now stays alive with MultiDrive cranked, as on the hardware
- Resonance: it now takes level away as it rises (as the hardware does), whistles in the mids from about 3/4 and sings less at the very top; self-oscillation is quieter
- MultiDrive: its level curve matches the hardware; the cutoff's last quarter tops out near 13.5 kHz like the Sub

## 0.12.4
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.12.3
- MPC: the pages now use the panel's Moog knobs, as on the VST3.

## 0.12.2
- The "?" and the Ko-fi cup sit on the PHONE button's line, evenly spaced, clear of the groove above
- Far less dust on the panel
- Three new SIGNATURE sounds: SUB MASS (bass), LIQUID LEAD and SLOW TIDE (a sound that moves by itself). The old ones stay in the Legacy folder.

## 0.12.1
- New knobs: the classic glossy fluted cap with a bright, shimmering spun aluminium top and a white marker
- New front: finely ground dark metal lit by one lamp, softer reflections in both displays, no more smudges
- Buttons and LEDs: each lit a little differently, a soft round glow from the lamp behind the cap, lens not always dead centre, caps and knobs a hair off true
- Labels around the PATTERN and MOD SOURCE switches no longer run into the knob names
- Every section's controls now sit in the middle of their plate
- The "?" (manual, tooltips) and the Ko-fi cup now sit in the bottom strip to the right of PHONE

## 0.12.0
- Tuned against a real Subsequent 37 (423 measurements from the community, thanks Da Bug):
- Resonance: stronger from the middle on, the filter now starts to sing at about two thirds, as on the hardware
- MultiDrive: closer to the hardware's character, keeps more even harmonics and gets less harsh at the top
- Mixer: a full oscillator level now stays a clean, full saw as on the hardware (it was squashing it)
- MOD PITCH AMT: the hardware's depth law (up to +-4 octaves, fine near the middle); your saved patches and projects keep their depth
- Envelopes: decay a little longer, the longest attack and release a little shorter, and the amp release never shorter than the hardware's (no click on note off)

## 0.11.7
- Mac: the download is back (the previous version was released without it). <!-- no-announce -->

## 0.11.6
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 0.11.5
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.11.4
- Sound: more analogue - the oscillators drift slower and smoother like real VCOs (a gentle wander instead of a wobble). <!-- no-announce -->

## 0.11.3
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.11.2
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.11.1
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.11.0
- Filter rebuilt: a zero-delay ladder - cutoff and resonance now sweep smoothly with no stepping (also from DAW automation and MIDI CC), the resonance sits exactly on the cutoff's pitch and self-oscillates in tune at the top
- MULTIDRIVE now really drives: it pushes the ladder itself (the filter growls and squashes like the hardware) and then the OTA/FET stage, getting louder evenly instead of flattening out
- Far less aliasing on high notes: MULTIDRIVE uses antiderivative anti-aliasing and the VCA's soft ceiling now runs oversampled (full drive at ULTRA 4X went from about -27 to -49 dB of alias noise); QUALITY starts at ULTRA 4X on a new instance (a mono synth: little CPU)

## 0.10.5
- MOD 1 now runs right away on a new patch: its MOD WHEEL knob (EDIT band, MOD 1 CONTROL) starts at 0 instead of 100%, so LFO 1 and MOD 1 AMT no longer stay silent without the mod wheel. Turn it up to put MOD 1 on the wheel. Saved presets keep their setting

- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.10.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 0.10.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.10.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.10.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 0.10.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - SLOW BLOOM (pad), GLASS DUO (poly) and FOUNDATION (bass). KONSEQUENT 73 is an instrument to learn, not a preset dispenser
- Already had KONSEQUENT 73? Your own presets stay right where they are, and the old factory presets are kept for you in Presets/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 0.9.0
- HW LINK: KONSEQUENT 73's knobs turn a real Moog Subsequent 37 (or Sub 37) live over MIDI. Program menu (click the display) → HW LINK: pick the MIDI output and channel, CONNECT, then FOLLOW (every knob you turn) or SEND ALL (the whole sound). Oscillators, mixer, filter, both EGs, both mod sections, glide, arp on/latch, bend ranges.

## 0.8.0
- The front is back to the look of the first versions (before 0.7), now with cyan LEDs and lit keys. Everything added since stays: the new name, the saved window size, PHONE, tooltips, user patches remembered by name, typing a value.
- The ? now sits right beside PHONE, and Section zoom can be switched on or off there (off by default).

## 0.7.11
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.7.10
- Fix: no more click when the WAVE knob jumps (a fast turn or automation): it glides over 20 ms now.
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.7.9
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 0.7.8
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.7.7
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 0.7.6
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 0.7.5
- Fix: your own patches stay selected. After WRITE (or loading one of yours) the panel no longer jumps back to the last factory patch, and a project or DAW preset now remembers which patch was open, yours included (Cubase). (Thanks for the reports on Discord!)

## 0.7.4
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.7.3
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.7.2
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.7.1
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.7.0
- New name: KONSEQUENT 73 (formerly KONSEQUENT 37). Your projects and your saved sounds carry over; delete the old KONSEQUENT 37 plugin files after installing.
- New look: a graphite brushed-metal panel between teak cheeks, photorealistic knobs with coloured caps (each section its own colour), ice blue backlit buttons and displays.
- The sections now follow the signal: oscillators, mixer, filter, envelopes, then modulation, glide and arpeggiator.
- Dust and smudges now lie on the panel only, never over the knobs. The MPC version has the new look too.

## 0.6.4
<!-- no-announce -->
- A preset has a new name (same sound): FETTES BRETT.

## 0.6.3
- Fix: no more click at the start of legato notes (with the sustain pedal or overlapping keys) when their velocities differ - the new velocity now glides in over a few milliseconds.
- New: click the display to open the preset list - the factory sounds by category, your own under USER.

## 0.6.2
- Larger print on the panel: the knob and button legends, the values under the buttons and the switches' positions are easier to read, also on a 1080p screen.

## 0.6.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.6.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.5.0
New: PHONE REMOTE. Click PHONE in the bottom strip, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, both envelopes, the mixer as faders, Arp / Latch / Glide / Duo, reverb, PANIC and the presets - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.4.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.4.1
- Easier to read: the window opens as large as your screen comfortably allows (it was 70 % of the panel, so the print was tiny), and the knobs' and buttons' names are a little larger. A size you set yourself is kept as before.

## 0.4.0
- New: section zoom. Click a section's name (MOD 2 or OSCILLATORS; a small magnifier shows under the mouse) and that section fills the window, sharp and fully playable - handy on small screens and laptops. The X, ESC, a click beside it or on its name again brings back the whole panel. (The MPC version stays as it is.)

## 0.3.0
- The bass sound: cleaner gain staging (the filter and MULTIDRIVE no longer squash every sound into a square: low DRIVE warms, high DRIVE growls), the oscillators wander a little as analog ones do and their edges are softer, the saw has an analog ramp's slight curve, the mixer has more headroom and a warm, slightly asymmetric saturation past unity, the ladder keeps more of its low end at high resonance, the filter's key tracking follows the glide, and the VCA rounds the peaks.
- All bass sounds revoiced: the note sounds where it is played (the sub oscillator under it, no longer over it), brighter, with soft note ends instead of clicks. 7 new ones: MOOG FAT, SUB PRESSURE, PUNCH FUNK, DIRTY GROWL, DEEP HOUSE, ROOT 12, DUB BASS.
- New: a lush REVERB where the scope was: two spaces (PLATE and CATHEDRAL), DECAY up to an endless HOLD, MODULATE, TONE, MIX. 4 sounds with it: SPACE LEAD, SHIMMER, PLATE KEYS, FROZEN.
- The panel looks like an instrument that gets played: dust, grease smudges and fingerprints, fine scratches, every knob a little different (its cap, its wear), rubber caps worn differently.
- The window keeps its size: with the project, and a new instance opens at the size last used.
- MPC: a REVERB page (F6 pressed again, after SCREEN), the same worn look on every page.

## 0.2.0
- KONSEQUENT 37 on the MPC (MPC XL, Live III and the 32-bit MPCs): the same engine as the VST3, six touch pages with large knobs (OSC, FILTER, AMP, MOD, ARP, SCREEN), the Q-Links on the page's knobs row by row, a SCREEN page with eight menu pages for the hidden parameters, the sequencer's 64 steps lit as they play.
- 12 new factory sounds (42 in all): DEEP PULSE, DUO BASS, RUBBER, DRIVEN LEAD, PORTAMENTO, VOWEL, GLASS DUO, TREMOLO KEYS, SEQ RUN, GATED PAD, ZAP, NOISE HAT.

## 0.1.0
- First version: two oscillators with a continuous wave (triangle – saw – square – narrow pulse), a sub oscillator, pink noise, mixer feedback, a ladder filter with 6/12/18/24 dB slopes and MULTIDRIVE, two looping DAHDSR envelopes, two mod busses, DUO mode, glide, an arpeggiator and a 64-step sequencer.
- VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
- 30 factory sounds.
