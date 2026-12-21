#!/bin/sh
# usage: tools/mister/update_gate.sh OUTDIR [PACKAGE]   (Git Bash with Docker Desktop, or Linux with Docker)
# The MiSTer installer's gate: update_gate.py in a Debian container (image cfj-update-gate) with curl, OpenSSL and
# BusyBox. It signs packages with a test key made for the run (never the release key), serves them over HTTPS from a
# test certificate, and runs cfj_setup.sh on throwaway card folders in OUTDIR: installs and updates that must work,
# and bad names, links, signatures, versions and HTTP steps that must be refused with nothing changed. Exit status 0
# when every case passes. PACKAGE: a real cfj-mister-VERSION.tar.gz (package.sh's) to install, update (signed with the
# test key) and uninstall the same way.
set -eu
out=${1:?usage: update_gate.sh OUTDIR [PACKAGE]}
port=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
docker build -q -t cfj-update-gate - > /dev/null << 'EOF'
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends bash busybox ca-certificates curl gcc libc6-dev \
        openssl python3 tar gzip && rm -rf /var/lib/apt/lists/*
EOF
real=
if [ $# -gt 1 ]; then
    mkdir -p "$out/real"
    cp "$2" "$out/real/"
    real=/w/real/$(basename "$2")
fi
# shellcheck disable=SC2086
MSYS_NO_PATHCONV=1 docker run --rm -v "$(host "$port"):/port:ro" -v "$(host "$out"):/w" cfj-update-gate \
    python3 -I /port/tools/mister/update_gate.py /w $real
