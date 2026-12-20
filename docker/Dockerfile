# SPDX-License-Identifier: MIT
FROM debian:bookworm-slim

RUN dpkg --add-architecture i386 \
 && apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    ca-certificates cabextract clang curl g++-mingw-w64-i686 \
    git p7zip-full python3-venv wine wine32:i386 \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/deps
COPY pyproject.toml uv.lock ./
RUN python3 -m venv /opt/uv \
 && /opt/uv/bin/pip install --no-cache-dir uv==0.13.1 \
 && /opt/uv/bin/uv sync --frozen --no-cache --no-install-project

# Clang on Bookworm misses the C++ headers in MinGW's thread-specific directory.
RUN ln -s "$(i686-w64-mingw32-g++ -print-file-name=include)/c++" /opt/mingw-cxx
ENV CPLUS_INCLUDE_PATH=/opt/mingw-cxx:/opt/mingw-cxx/i686-w64-mingw32:/opt/mingw-cxx/backward \
    PATH="/opt/deps/.venv/bin:/opt/uv/bin:${PATH}" \
    UV_PROJECT_ENVIRONMENT=/opt/deps/.venv \
    UV_OFFLINE=1 \
    WINEARCH=win32 \
    WINEDEBUG=-all \
    WINEDLLOVERRIDES=winemenubuilder.exe=d
WORKDIR /work
