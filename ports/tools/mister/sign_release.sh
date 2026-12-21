#!/bin/sh
# usage: tools/mister/sign_release.sh SECRET TAG [--upload]   (Git Bash or Linux, on the maintainer's machine, in a
# checkout of TAG)
# Signs the MiSTer package CI attached to the GitHub release TAG, once this machine has made the same one:
# downloads cfj-mister-VERSION.tar.gz, its .sha256 and cfj_setup.sh (gh release download) and checks them against
# the .sha256; builds the tag here with tools/mister/build.sh; and only when its package is CI's, byte for byte,
# signs CI's with the release key's secret half (PACKAGE.sig) and checks the signature against
# tools/mister/update_key.pub. With --upload, and only then, the .sig is attached to the release. The secret is read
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
name=cfj-mister-$v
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
"$cc" -std=gnu11 -O2 -Wall -Wextra -I "$port/port/ext/monocypher" -I "$port/port/mister" \
    "$port/tools/mister/release_sign.c" "$port/port/ext/monocypher/monocypher.c" -o "$tool" $lib ||
    { echo "sign_release: $cc can't build release_sign (on Windows: PATH=/c/msys64/mingw64/bin:\$PATH)" >&2; exit 1; }
[ "$("$tool" public "$secret")" = "$public" ] ||
    { echo "sign_release: that secret key isn't tools/mister/update_key.pub's" >&2; exit 1; }

work=$(mktemp -d "${TMPDIR:-/tmp}/cfj-sign.XXXXXX")
# CI's package
(cd "$port" && gh release download "$tag" -D "$work/ci" -p "$name.tar.gz" -p "$name.sha256" -p cfj_setup.sh)
(cd "$work/ci" && sha256sum -c --quiet "$name.sha256") ||
    { echo "sign_release: CI's files don't match their $name.sha256" >&2; exit 1; }
# this machine's
sh "$port/tools/mister/build.sh" "$v" "$work/here"
for f in "$name.tar.gz" "$name.sha256" cfj_setup.sh; do
    cmp -s "$work/ci/$f" "$work/here/$f" ||
        { echo "sign_release: CI's $f isn't the one this checkout builds; nothing signed ($work)" >&2; exit 1; }
done

"$tool" sign "$secret" "$work/ci/$name.tar.gz"
"$tool" check "$public" "$work/ci/$name.tar.gz"
if [ -n "$upload" ]; then
    (cd "$port" && gh release upload "$tag" "$work/ci/$name.tar.gz.sig")
fi
echo "sign_release: $work/ci/$name.tar.gz.sig"
