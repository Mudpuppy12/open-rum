#!/usr/bin/env bash
set -euo pipefail

IMAGE="${OPEN_RUM_SERVER_BUILD_IMAGE:-open-rum-server-build}"
PORT="${OPEN_RUM_SERVER_PORT:-58888}"
FPS="${OPEN_RUM_SERVER_FPS:-10}"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SERVER="${REPO_ROOT}/build-linux/src/server/rum_server"

if ! command -v docker >/dev/null 2>&1; then
  echo "docker is required to run the Linux server smoke test" >&2
  exit 1
fi

if [[ ! -x "${SERVER}" ]]; then
  echo "Missing Linux server binary: ${SERVER}" >&2
  echo "Build it first with: docker run --rm -v \"\$PWD:/work\" -w /work ${IMAGE} cmake --build build-linux --target rum_server" >&2
  exit 1
fi

docker run --rm \
  -p "${PORT}:${PORT}" \
  -v "${REPO_ROOT}:/work:ro" \
  -w /tmp \
  -e "OPEN_RUM_SERVER_PORT=${PORT}" \
  -e "OPEN_RUM_SERVER_FPS=${FPS}" \
  "${IMAGE}" \
  bash -lc '
    set -euo pipefail

    game_dir="/tmp/open-rum-test-game"
    server="/work/build-linux/src/server/rum_server"
    port="${OPEN_RUM_SERVER_PORT}"
    fps="${OPEN_RUM_SERVER_FPS}"

    rm -rf "${game_dir}"
    cp -a /work/ultima "${game_dir}"

    "${server}" -game "${game_dir}" -port "${port}" -fps "${fps}" &
    server_pid=$!

    cleanup() {
      if kill -0 "${server_pid}" 2>/dev/null; then
        kill -TERM "${server_pid}" 2>/dev/null || true
        wait "${server_pid}" 2>/dev/null || true
      fi
    }
    trap cleanup EXIT

    for _ in $(seq 1 30); do
      if bash -lc "</dev/tcp/127.0.0.1/${port}" 2>/dev/null; then
        kill -TERM "${server_pid}"
        wait "${server_pid}"
        trap - EXIT
        exit 0
      fi

      if ! kill -0 "${server_pid}" 2>/dev/null; then
        wait "${server_pid}"
        exit 1
      fi

      sleep 1
    done

    echo "Timed out waiting for rum_server to accept TCP connections on port ${port}" >&2
    exit 1
  '
