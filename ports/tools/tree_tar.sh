#!/bin/sh
# usage: tools/tree_tar.sh TAR PORT DECOMP
# The port's and the decompilation's sources as port/ and decomp/ in TAR, for a build in a container's own file system
# (tools/linux/build.sh, tools/mister/build.sh): through Docker Desktop's shares of a Windows folder it takes ten
# times as long. The files are git's, changed ones as they are, and new ones that aren't ignored.
set -eu
[ -d "$(dirname "$1")" ] || exit 1
to=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
: > "$to.list"
add() { # FOLDER NAME MODE
    (cd "$1" && git ls-files -z --cached --others --exclude-standard > "$to.list" &&
        tar "$3" "$to" --null --no-recursion --transform "s,^,$2/,S" -T "$to.list")
}
add "$2" port -cf
add "$3" decomp -rf
rm -f "$to.list"
