# Sound

On the PS2 and the arcade board the game's sound runs on the IOP. The EE side of Capcom's sound engine (CSE)
queues commands for the IOP's driver, `CSELIB00.IRX`. The driver plays the sound effects and voices on the SPU2's
48 voices, from wave data the game sends into the SPU's 2 MB of RAM. CRI's ADX library streams the music from the
disc's `AFS00.AFS`. The decomp compiles CSE's EE side and the game's calls as they are; the port replaces what was
on the IOP.

## How it's made

- **The link** (`port/game/cse_host.c`): CSE's RPC queue. The game's commands wait in it until the engine's server
  (`cseExecServer`, once a frame) sends them. Then they go to the host's driver in order, and wave data
  (`cseSendBd2SpuWithId`) is copied into the SPU's RAM. Transfers finish at once, so `cseCheckVTransStatus` is
  always idle. The copy starts at the quadword holding the EE address, as the SIF's DMA does (it drops the low 4
  bits). The game sends the fighters' banks from 4 bytes past a quadword (`pw->ram_adrs` is their pack's file 1,
  0x24 in), so a byte-exact copy misaligns every ADPCM block by 4 bytes: noise with random loop flags, which
  holds a high tone through the fight. The PS2 and the arcade number two commands differently (mono, bank volume); the link knows both.
- **The driver** (`port/snd/cse_drv.c`): each start takes a free voice. When its kind is at its limit, the lowest
  priority's voice is dropped (or the request, if every match outranks it). Stops, key-offs and LFOs find their
  voices by the request's flags: global or not, bank, note, ids, guid. Its tick, 250 times a second, moves the
  LFOs, keys voices off at their time, and sets each voice's volume (bank × program × request), pan and pitch
  (libsd's note-to-pitch table). The volumes, pans and pitches are the two IRXs' own `UpdateVolPanPitch` and
  `SeKeyOn`, read from their code (both keep their symbols; the arcade's also has its DWARF):
  - the arcade's pans linearly, `vol × (127 - pan) / 127` and `vol × pan / 127`, so the middle gives each side half;
  - the PS2's pans by a quarter sine wave (256 steps of `trunc(32767 sin)`), so the middle gives each side 0.707,
    3 dB louder than the arcade's. Hard left reads the cosine one past the table's end, the message bytes after it,
    28245;
  - mono sets both sides to the average of the two;
  - the PS2's driver turns the left side's phase over for a request with attribute bit 0x80, and bends the pitch
    at the start by the request's bend over the sample's bend range;
  - each voice goes on an SPU2 core, 24 voices each, by the request's attribute bit 0: core 0 if set, else core 1.
    For attribute 3, the one both routes use, the PS2's driver takes the core with fewer voices playing; the
    arcade's takes core 0, so the arcade has 24 voices, not 48. With none free on its core, the request is dropped.

  Voice stealing and request matching follow another port of the same engine, which worked them out from that
  game's `CSELIB00.IRX` (`NOTICE.md`).
- **The SPU** (`port/snd/spu.c`): 48 voices. Each decodes PS ADPCM with its loop flags, steps through the samples
  at its pitch with the SPU2's 4-point interpolation, runs its ADSR envelope, and has a left and a right volume.
- **The music** (`port/snd/adx_play.c`, behind `cri_host.c`'s ADXT): the AFS file's ADX, read a few hundred
  blocks at a time and decoded as it plays. It loops at the file's loop points, or ends (`ADXT_STAT_PLAYEND`).
  The decode is CRI's own, from the decomp (`lib/ADX_DecodeMono4.c`): 4.12 coefficients from single floats, the
  scale plus one, each sample clipped before it becomes history. So is mono, 0.7 of the two channels' sum.
  The volume, in tenths of a decibel as the game sets it, goes through PS2RNA's table (256ths,
  `trunc(256 × 10^(vol / 200))`). All 50 music files on the US disc are 48 kHz stereo, version 3, with a 500 Hz
  filter; 43 of them loop.
- **The frame** (`port/snd/snd.c`): at each vertical blank, host_main.c has the blank's samples made on the game's
  thread: 800.8 at 48 kHz (59.94 Hz), so four blanks of 801 and one of 800. The driver ticks every 192 samples.
  The mix is the SPU2's: core 0's voices and its PCM input (the streams, which CRI's IRX plays on core 0, clipped
  to 16 bits as the IOP mixes them) through core 0's master volume, clipped; that, as core 1's external input,
  with core 1's voices through core 1's master volume, clipped. The volumes are the ones both drivers set at
  their start (`SpuCoreInit`: master 0x3FFF, external input 0x7FFF, effects off). The game never sends a command
  that changes them. The result goes through a one-pole high-pass at 37.5 Hz, as PCSX2's output does (a
  console's output is AC-coupled), and is clipped again.
- **Out** (`port/pc/pc_audio.c`): the PC queues each frame to SDL's default output, about three frames ahead. It
  plays up to 0.5% faster or slower to hold that level against the drift between the game's timer and the
  output's clock. If the queue runs dry, silence fills it and the next frame fades in.

`CFJ_SND_PARTS=PREFIX` also writes the voices' and the music's sound apart, as raw 16-bit stereo at 48 kHz
(`PREFIX_spu.raw`, `PREFIX_adx.raw`), to tell which one a fault is in.

`--wav FILE` (any program) writes the sound as made, the same in a headless run as when played. `--no-sound`,
`CFJ_SOUND=0` or `cfj.cfg`'s `sound = off` makes it silent. The sound is still made, because the game sees the
music's streams end.

The movie's sound (an ADX file inside the SFD) plays on a third stream, `ADX_PLAY_MOVIE`, read through
`sfd_dec.c` as it takes the movie apart; it doesn't loop, and the player times the movie's end by its length, not by
the stream.

## Determinism

The game reads two things back:

- `ADXT_GetStat`, whose `PLAYING` gates the music's fades;
- `cseCheckVTransStatus`.

Both come from the frames, not from the host. A stream's position counts samples made a blank at a time, and
transfers always report idle. The state checksums (`--check 300`, US route to vsync 3000) are the same with and
without `--no-sound`, and two runs' WAVs are the same byte for byte. The driver's, the SPU's and the streams' state
are saved and loaded with the game's, for rollback.

## Not made yet

- **Noise and pitch modulation.**
- **The rest of the IRXs' drivers.** Voice stealing (`DoSeDrop`, `GetLowestPrioWk`), the request flags' matching
  and the LFO shapes still follow the other port's. The two IRXs differ from it and from each other in places:
  - command 3, which the game calls "stop bank", is the IRX's `SeChange`: it changes the matching voices
    (`ChangeVWork`), but the port stops them;
  - the PS2's command 8, `SysSetMMIX` (a core's mix switches), and the effect commands aren't made; the game
    never sends them.

  Translating the two drivers' `mlSndDrv.c` to C (about 5 KB of IOP code each, with the arcade's DWARF for the
  names and types) would settle them.
