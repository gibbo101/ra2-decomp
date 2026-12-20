# Checking a match in Docker

Use a dedicated checkout on a Linux x86-64 machine with Bash, tar and a local
Docker Engine. The host needs no Wine or Python installation. Start at the root
of a fresh checkout. The image uses 32-bit Wine and cannot reuse a 64-bit
Wine prefix created on the host.

```sh
./docker/ra2 build
./docker/ra2 setup
```

The image contains Wine, Clang, the i686 MinGW headers and the Python packages
from `uv.lock`. Rebuild after changing the lockfile or the Dockerfile. The build
context contains only the Dockerfile, `pyproject.toml` and `uv.lock`. The
wrapper passes extra build flags such as `--no-cache` to `docker build`.

Setup runs [the normal setup script](../tools/setup_toolchain.sh) with network
access. It downloads and checks the compiler inputs, creates the Wine prefix,
checks out the reference sources and generates the YRpp tables in your checkout.
Allow several GB of disk space. Look for the VC6 SP3 stamp `12.00.8447` at the end.

Copy your own [supported executable](../README.md#getting-started) to
`orig/gamemd.exe`. Then run any of the following.

```sh
./docker/ra2 check src/house.cpp 0x004F5190
./docker/ra2 checkall
./docker/ra2 test discover -s tools
./docker/ra2 exec bash
```

Each command runs as your UID and GID with the checkout mounted read-write at
`/work`. Docker removes the container on exit. Checks, tests and `exec` run with
networking disabled. Keep local inputs and outputs in this checkout. A symlink
to a sibling checkout will not resolve in the container. Use separate checkouts
for simultaneous runs so they have independent Wine prefixes and build outputs.

For the [native CD check](../tools/exelink/README.md#verify-the-native-cd-link),
use a checkout without `build/exelink` and set `RA2_DXGUID_LIB` to the host path
of your DirectX 6.1 library. The wrapper mounts this file read-only.

```sh
RA2_DXGUID_LIB=/path/to/DXGUID.LIB ./docker/ra2 exec bash tools/exelink/verify_cd.sh
```
