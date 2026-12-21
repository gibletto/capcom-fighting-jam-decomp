# MiSTer wrapper

This folder is a derived work, under the GNU Affero General Public License 3.0
(LICENSE), kept apart from the rest of the port.

- `wrapper/` builds MiSTer_CFJ from MiSTer-devel/Main_MiSTer (GPL 3) at
  3380931329b8acb442bd3d35a24d89f88641b7cf. `main-mister.patch` carries changes to fpga_io, input, menu and
  user_io (the game's process ended on a core load, the pads exported, the OSD's lines of the program's own, the
  OSD's way out on a core without an Exit) and drops the OSD's core browser. `main-spd-quirk.patch` is Main's own
  `spd_quirk` option (upstream a33df4c9, without its block write, which upstream reverted in 342568f).
  `main-vrr.patch` is upstream's guard from 32958d2 in `video_set_mode`: without it `vrr_mode=3` in MiSTer.ini
  (or `vrr_mode=1` on a TV with HDMI VRR and no FreeSync) hangs the wrapper at the core load: the PLL search for a
  pixel clock of 0 never ends.
- `cfj_wrapper.cpp` and `cfj_joy_shm.h` come from another port's MiSTer wrapper (port/COMMON.tsv and
  port/NOTICE.md say whose), cut down to this game's needs.
