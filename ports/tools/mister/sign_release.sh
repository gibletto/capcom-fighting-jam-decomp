#!/bin/sh
# usage: tools/mister/sign_release.sh SECRET TAG [--upload]   (Git Bash with Docker Desktop and MSYS2, on the
# maintainer's machine, in a fresh clone of TAG)
# Signs the packages CI attached to the GitHub release TAG (Windows, Linux, MiSTer), once this machine has made the
# same ones: downloads them with their .sha256s (gh release download) and checks them; builds the tag here with
# tools/windows/build.sh, tools/linux/build.sh and tools/mister/build.sh; and only when every package is CI's, byte
# for byte, signs CI's with the release key's secret half (PACKAGE.sig) and checks the signatures against
# tools/mister/update_key.pub. With --upload, and only then, the .sigs are attached to the release. The secret is read
# here and goes nowhere else; the files are kept in a folder of their own, named at the end. CC: the C compiler for
# the signer (default gcc; on Windows, MSYS2's MinGW gcc, its bin folder first on PATH).
set -eu
usage="usage: sign_release.sh SECRET TAG [--upload]"
port=$(cd "$(dirname "$0")/../.." && pwd)
secret=${1:?$usage}
tag=${2:?$usage}
upload=
if [ $# -gt 2 ]; then
    [ "$3" = --upload ] && [ $# -eq 3 ] || { echo "$usage" >&2; exit 2; }
    upload=1
fi
v=${tag#v}
win=cfj-windows-$v.zip lin=cfj-linux-$v.tar.gz mis=cfj-mister-$v.tar.gz
[ -f "$secret" ] || { echo "sign_release: no secret key at $secret" >&2; exit 1; }
# (never inside a repository, where a commit could take it)
if git -C "$(dirname "$secret")" rev-parse --git-dir > /dev/null 2>&1; then
    echo "sign_release: the secret key is inside a git repository; keep it outside every one" >&2
    exit 1
fi
public=$(grep -E '^[0-9a-f]{64}$' "$port/tools/mister/update_key.pub" || true)
[ -n "$public" ] || { echo "sign_release: tools/mister/update_key.pub holds no key" >&2; exit 1; }

# this checkout is the tag's commit, as committed
head=$(git -C "$port" rev-parse HEAD)
want=$(git -C "$port" rev-parse -q --verify "refs/tags/$tag^{commit}" || true)
[ -n "$want" ] || { echo "sign_release: no tag $tag here (git fetch --tags)" >&2; exit 1; }
[ "$head" = "$want" ] || { echo "sign_release: this checkout isn't $tag (git checkout $tag)" >&2; exit 1; }
[ -z "$(git -C "$port" status --porcelain --untracked-files=no)" ] ||
    { echo "sign_release: the checkout has changes; the build would not be the tag's" >&2; exit 1; }

# the signer, built from the tree, and the secret's public half: the one players' cfj_verify trusts
tool=$port/build/release_sign
mkdir -p "$port/build"
lib=
case $(uname -s) in MINGW* | MSYS* | CYGWIN*) lib=-lbcrypt ;; esac
cc=${CC:-gcc}
# shellcheck disable=SC2086
"$cc" -std=gnu11 -O2 -Wall -Wextra -I "$port/port/ext/monocypher" -I "$port/port/front" \
    "$port/tools/mister/release_sign.c" "$port/port/ext/monocypher/monocypher.c" -o "$tool" $lib ||
    { echo "sign_release: $cc can't build release_sign (on Windows: PATH=/c/msys64/mingw64/bin:\$PATH)" >&2; exit 1; }
[ "$("$tool" public "$secret")" = "$public" ] ||
    { echo "sign_release: that secret key isn't tools/mister/update_key.pub's" >&2; exit 1; }

case $secret in /* | [A-Za-z]:*) ;; *) secret=$PWD/$secret ;; esac
work=$(mktemp -d "${TMPDIR:-/tmp}/cfj-sign.XXXXXX")
# CI's packages
(cd "$port" && gh release download "$tag" -D "$work/ci" -p "$win" -p "$win.sha256" -p "$lin" -p "$lin.sha256" \
    -p "$mis" -p "cfj-mister-$v.sha256" -p cfj_setup.sh)
(cd "$work/ci" && sha256sum -c --quiet "$win.sha256" "$lin.sha256" "cfj-mister-$v.sha256") ||
    { echo "sign_release: CI's files don't match their .sha256" >&2; exit 1; }
# this machine's
sh "$port/tools/windows/build.sh" "$v" "$work/here"
sh "$port/tools/linux/build.sh" "$v" "$work/here"
sh "$port/tools/mister/build.sh" "$v" "$work/here"
for f in "$work/ci"/*; do
    f=$(basename "$f")
    cmp -s "$work/ci/$f" "$work/here/$f" ||
        { echo "sign_release: CI's $f isn't the one this checkout builds; nothing signed ($work)" >&2; exit 1; }
done

cd "$work/ci"
"$tool" sign "$secret" "$win" "$lin" "$mis"
"$tool" check "$public" "$win" "$lin" "$mis"
if [ -n "$upload" ]; then
    (cd "$port" && gh release upload "$tag" "$work/ci/$win.sig" "$work/ci/$lin.sig" "$work/ci/$mis.sig")
fi
echo "sign_release: $work/ci/*.sig"
