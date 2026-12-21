# The MiSTer game's toolchain: Debian bullseye's armhf gcc, whose glibc (2.31) is the MiSTer's; ninja built with
# 64-bit file offsets, to read a Docker Desktop folder from Windows (whose inode numbers pass 32 bits)
#   docker build -t cfj-bullseye-armhf tools/mister
FROM python:3.11-slim-bullseye@sha256:9e25f400253a5fa3191813d6a67eb801ca1e6f012b3bd2588fa6920b59e3eba6
RUN printf 'deb http://archive.debian.org/debian bullseye main\ndeb http://archive.debian.org/debian-security bullseye-security main\ndeb http://archive.debian.org/debian bullseye-backports main\n' > /etc/apt/sources.list \
    && apt-get -o Acquire::Check-Valid-Until=false update \
    && apt-get install -y --no-install-recommends g++ gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf \
        libc6-dev-armhf-cross make wget ca-certificates \
    && apt-get install -y --no-install-recommends -t bullseye-backports cmake \
    && rm -rf /var/lib/apt/lists/*
RUN wget -q -O /tmp/ninja.tar.gz https://github.com/ninja-build/ninja/archive/refs/tags/v1.12.1.tar.gz \
    && echo "821bdff48a3f683bc4bb3b6f0b5fe7b2d647cf65d52aeb63328c91a6c6df285a  /tmp/ninja.tar.gz" | sha256sum -c \
    && mkdir /tmp/ninja && tar -xzf /tmp/ninja.tar.gz -C /tmp/ninja --strip-components=1 \
    && cd /tmp/ninja && CFLAGS=-D_FILE_OFFSET_BITS=64 python3 configure.py --bootstrap > /dev/null \
    && install -m 755 ninja /usr/local/bin/ninja && cd / && rm -rf /tmp/ninja /tmp/ninja.tar.gz
WORKDIR /work
