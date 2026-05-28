# Linux Server Port Plan

## Summary

Port only `rum_server` to Ubuntu LTS first, using native CMake/Ninja or Make builds and system-installed dependencies. The first success target is: `rum_server` compiles on Linux, starts with the existing `ultima` game data, opens the configured TCP port, handles shutdown signals, and does not regress the existing Windows build path.

Dockerizing the server is beneficial after the native Linux port works. Docker should make the build and smoke-test environment reproducible, but it should not be the only supported path for the first port.

## Development Workflow

- Use macOS as the editing environment and Ubuntu LTS as the build/test source of truth.
- Make source changes locally in the repo, but do not treat macOS builds as proof that the Linux port works.
- Add a server build container early in the porting work so Linux feedback is available even when the native Codex machine is not Linux. This is now the active development loop for the port.
- Use an Ubuntu LTS image with development tools and server dependencies installed, then mount the repo into the container while iterating:
  - `docker build -f Dockerfile.server-build -t open-rum-server-build .`
  - `docker run --rm -it -v "$PWD:/work" -w /work open-rum-server-build bash`
  - `cmake -S . -B build-linux -G Ninja -DRUM_BUILD_SERVER_ONLY=ON -DCMAKE_BUILD_TYPE=Release`
  - `cmake --build build-linux --target rum_server`
- Use the same container for smoke tests:
  - `docker run --rm -v "$PWD:/work" -w /work open-rum-server-build ./build-linux/src/server/rum_server -help`
  - `setup/linux_server_smoke.sh`
  - The smoke helper mounts the repo read-only, copies `ultima` into container `/tmp`, starts the server, checks TCP port `58888`, and shuts it down with `SIGTERM`.
  - Publish port `58888` when testing host/container networking.
- Keep remote Linux VMs or VPS testing as a later validation step for long-running server tests, client connection tests, and deployment behavior.

## Current Status

- Branch `Linux-Server` exists for this work.
- `.DS_Store` and generated `build-linux` outputs are ignored.
- `Dockerfile.server-build` builds an Ubuntu 24.04 toolchain image and installs Squirrel 3.1 from source.
- `RUM_BUILD_SERVER_ONLY=ON` configures successfully in the Ubuntu build container.
- `rum_server` currently compiles and links successfully in the Ubuntu build container.
- Basic help smoke test succeeds: `./build-linux/src/server/rum_server -help` prints usage text.
- Runtime smoke test with `ultima` game data succeeds: the server initializes scripts, loads startup maps/pawns, listens on port `58888`, and handles `SIGTERM` shutdown.
- TCP sanity test succeeds inside the container: a connection to `127.0.0.1:58888` is accepted and reported by the server.
- `setup/linux_server_smoke.sh` keeps smoke-test writes out of tracked game data by using a temporary container-local copy of `ultima`.
- Full client protocol validation with the existing client, longer soak testing, restart testing, and production-style deployment checks still need to be done.

## Key Changes

- Add a server-focused Linux build path in CMake:
  - Keep existing Windows/MSVC behavior behind `if(WIN32)`.
  - Add Linux compiler/linker settings using standard C++17 flags.
  - Add an option such as `RUM_BUILD_SERVER_ONLY=ON` so Linux can build `rum_lib`, `rum_debugger`, and `rum_server` without client/editor/portal dependencies.
  - Resolve Linux libraries with `find_package` / `find_library`: SQLite, zlib, pthreads, and Squirrel.
- Handle third-party dependencies on Ubuntu:
  - Use Ubuntu packages for SQLite and zlib.
  - Treat Squirrel as a required system dependency because the repo only contains Squirrel headers and Windows `.lib` files, not Squirrel source.
  - Document installing/building Squirrel 3.1 into `/usr/local` if Ubuntu packages are unavailable.
- Fix POSIX server compile/runtime issues:
  - Correct Unix signal shutdown from `bShutdown = true` to `g_bShutdown = true`.
  - Use `signal(SIGPIPE, SIG_IGN)` or equivalent instead of relying on non-portable `sigignore`.
  - Guard `-service` behavior as Windows-only, or reject it on Linux with a clear message.
  - Define missing Unix socket aliases only where needed, or replace `PSOCKADDR` / `SOCKADDR` casts with standard `sockaddr*`.
  - Change Linux `select(0, ...)` to pass `max_fd + 1`.
  - Initialize `SO_REUSEADDR` with `int32_t iOptVal = 1`.
  - Fix non-Windows console color logging to use the actual parameter name, or make it a no-op/ANSI implementation.
  - Allow POSIX server builds to load source `.nut` scripts from the checked-out game data when no monolithic `game.cnut` release script is present.
  - Fix GCC-exposed map deserialization rvalue casts that caused the loader to write through a null save buffer.
- Preserve Windows behavior:
  - Do not remove Windows service support, `.exe` post-build copies, or MSVC-specific link options.
  - Keep Windows-only libraries such as `winmm` and `ws2_32` inside `if(WIN32)`.

## Docker Follow-Up

- Keep `Dockerfile.server-build` as the reproducible compile/smoke-test environment while the native port is being hardened.
- Add a separate runtime `Dockerfile.server` after the server passes real game-data startup and shutdown tests.
- Use Docker to encode dependency installation and Squirrel build/install steps.
- Expose the configured server port, defaulting to `58888`.
- Support running against existing game data by either copying `ultima` into the image for smoke tests or mounting game data at runtime.
- Keep Docker as a reproducibility and deployment aid, not a substitute for the native Linux build path.

## Interfaces

- Add documented Linux build commands, for example:
  - `cmake -S . -B build-linux -DRUM_BUILD_SERVER_ONLY=ON -DCMAKE_BUILD_TYPE=Release`
  - `cmake --build build-linux --target rum_server`
- No gameplay protocol, database schema, config file format, or script API changes are intended.
- Linux should continue to use `rum_server` plus the existing config/game data layout, with paths adjusted only through existing config values.

## Test Plan

- Configure test:
  - Fresh Ubuntu LTS environment can run CMake configure for `RUM_BUILD_SERVER_ONLY=ON`.
- Build test:
  - `rum_lib`, `rum_debugger`, and `rum_server` compile and link on Linux.
  - Existing Windows CMake generation remains valid by inspection or later Windows CI/manual build.
- Runtime smoke test:
  - Run `setup/linux_server_smoke.sh`.
  - Confirm it loads config/game data, initializes databases/scripts, listens on the configured port, accepts a TCP connection, and exits cleanly on `SIGTERM`.
- Networking sanity test:
  - Confirm the listening socket binds successfully after restart, validating `SO_REUSEADDR`.
  - Confirm no immediate crash in the network thread due to `select()` or socket typedef differences.
  - Confirm a TCP connection to `127.0.0.1:58888` is accepted while running in Docker.
- Docker smoke test, after native Linux build succeeds:
  - Build the server image.
  - Run the container with port `58888` published.
  - Confirm the server starts, listens, and shuts down cleanly.

## Assumptions

- First target is Ubuntu LTS.
- Initial scope is build-and-run only; CI, systemd units, package installers, and production deployment are follow-up work.
- Docker is useful and should be added after the native port is working.
- Dependencies should be system-installed where possible.
- Squirrel must be installed externally or from a package because this repo does not include Squirrel source files for Linux compilation.
- Client, portal, and editor Linux ports are out of scope.