- **ADXT's start-up.** A stream plays from the blank it's started in; on the PS2 it spends a few frames reading
  ahead (`ADXT_STAT_PREP`), during which a fade doesn't move.
- **The IOP's side of the music.** After CRI's decode and volume, the port's music is within 0.03 dB of PCSX2's but
  differs from it by -43.7 dB (below). The rest is in the IOP's PCM path (`CRI_ADXI.IRX`), which the port
  doesn't have.

## The arcade's mono

The arcade program plays in mono with its factory settings, and the board did too. Its test menu's "stereo"
(`sound_type` 0, the default) reaches `CS_SoundDefault` and then `sdSoundModeSetN(0)`. That asks ADXT and the
driver for mono, and "monaural" asks for stereo. The arcade DVD's `CSELIB00.IRX` numbers its commands from
`SeKeyOn` (0) to `SysInitSnddrv` (12). Command 7 there is `SysSetMono`, which keeps bit 0 of its byte. While that is
set, `UpdateVolPanPitch` gives both sides the average. So the menu's two words are the wrong way round, and the
port does what the game asks. `cfj.cfg`'s `stereo = on` (headless `--stereo`) ignores the request, for both
programs. The PS2 discs' IRX numbers the same commands from 0 to 13, with `SysSetMMIX` at 8, mono at 9 and the
bank volume at 10. The US program is stereo by default.

## Against PCSX2

PCSX2 2.8.2 ran the US disc with a separate settings folder, with audio-only capture to WAV. Both it and the port
run the attract mode from the no-card question. They play the same tune (track 14), which gives a direct
comparison. PCSX2's demo fight picked other fighters, so the fight's effects can't be lined up. The port's WAV
was lined up to the sample and given the best gain:

| | gain against PCSX2 | difference (below the signal) |
|---|---|---|
| CAPCOM logo's effect, before | -3.03 dB, PCSX2's left = right | 18 dB |
| the effect, with the PS2's sine pan and the high-pass | +0.00 dB | 53.2 dB |
| title tune, before | -0.16 dB | 6.1 dB |
| the tune, with the high-pass | -0.12 dB | 34.6 dB |
| the tune, with CRI's decode and volume table too | +0.03 dB | 43.7 dB |

Before the high-pass, the difference was all below 1 kHz. Its phase and level fitted a one-pole high-pass, best at
37.5 Hz.

The tones: with 8922f4c's bank alignment, no peak above 3 kHz holds for 4 seconds or more anywhere in the US
route (an FFT of each second of the WAV). The arcade route's 10195 Hz line, steady from 37 to 47 s, is in its stage tune,
`AFS00.AFS` file 3, the same on the arcade DVD and the US disc. Two decoders of the file give it at -39 dB, so it
is the recording, not the port.

## Levels and clipping

Both drivers start with the effects off (`DoInitSndDrv` sets each core's effect to none, with no depth) and the
cores' volumes at full, and the game changes only the bank volumes (command 9 or 10) and mono. So the loudest
moments clip, on the PS2 as in the port. In a fight PCSX2's output clips in 0.27% of its samples (100 s, 64
seconds with a clip), the port's in 0.19% (84 s, 48 seconds). The fights had different opponents. Since the
per-core mix, the effect and the tune above are as close to PCSX2's as before (53.25 dB and 43.66 dB).

## Cost

Measured on a Ryzen 9 9950X3D2, headless, on the US route to vsync 3000: 10.14 s with the sound made and 10.03 s
with it skipped. That is about 0.04 ms a frame, including the 48 voices, the driver and the music. The PC
programs' fights take 2.4 to 2.7 ms a frame on the GPU renderer, sound included. In four windowed runs, one
dropped 4 frames and ran dry once while starting; the other three did neither.
The 3DS will play the SPU's voices on its DSP (NDSP) and the PSP on its Media Engine, as the platform phases say.
