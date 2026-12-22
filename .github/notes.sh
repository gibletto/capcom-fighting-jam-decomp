#!/bin/sh
# usage: .github/notes.sh release|nightly VERSION [TAG]   (from the tree's root)
# A release's notes on stdout: for a release, what's new from TAG's message (an annotated tag's, else its commit's);
# for a nightly, the commit it was built from and a link to the latest release (GH_REPO: owner/name). Then the install
# steps, each package named with VERSION. The versions named are those whose LCF the tree has (CMakeLists.txt builds
# those), and with ASSETS (the folder of the packages) only the packages in it.
kind=${1:?usage: notes.sh release|nightly VERSION [TAG]} version=${2:?usage: notes.sh release|nightly VERSION [TAG]}
q='`'

# the versions built, and the packages made
arcade=0 ps2=0 us=0
[ ! -f fjmload.lcf ] || arcade=1
[ ! -f slus_209.50.lcf ] || us=1
if [ -f slus_209.50.lcf ] || [ -f slpm_657.94.lcf ] || [ -f sles_528.54.lcf ]; then
    ps2=1
fi
has() {  # PACKAGE: in ASSETS (any, without ASSETS)
    [ -z "${ASSETS:-}" ] || [ -f "$ASSETS/$1" ]
}
win=0 lin=0 mis=0 ctr=0 psp=0
! has "cfj-windows-$version.zip" || win=1
! has "cfj-linux-$version.tar.gz" || lin=1
! has "cfj-mister-$version.tar.gz" || mis=1
! has "cfj-3ds-$version.zip" || ctr=1
! has "cfj-psp-$version.zip" || psp=1
# "A", "A and B", "A, B and C"
list() {
    awk 'NF { a[n++] = $0 } END { for (i = 0; i < n; i++) printf "%s%s", a[i], (i < n - 2 ? ", " : i == n - 2 ? " and " : "") }'
}
platforms=$( { [ $win = 0 ] || echo Windows; [ $lin = 0 ] || echo Linux; [ $mis = 0 ] || echo "the MiSTer"; [ $ctr = 0 ] || echo "the 3DS"; [ $psp = 0 ] || echo "the PSP"; } | list)

if [ "$kind" = nightly ]; then
    cat <<EOF
**Nightly build: untested, for trying what's new.** Built from ${q}main${q} at $(git rev-parse --short=7 HEAD) on $(date -u +%F). It can have
bugs the releases don't; for playing, take the [latest release](https://github.com/${GH_REPO:?set GH_REPO}/releases/latest).
EOF
else
    cat <<EOF
**Capcom Fighting Jam $version for $platforms**, built from the decompiled source.

New in $version:

EOF
    git tag -l --format='%(contents)' "${3:-$version}" | sed '/^-----BEGIN PGP SIGNATURE-----$/,$d' \
        | sed '/^-----BEGIN SSH SIGNATURE-----$/,$d'
fi

data=$( { [ $arcade = 0 ] || echo "for the arcade version, put MAME's ${q}jam1-dvd0.chd${q} (or an ISO extracted from it) and ${q}fghtjam.zip${q} beside it"
    [ $ps2 = 0 ] || echo "for a PS2 version, your disc as an image (ISO, BIN or CHD) or its files"; } | paste -s -d ';' - | sed 's/;/; /; s/^f/F/')
