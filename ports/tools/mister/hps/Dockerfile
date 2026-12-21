# MiSTer_CFJ's toolchain (tools/mister/build-hps.sh): Arm's GCC 10.2 for arm-none-linux-gnueabihf, the one Main_MiSTer
# builds with (from Arm's download store; developer.arm.com sends there), checked by its sha256, on the game's pinned
# image base and the frozen bullseye archive (make, xz)
FROM python:3.11-slim-bullseye@sha256:9e25f400253a5fa3191813d6a67eb801ca1e6f012b3bd2588fa6920b59e3eba6
RUN printf 'deb http://archive.debian.org/debian bullseye main\n' > /etc/apt/sources.list \
    && apt-get -o Acquire::Check-Valid-Until=false update \
    && apt-get install -y --no-install-recommends make xz-utils wget ca-certificates \
    && rm -rf /var/lib/apt/lists/*
RUN wget -q -O /tmp/gcc.tar.xz "https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu-a/10.2-2020.11/binrel/gcc-arm-10.2-2020.11-x86_64-arm-none-linux-gnueabihf.tar.xz" \
    && echo "102825ae56c9e00142d06f35d2bdd3299edb6060e84a275a25b095e66fd3fc2a  /tmp/gcc.tar.xz" | sha256sum -c \
    && mkdir /opt/gcc-arm && tar -xJf /tmp/gcc.tar.xz -C /opt/gcc-arm --strip-components=1 && rm /tmp/gcc.tar.xz
ENV PATH=/opt/gcc-arm/bin:$PATH
WORKDIR /src
