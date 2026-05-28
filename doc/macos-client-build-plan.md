# macOS Client Build Plan

## Summary

Compile `rum_client` on macOS as the next validation step after the Linux server port. The first success target is a local macOS `rum_client` binary that configures with CMake, links against macOS/Homebrew dependencies, opens the GLFW/OpenGL window, loads the existing `ultima` client data, and can attempt a connection to the Dockerized Linux `rum_server`.

This plan is compile-and-smoke-test focused. A polished `.app` bundle, notarization, installer, Portal integration, and native macOS audio backend are follow-up work.

## Current Findings

- The client already has a GLFW/OpenGL rendering path and GLFW input path, which are viable for macOS.
- The current client CMake file is Windows/MSVC oriented:
  - bundled SDK libraries are Windows `.lib` files only;
  - MSVC flags and post-build copy commands are unconditional;
  - target links use Windows library names such as `FreeImageLib`, `LibPNG`, `fmodex64_vc`, `sqstdlibD`, and `ZLib`.
- The client source still has non-Windows compile stops:
  - `c_rum.cpp`: UTF-8 startup, signal handling, message handler, restart process, `ShowUsage`;
  - `c_rum.h`: custom message handler declaration;
  - `c_graphics.cpp`: `MessageBox` implementation;
  - `c_patcher.cpp`: platform id.
- FMOD is the largest client-specific dependency gap. The repo contains FMOD Ex Windows import libraries only, so the initial macOS build should compile without audio by adding a no-op sound backend.

## Implementation Plan

### 1. Add a macOS client CMake path

- Add a client-focused option such as `RUM_BUILD_CLIENT_ONLY=ON`.
- When `RUM_BUILD_CLIENT_ONLY=ON`, build only `rum_lib`, `rum_debugger`, and `rum_client`; skip server, portal, and editor.
- Keep existing Windows behavior under `if(WIN32)` and avoid changing Windows linker flags or post-build behavior.
- On Apple/macOS:
  - require `USE_GLFW=ON`;
  - default `USE_FMOD=OFF`;
  - use system/Homebrew dependencies through `find_package`, `find_library`, and `find_path`;
  - link macOS frameworks required by GLFW/OpenGL, including `OpenGL`, `Cocoa`, `IOKit`, and `CoreVideo`.

Expected configure command:

```bash
cmake -S . -B build-macos-client -G Ninja \
  -DRUM_BUILD_CLIENT_ONLY=ON \
  -DUSE_GLFW=ON \
  -DUSE_FMOD=OFF \
  -DCMAKE_BUILD_TYPE=Release
```

Expected build command:

```bash
cmake --build build-macos-client --target rum_client
```

### 2. Use macOS/Homebrew dependencies

- Install or document these build dependencies:

```bash
brew install cmake ninja glfw freeimage freetype sqlite zlib squirrel
```

- If Homebrew does not provide usable Squirrel 3.1 libraries, reuse the server approach:
  - build Squirrel 3.1 from source;
  - install it into `/usr/local` or a documented local prefix;
  - point CMake at that prefix.
- Use the repo’s bundled headers only where they are header-only or source-included. Do not try to link macOS against bundled Windows `.lib` files.

### 3. Make the client compile on POSIX/macOS

- Replace non-Windows `#error` stops with macOS/POSIX behavior:
  - UTF-8 setup: no-op on macOS; keep Windows `SetConsoleOutputCP` unchanged.
  - Signal handling: register `SIGINT`, `SIGTERM`, and `SIGABRT`; request logout, then set `g_cConfigStruct.m_bShutdown = true`.
  - Custom message handler: provide a non-Windows stub returning “not handled”.
  - `ShowUsage`: print a console message instead of using Windows `MessageBoxA`.
  - Restart: either disable restart on macOS for the first build or use `posix_spawn` later; first build should log that restart is unsupported.
  - Network nonblocking and socket error code types: use `unsigned long` / `socklen_t` and POSIX-compatible constants as already done for the server.
- Allow POSIX client builds to load source `.nut` scripts when no monolithic `game.cnut` exists, matching the server-side Linux behavior.
- Add `PLATFORM_ID` for macOS in `c_patcher.cpp`, using the existing platform enum/string convention. Do not alter patch protocol semantics.
- Keep Windows code paths intact.

### 4. Add a no-op audio backend for the first macOS build

- Add `rumClientSound` implementation for `!USE_FMOD`.
- The no-op backend must:
  - expose the same static methods used by `c_rum.cpp`: `Init`, `Update`, `Shutdown`, `ScriptBind`, and `SetListenerPosition`;
  - derive from `rumSound`;
  - return safe values for play/pause/stop/volume operations;
  - avoid loading or decoding sound data.
- CMake should compile `c_sound_fmod.cpp` only when `USE_FMOD=ON` and compile the no-op backend when `USE_FMOD=OFF`.
- Acceptance for this phase is “client runs without audio,” not audio feature parity.

### 5. Handle graphics/input macOS details

- Keep the GLFW renderer as the only macOS graphics path.
- Include `GLFW/glfw3native.h` only where needed; avoid Windows native handle APIs on macOS.
- Keep OpenGL 2.1 compatibility for the first pass because the renderer uses fixed-function calls.
- Implement `rumClientGraphicBase::MessageBox` on macOS as console/log output first; native alert dialogs can be added later.
- Verify FreeImage header casing on macOS. If Homebrew installs `FreeImage.h` instead of `freeimage.h`, handle that with CMake include paths or a guarded include.

### 6. Smoke-test against the Linux server

- Start the Linux server with the existing helper:

```bash
setup/linux_server_smoke.sh
```

- For an interactive client test, run the Linux server persistently in Docker:

```bash
docker run --rm -it -p 58888:58888 -v "$PWD:/work:ro" -w /tmp open-rum-server-build bash
```

Inside the container, copy `ultima` to `/tmp/open-rum-test-game` and run:

```bash
/work/build-linux/src/server/rum_server -game /tmp/open-rum-test-game -port 58888 -fps 10
```

- Run the macOS client:

```bash
./build-macos-client/src/client/rum_client -game ultima -server 127.0.0.1 -port 58888
```

## Test Plan

- Configure test:
  - CMake configure succeeds with `RUM_BUILD_CLIENT_ONLY=ON`, `USE_GLFW=ON`, and `USE_FMOD=OFF`.
- Build test:
  - `rum_lib`, `rum_debugger`, and `rum_client` compile and link on macOS.
- Runtime smoke test:
  - `rum_client -help` or an equivalent no-game startup path does not crash.
  - Client window opens through GLFW.
  - Client loads `ultima` databases/scripts/assets far enough to reach `OnGameInit`.
- Server connection test:
  - Dockerized Linux `rum_server` listens on `127.0.0.1:58888`.
  - macOS client connects to the server.
  - Validate login/account flow, initial map sync, basic movement/input, and clean disconnect.
- Regression check:
  - Linux server build still passes `setup/linux_server_smoke.sh`.
  - Windows-specific client CMake and source paths remain guarded and unchanged by inspection.

## Assumptions

- First macOS target is the current developer Mac, likely Apple Silicon.
- Initial target is a command-line `rum_client` executable, not a `.app` bundle.
- Initial macOS client build may run without audio.
- GLFW/OpenGL is the intended macOS rendering path.
- Homebrew is acceptable for macOS dependency installation.
- Portal, editor, packaging, notarization, and FMOD replacement are out of scope for the first compile milestone.
