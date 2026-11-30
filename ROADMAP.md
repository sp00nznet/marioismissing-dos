# Roadmap

## Next
- Play a city: the map, the phone, the computer, a landmark, a question.
- Music: answer MIDPAK's INT 66h (register XMIDI, play, segue, stop,
  status, volume) and play the XMIDI on the OPL2 with `MIDPAK.AD`'s timbres.
  pcrecomp's Miles sequencer (`runtime/dos32/mss_xmidi.c`) does the same job
  for dos32; moved out of dos32 it would serve both. Then unhide
  `MIDPAK.COM`.
- The videos in `VIDEO/` (cut-scenes) and saving and loading.
- A conformance harness (REPO_RULES section 9): scripted headless runs with
  a pass/fail count against fixed milestones (castle, door, city, a
  landmark), SKIP without game data, wired as the netlab QA beside the
  self-test, and its figure in the README.
- The self-test prints a pass count rather than only "all passed".

## Then
- Build and publish the recomp-launcher installer (the workflow is manual
  while the repo is private).
- Check `--headless --record out.mp4` end to end on a test VM.
- Linux and macOS: the SDL2 host still has the relative mouse; then a real
  `setup.sh` (today it says there is none and exits).
- Window: aspect is the game's 320x240 at 4:3; check the pointer mapping in
  the pixel and CRT display modes.

## Toolkit (pcrecomp)
- The 8087-emulator override table (`decode16._EMU87_SEG`): 3 is ES.
- VROOMM overlays (`place_overlays`), and the walk past DGROUP and through
  `jmp far`.
- From Corridor 7 too: EMS, MSCDEX, DOS allocation strategies, `int86()` and
  `intr()` stubs, the absolute mouse.

## Nintendo 3DS
- A good fit: 16-bit code, 320x240 (the top screen's height exactly; the
  touch screen is the mouse), voices as plain 8-bit PCM. The catch is
  size: about 465 MB with the voices and videos, which streams from the SD
  card. Not started.

## Leftovers from the fork
- `src/hires.c` and the lifter's renderer hooks are Blake Stone's; they find
  nothing here and are off. `run_generated()` is Corridor 7's scaler
  interpreter; nothing here reaches it.