saves=$( { [ $ps2 = 0 ] || echo "${q}cfj_memcard1.ps2${q}"; [ $arcade = 0 ] || echo "${q}cfj_backup.bin${q}"; } | list)
printf '\n## Install\n\n'
[ $win = 0 ] || cat <<EOF
- **Windows:** unzip ${q}cfj-windows-$version.zip${q} anywhere and run ${q}cfj.exe${q}. $data. The first start asks for anything it doesn't find. ${q}PLAYING.md${q} has the keys and settings, ${q}NETPLAY.md${q} how to play over a network. Upgrading: from 0.3.0 on the game installs newer releases itself (UPDATE NOW); from an older one, copy ${q}cfj.cfg${q} and the saves ($saves) into the new folder.
EOF
[ $lin = 0 ] || cat <<EOF
- **Linux** (32-bit x86, for a Steam Machine or Steam Deck, or any x86-64 system with Steam's 32-bit libraries): unpack ${q}cfj-linux-$version.tar.gz${q} in your home folder and run ${q}CFJ-i686.AppImage${q}. The data goes beside it, and upgrading is as on Windows. On a Steam Machine, do this in Desktop Mode, then in Steam choose "Add a Non-Steam Game", Browse, and pick the ${q}.AppImage${q} to play it in Game Mode.
EOF
if [ $mis = 1 ]; then
    where=$( { [ $arcade = 0 ] || echo "MAME's ${q}jam1-dvd0.chd${q} (or an ISO of it) and ${q}fghtjam.zip${q} in ${q}games/cfj/arcade/${q}"
        [ $ps2 = 0 ] || echo "a PS2 disc's image or files in ${q}games/cfj/us/${q}, ${q}jp/${q} or ${q}eu/${q}"; } | list)
    cat <<EOF
- **MiSTer** (with [Pinedra GPU](https://www.patreon.com/pinedragpu) 20261207 or later installed first): copy ${q}cfj-mister-$version.tar.gz${q} and ${q}cfj_setup.sh${q} into ${q}/media/fat/Scripts${q} and run ${q}cfj_setup${q} from the Scripts menu; once it's installed, ${q}cfj_update${q} there installs newer releases. Put $where on the SD card. The installed ${q}games/cfj/README.md${q} has the rest.
EOF
fi
if [ $ctr = 1 ]; then
    which=$( { [ $arcade = 0 ] || echo arcade; [ $us = 0 ] || echo US; } | list)
    cias=$( { [ $arcade = 0 ] || echo "${q}cfj_arcade.cia${q}"; [ $us = 0 ] || echo "${q}cfj_us.cia${q}"; } | list)
    where=$( { [ $arcade = 0 ] || echo "an ISO of the arcade DVD and ${q}fghtjam.zip${q} in ${q}sdmc:/3ds/cfj/arcade/${q}"
        [ $us = 0 ] || echo "the US disc's image in ${q}sdmc:/3ds/cfj/us/${q}"; } | list)
    s=; [ $arcade = 0 ] || [ $us = 0 ] || s=s
    cat <<EOF
- **3DS** (the $which version$s): copy the zip's ${q}sd${q} folder to the root of the SD card and install $cias with FBI (or start the ${q}.3dsx${q} from the Homebrew Launcher). Put $where. Sound needs ${q}sdmc:/3ds/dspfirm.cdc${q} (dump it with DSP1).
EOF
fi
if [ $psp = 1 ]; then
    where=$( { [ $arcade = 0 ] || echo "an ISO of the arcade DVD as ${q}jam1-dvd0.iso${q} and ${q}fghtjam.zip${q} in ${q}cfj_arcade${q}"
        [ $ps2 = 0 ] || echo "a PS2 disc's ISO as ${q}cfe_us.iso${q}, ${q}cfj_jp.iso${q} or ${q}cfj_eu.iso${q} in ${q}cfj_us${q}, ${q}cfj_jp${q} or ${q}cfj_eu${q}"; } | list)
    cat <<EOF
- **PSP** (a PSP-2000, 3000 or Go that runs homebrew, or PPSSPP; well below full speed for now): copy the zip's ${q}PSP${q} folder to the root of the Memory Stick and start the version from Game > Memory Stick. Put $where, under ${q}PSP/GAME${q}. The PSP reads no CHDs: make the arcade's ISO with ${q}chdman extractdvd${q}. The zip's ${q}README.md${q} has the rest.
EOF
fi
cat <<EOF

Each package has a ${q}.sha256${q} beside it.

**No game data included.**
EOF
