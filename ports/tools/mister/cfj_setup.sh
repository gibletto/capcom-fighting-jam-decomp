#!/bin/bash
# cfj_setup.sh - Capcom Fighting Jam on the Pinedra GPU, from MiSTer's Scripts menu (MISTER.md).
#
#     cfj_setup.sh [PACKAGE]      install or update from PACKAGE, else the newest cfj-mister-*.tar.gz beside this
#                                 script, in /media/fat or on a USB drive
#     cfj_setup.sh --update [--force]   the newest release's package fetched from GitHub and installed, when it's
#                                 newer than the one installed (--force: the same or an older one too); cfj_update.sh
#                                 runs this
#     cfj_setup.sh --uninstall    our files removed; the game's data, saves and settings in games/cfj stay
#
# The package holds files below /media/fat, games/cfj/MANIFEST (each one's SHA-256 and path) among them. Only those
# files are written, and only the files a version before listed are removed. MiSTer.ini gets a [CFJ Pinedra] section
# (main=MiSTer_CFJ) when it has none, which --uninstall takes out again, each time after a dated copy of it beside it.
# The game running is ended first by loading MiSTer's menu. The discs, the arcade's data, cfj.cfg, env.txt and the
# saves are never touched. Log: games/cfj/logs/install.log.
#
# Safety: a package is checked whole before anything is written. It may hold only plain files and folders, under
# names of ASCII letters, digits, spaces and ". _ - + ( )", none climbing out; MANIFEST may list only files below
# games/cfj (never the player's: cfj.cfg, env.txt, saves, logs, the data's folders), MiSTer_CFJ, Scripts/cfj_*.sh and
# _Other/CFJ *.mgl. Any other name refuses the whole package. --update fetches over HTTPS only (redirects too) and
# installs a download only when games/cfj/bin/cfj_verify finds it signed by the release key built into it; without a
# key it only points at the releases page.
#
# For tests: CFJ_FAT=DIR installs into DIR instead of /media/fat; CFJ_LATEST=URL (HTTPS) is asked for the newest
# release instead of GitHub, in GitHub's form.
FAT=${CFJ_FAT:-/media/fat}
GAME=$FAT/games/cfj
INI=$FAT/MiSTer.ini
SECTION='CFJ Pinedra'
STAGE=$FAT/.cfj_stage
UNPACK=$STAGE/p
VERIFY=$GAME/bin/cfj_verify
RELEASES=https://github.com/gibletto/capcom-fighting-jam-decomp/releases
LATEST=${CFJ_LATEST:-https://api.github.com/repos/gibletto/capcom-fighting-jam-decomp/releases/latest}
FETCHED=$GAME/.update
LOG=$GAME/logs/install.log
TESTED=20261207

say() {
	echo "$*"
	[ -d "$GAME/logs" ] && echo "$(date '+%F %T') $*" >> "$LOG"
}
refuse() {
	say "$*"
	say "Nothing was changed."
	rm -rf "$STAGE" "$FETCHED"
	exit 1
}
fail() {
	say "ERROR: $*"
	say "The installation did not finish. Run it again; the log is $LOG."
	rm -rf "$STAGE" "$FETCHED"
	exit 1
}

# 0 when the folder has a name matching the pattern
lists() {
	timeout 10 ls "$1" 2> /dev/null | grep -iqE "$2"
}
has_section() { grep -q "^\[$SECTION\][[:space:]]*$" "$INI" 2> /dev/null; }

# the paths in the file $1 that a package may not write (none: nothing printed). Exact case for the allowed places,
# any case for the player's own names (FAT and exFAT ignore case)
bad_paths() {
	LC_ALL=C grep -vE '^(MiSTer_CFJ|Scripts/cfj_[a-z_]+\.sh|_Other/CFJ [A-Za-z0-9 ()]+\.mgl|games/cfj/[-A-Za-z0-9._+ ()/]+)$' "$1"
	# a part starting or ending with a dot or a space ("..", hidden names; FAT drops a name's last dots and spaces)
	LC_ALL=C grep -E '(^|/)[. ]|[. ](/|$)|//' "$1"
	LC_ALL=C grep -iE '^games/cfj/(cfj\.cfg|env\.txt|manifest|cfj_memcard[^/]*|cfj_backup[^/]*|(logs|arcade|us|jp|eu|pgo)(/.*)?)$' "$1"
}

# a manifest's paths into the file $2: 0 when every line is a SHA-256, two spaces and a path a package may write
paths() {
	: > "$2" || return 1
	LC_ALL=C grep -qvE '^[0-9a-f]{64}  .' "$1" && return 1
	cut -c67- "$1" > "$2" && [ -z "$(bad_paths "$2" | head -n 1)" ]
}

# the package $1 listed before it's unpacked: only plain files and folders, at most 4000 of them, under names that
# stay inside the folder it's unpacked in; its size unpacked (KB) into $size
check_package() {
	tar -tvzf "$1" > "$STAGE/list-v.txt" 2> /dev/null && tar -tzf "$1" > "$STAGE/list.txt" 2> /dev/null ||
		refuse "The package could not be read: download it again."
	[ "$(wc -l < "$STAGE/list.txt")" -le 4000 ] || refuse "The package has too many files: it isn't this game's."
	# (BusyBox's tar lists a hard link as a file, with " -> " and its target after the name)
	[ -z "$(cut -c1 "$STAGE/list-v.txt" | grep -v '^[-d]$' | head -n 1)" ] && ! grep -qE ' -> | link to ' "$STAGE/list-v.txt" ||
		refuse "The package holds a link or a special file: it isn't this game's."
	# the names as tar wrote them (./games/cfj/...), a folder's with a / after it
	sed -e 's|^\./||' -e 's|/$||' "$STAGE/list.txt" | grep -v '^$' > "$STAGE/names.txt"
	if LC_ALL=C grep -qvE '^[-A-Za-z0-9._+ ()/]+$' "$STAGE/names.txt" ||
		LC_ALL=C grep -qE '(^|/)[. ]|[. ](/|$)|//' "$STAGE/names.txt"; then
		refuse "The package has a file name that isn't allowed: it isn't this game's."
	fi
	size=$(awk '{ s += $3 } END { printf "%d\n", s / 1024 + 1 }' "$STAGE/list-v.txt")
}

pinedra() {
	# its core: config/Pinedra Collection.rbf, before release 20261122 config/Pinedra Config.rbf
	[ -f "$FAT/pinedra/lib/libGL.so.1" ] &&
		{ [ -f "$FAT/pinedra/config/Pinedra Collection.rbf" ] || [ -f "$FAT/pinedra/config/Pinedra Config.rbf" ]; } ||
		refuse "Pinedra GPU is not installed (no $FAT/pinedra/lib/libGL.so.1). Install it first, then run this again."
	# VERSIONS: "release 20261115", "core 0.12.0", "driver 0.4.1" and the rest, a line each; VERSION: the release
	release=$(sed -n 's/^release //p' "$FAT/pinedra/VERSIONS" 2> /dev/null)
	[ -n "$release" ] || release=$(head -n 1 "$FAT/pinedra/VERSION" 2> /dev/null)
	core=$(sed -n 's/^core //p' "$FAT/pinedra/VERSIONS" 2> /dev/null)
	driver=$(sed -n 's/^driver //p' "$FAT/pinedra/VERSIONS" 2> /dev/null)
	say "Pinedra GPU ${release:-of an unknown release} (core ${core:-?}, driver ${driver:-?})."
	# (a release's date, a letter after it for a second one that day: 20261207d)
	if [ -z "$release" ] || [ "${release%%[!0-9]*}" -lt "$TESTED" ] 2> /dev/null; then
		say "This version was tested with Pinedra GPU $TESTED; update Pinedra if the game does not start."
	fi
}

find_package() {
	# shellcheck disable=SC2012
	ls -t "$(dirname "$0")"/cfj-mister-*.tar.gz "$FAT"/cfj-mister-*.tar.gz /media/usb*/cfj-mister-*.tar.gz \
		2> /dev/null | head -n 1
}

# MiSTer.ini kept as it was before a change, beside it under a name MiSTer doesn't offer as another ini
ini_keep() {
	[ -f "$INI" ] || return 0
	b=$INI.cfj-$(date +%Y%m%d-%H%M%S)
	cp -p "$INI" "$b" || fail "MiSTer.ini could not be copied"
	say "MiSTer.ini kept as $(basename "$b")."
}

# MiSTer.ini's section: added at its end when it isn't there, in the file's own line ends
ini_add() {
	if has_section; then
		say "MiSTer.ini has [$SECTION]."
		return
	fi
	ini_keep
	nl='\n'
	grep -q $'\r' "$INI" 2> /dev/null && nl='\r\n'
	# a last line without its line end finished first
	[ -s "$INI" ] && [ -n "$(tail -c 1 "$INI")" ] && printf "$nl" >> "$INI"
	[ -s "$INI" ] && printf "$nl" >> "$INI"
	printf "[%s]${nl}main=MiSTer_CFJ${nl}" "$SECTION" >> "$INI" || fail "MiSTer.ini could not be written"
	sync
	say "[$SECTION] added to MiSTer.ini: the menu entries start the game with MiSTer_CFJ."
}

# the section taken out, with what's under it up to the next section
ini_remove() {
	has_section || return 0
	ini_keep
	awk -v s="[$SECTION]" '{ t = $0; sub(/[ \t\r]+$/, "", t) } t ~ /^\[/ { skip = (t == s) } !skip' "$INI" > "$INI.cfj-new" &&
		cat "$INI.cfj-new" > "$INI" && rm -f "$INI.cfj-new" || fail "MiSTer.ini could not be written"
	sync
	say "[$SECTION] is out of MiSTer.ini."
}

# the game ended if it's running (an update over the network, or from SSH): MiSTer's menu loaded, then both programs
# waited for. A write to MiSTer's command pipe waits while no main has it open, as when one is restarting
stop_game() {
	running || return 0
	say "The game is running: loading MiSTer's menu to end it."
	for i in 1 2 3; do
		timeout 5 sh -c 'echo "load_core /media/fat/menu.rbf" > /dev/MiSTer_cmd' 2> /dev/null && break
	done
	for i in $(seq 20); do
		sleep 1
		running || return 0
	done
	refuse "The game is still running: quit it, then run this again."
}
running() { pidof cfj_mister_arcade cfj_mister_us cfj_mister_jp cfj_mister_eu MiSTer_CFJ > /dev/null; }

uninstall() {
	[ -f "$GAME/MANIFEST" ] || refuse "Capcom Fighting Jam is not installed here."
	rm -rf "$STAGE"
	mkdir -p "$STAGE" || refuse "$STAGE could not be made."
	paths "$GAME/MANIFEST" "$STAGE/old.txt" ||
		refuse "games/cfj/MANIFEST lists a file that isn't the game's: remove the game's files by hand."
	stop_game
	while IFS= read -r p; do rm -f "$FAT/$p"; done < "$STAGE/old.txt"
	rm -rf "$STAGE"
	rm -f "$GAME/MANIFEST" "$FAT/config/$SECTION".*
	rmdir "$GAME/bin" "$GAME/licenses/MiSTer_CFJ/source" "$GAME/licenses/MiSTer_CFJ" "$GAME/licenses" 2> /dev/null
	sync
	ini_remove
	say "Removed. The game's data, saves and settings are still in $GAME: delete that folder to remove them too."
}

install() {
	pkg=$1
	[ -z "$pkg" ] || [ -f "$pkg" ] || refuse "No package $pkg."
	[ -n "$pkg" ] || pkg=$(find_package)
	[ -n "$pkg" ] || refuse "No cfj-mister-*.tar.gz found: put it beside this script (in Scripts) and run this again."
	say "Package: $pkg"
	pinedra

	rm -rf "$STAGE"
	mkdir -p "$UNPACK" || refuse "$STAGE could not be made."
	check_package "$pkg"
	need=$((size + 1024))
	free=$(df -k "$FAT" | awk 'NR == 2 { print $4 }')
	[ "${free:-0}" -gt "$need" ] || refuse "The card needs $need KB free, and has ${free:-?}."

	tar -xzf "$pkg" -C "$UNPACK" || refuse "The package could not be unpacked."
	[ -z "$(find "$UNPACK" ! -type f ! -type d | head -n 1)" ] ||
		refuse "The package holds a link or a special file: it isn't this game's."
	[ -f "$UNPACK/games/cfj/MANIFEST" ] || refuse "The package has no games/cfj/MANIFEST."
	paths "$UNPACK/games/cfj/MANIFEST" "$STAGE/new.txt" ||
		refuse "The package's MANIFEST lists a file it may not write: it isn't this game's."
	# (and nothing else in it: a tar that took a name apart, as tars drop a leading / or ../, put it somewhere else)
	(cd "$UNPACK" && find . -type f ! -path ./games/cfj/MANIFEST) | sed 's|^\./||' | LC_ALL=C sort > "$STAGE/found.txt"
	LC_ALL=C sort -u "$STAGE/new.txt" | cmp -s - "$STAGE/found.txt" ||
		refuse "The package holds files its MANIFEST doesn't list, or lacks some it does: it isn't this game's."
	if [ -f "$GAME/MANIFEST" ]; then
		paths "$GAME/MANIFEST" "$STAGE/old.txt" ||
			refuse "games/cfj/MANIFEST lists a file that isn't the game's: remove the game's files by hand first."
	fi
	(cd "$UNPACK" && sha256sum -c games/cfj/MANIFEST > /dev/null 2>&1) ||
		refuse "The package is damaged (a file's SHA-256 differs): download it again."
	version=$(head -c 40 "$UNPACK/games/cfj/VERSION" 2> /dev/null | tr -cd '0-9A-Za-z._+-')
	# (the package checked first: one that can't be installed leaves the game running)
	stop_game

	mkdir -p "$GAME/logs" "$GAME/arcade" "$GAME/us" "$GAME/jp" "$GAME/eu"
	[ -f "$GAME/MANIFEST" ] && say "Updating $(cat "$GAME/VERSION" 2> /dev/null) to $version." || say "Installing $version."

	# each file put in place, the old one removed first (a rename over a file leaks space on exFAT): all of them are
	# on the card already, so each is a rename
	echo games/cfj/MANIFEST >> "$STAGE/new.txt"
	while IFS= read -r p; do
		mkdir -p "$(dirname "$FAT/$p")" && rm -f "$FAT/$p" && mv "$UNPACK/$p" "$FAT/$p" || fail "$p could not be written"
	done < "$STAGE/new.txt"
	# the files of the version before that this one doesn't have
	[ -f "$STAGE/old.txt" ] && grep -vxF -f "$STAGE/new.txt" "$STAGE/old.txt" | while IFS= read -r p; do
		rm -f "$FAT/$p" && say "Removed $p (not in this version)."
	done
	chmod +x "$FAT/MiSTer_CFJ" "$GAME/cfj-pinedra" "$GAME"/bin/cfj_mister_* "$VERIFY" "$FAT/Scripts/cfj_setup.sh" \
		"$FAT/Scripts/cfj_update.sh" 2> /dev/null
	# a Pinedra from before release 20261122 has its core by its old name: the entries load that one until it is updated
	if [ ! -f "$FAT/pinedra/config/Pinedra Collection.rbf" ] && [ -f "$FAT/pinedra/config/Pinedra Config.rbf" ]; then
		for m in "$FAT/_Other/CFJ "*" (Pinedra).mgl"; do
			[ -f "$m" ] && sed -i 's|pinedra/config/Pinedra Collection<|pinedra/config/Pinedra Config<|' "$m"
		done
		say "The menu entries load Pinedra's core by its old name (Pinedra Config): after updating Pinedra, run this again."
	fi
	rm -rf "$STAGE"
	sync

	echo
	say "Done: $version. In the menu: _Other, then \"CFJ Arcade (Pinedra)\", \"CFJ US (Pinedra)\", \"CFJ JP (Pinedra)\""
	say "or \"CFJ EU (Pinedra)\"."
	say "Newer releases: $RELEASES"
	# each PS2 version's folder, its disc an image or its files (the program's among them)
	for d in us:US:SLUS_209.50 jp:Japanese:SLPM_657.94 eu:European:SLES_528.54; do
		dir=${d%%:*} name=${d#*:} prog=${d##*:}
		name=${name%:*}
		if lists "$GAME/$dir" "\\.(iso|bin|img|chd)\$|^${prog%.*}\\.${prog#*.}\$"; then
			say "$name: the disc is in $GAME/$dir."
		else
			say "$name: put an image of your $name disc (.iso, .bin or .img), or its files, in $GAME/$dir."
		fi
	done
	if lists "$GAME/arcade" '\.(chd|iso|bin|img)$' && lists "$GAME/arcade" '^fghtjam\.zip$'; then
		say "Arcade: the DVD and the card are in $GAME/arcade."
	else
		say "Arcade: put MAME's jam1-dvd0.chd (or an image of the DVD) and fghtjam.zip in $GAME/arcade."
	fi
	ini_add
}

# a download into $2 from $3, of $4 bytes at most, in $1 seconds at most: HTTPS only, redirects too, with the
# server's certificate checked (against the MiSTer's own list, when it has one)
fetch() {
	ca=
	for f in /etc/ssl/certs/ca-certificates.crt /etc/ssl/certs/cacert.pem; do
		[ -f "$f" ] && ca="--cacert $f" && break
	done
	# shellcheck disable=SC2086
	curl -fsSL --proto =https --proto-redir =https --tlsv1.2 --max-redirs 5 --max-filesize "$4" \
		--connect-timeout 15 --max-time "$1" --retry 2 $ca -H 'Accept: application/vnd.github+json' -o "$2" "$3"
}

# 0 when version $1 is older than $2, both plain versions (0.9.0); else 1
older() {
	echo "$1" | grep -qE '^[0-9]+(\.[0-9]+)*$' && echo "$2" | grep -qE '^[0-9]+(\.[0-9]+)*$' || return 1
	awk -v a="$1" -v b="$2" 'BEGIN { n = split(a, x, "."); m = split(b, y, ".")
		for (i = 1; i <= (n > m ? n : m); i++) { if (x[i] + 0 != y[i] + 0) exit !(x[i] + 0 < y[i] + 0) }
		exit 1 }'
}

# the newest release's MiSTer package: its address (from the release's list of files, each on a line of its own
# however the answer is laid out), its version from its name, then it and its signature fetched and checked by
# cfj_verify against the release key built into it
update() {
	command -v curl > /dev/null || refuse "This MiSTer has no curl: download the package from $RELEASES instead."
	# (the installed game's checker: without it, or without a key in it, nothing downloaded can be trusted)
	[ -x "$VERIFY" ] && "$VERIFY" --key > /dev/null 2>&1 ||
		refuse "This installation can't check a download's signature: download the package from $RELEASES, put it in Scripts and run cfj_setup."
	rm -rf "$FETCHED"
	mkdir -p "$FETCHED" || refuse "$FETCHED could not be made."
	say "Asking for the newest release..."
	fetch 60 "$FETCHED/latest.json" "$LATEST" 1048576 ||
		refuse "The releases could not be read: check the MiSTer's network, and its date (the certificates need it)."
	url=$(tr ',{}[]' '\n\n\n\n\n' < "$FETCHED/latest.json" |
		sed -n 's|^[[:space:]]*"browser_download_url"[[:space:]]*:[[:space:]]*"\(https://[^"]*/cfj-mister-[^"/]*\.tar\.gz\)".*|\1|p' |
		head -n 1)
	[ -n "$url" ] || refuse "The newest release has no MiSTer package (cfj-mister-*.tar.gz); see $RELEASES."
	name=${url##*/}
	latest=${name#cfj-mister-}
	latest=${latest%.tar.gz}
	echo "$latest" | grep -qE '^[0-9A-Za-z][0-9A-Za-z._+-]{0,39}$' || refuse "The newest release's package name is odd: $name."
	have=$(cat "$GAME/VERSION" 2> /dev/null)
	if [ "${1:-}" != --force ]; then
		if [ "$latest" = "$have" ]; then
			rm -rf "$FETCHED"
			say "$have is the newest release, and it's installed."
			return 0
		fi
		older "$latest" "$have" &&
			refuse "The newest release is $latest, older than the $have installed: cfj_setup.sh --update --force installs it."
	fi
	say "The newest release is $latest; installed: ${have:-none}. Downloading $name..."
	fetch 1800 "$FETCHED/$name" "$url" 1073741824 && fetch 60 "$FETCHED/$name.sig" "$url.sig" 4096 ||
		refuse "The download failed (or the release isn't signed yet): run this again later."
	"$VERIFY" "$FETCHED/$name" "$FETCHED/$name.sig" > /dev/null 2>&1 ||
		refuse "The download's signature is wrong: it isn't the release's own package, so it was not installed."
	say "The download's signature is the release's."
	install "$FETCHED/$name"
	rm -rf "$FETCHED"
}

main() {
	echo "Capcom Fighting Jam for Pinedra GPU"
	[ -f "$GAME/VERSION" ] && echo "Installed: $(cat "$GAME/VERSION")"
	echo
	if [ "${1:-}" = --uninstall ]; then
		uninstall
	elif [ "${1:-}" = --update ]; then
		update "${2:-}"
	else
		install "${1:-}"
	fi
}

# read whole before it runs: an install or update replaces this file
main "$@"; exit $?
