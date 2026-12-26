#!/usr/bin/env bash
# Build, test and package Apollo on Windows.
#
# Run this script from an MSYS2 UCRT64 shell. The required packages are listed in docs/building.md.
#
# Usage:
#   bash scripts/windows_build.sh [step...]
#
# Steps (all of them are run in this order when no step is given):
#   configure  Configure the build directory with CMake
#   build      Build Apollo, its tools and the tests
#   test       Run the test suite
#   package    Create the NSIS installer and the portable ZIP archive
#
# Environment variables:
#   BUILD_DIR      Build directory, relative to the repository root (default: build)
#   BUILD_TYPE     CMake build type (default: RelWithDebInfo)
#   BUILD_VERSION  Version of the build, e.g. 0.4.9. A development version (0.0.0) is used when unset.
#   NODE_DIR       Directory of the official Node.js installation. It is appended to PATH when npm is not found
#                  (default: /c/Program Files/nodejs)
#   TEST_FILTER    GoogleTest filter for the test step. The suites that initialize the platform layer reset the
#                  default audio device of the machine, which interrupts the sound of a running stream. Leave them
#                  out while somebody is streaming from this machine: "-*AudioTest*:*EncoderTest*:*MouseHIDTest*"
set -euo pipefail

BUILD_DIR="${BUILD_DIR:-build}"
BUILD_TYPE="${BUILD_TYPE:-RelWithDebInfo}"
NODE_DIR="${NODE_DIR:-/c/Program Files/nodejs}"

cd "$(dirname "${BASH_SOURCE[0]}")/.."

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
  echo "error: this script has to be run from an MSYS2 UCRT64 shell (MSYSTEM=${MSYSTEM:-unset})" >&2
  exit 1
fi

# The web UI is built with the official Node.js, see docs/building.md
if ! command -v npm > /dev/null 2>&1; then
  export PATH="${PATH}:${NODE_DIR}"
fi
if ! command -v npm > /dev/null 2>&1; then
  echo "error: npm was not found, install Node.js or set NODE_DIR (see docs/building.md)" >&2
  exit 1
fi

# CMake only uses the version from the environment when both BRANCH and BUILD_VERSION are set
if [[ -n "${BUILD_VERSION:-}" ]]; then
  export BUILD_VERSION
  export BRANCH="${BRANCH:-$(git rev-parse --abbrev-ref HEAD)}"
  if [[ -z "${COMMIT:-}" ]]; then
    COMMIT="$(git rev-parse --short HEAD)"
    if [[ -n "$(git status --porcelain --untracked-files=no)" ]]; then
      COMMIT="${COMMIT}-dirty"
    fi
  fi
  export COMMIT
fi

configure() {
  cmake -B "${BUILD_DIR}" -G Ninja -S . \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DBUILD_TESTS=ON \
    -DSUNSHINE_ASSETS_DIR=assets
}

build() {
  ninja -C "${BUILD_DIR}"
}

run_tests() {
  (cd "${BUILD_DIR}/tests" && ./test_sunshine.exe ${TEST_FILTER:+"--gtest_filter=${TEST_FILTER}"})
}

package() {
  (cd "${BUILD_DIR}" && cpack -G NSIS && cpack -G ZIP)
  ls -l "${BUILD_DIR}/cpack_artifacts/"*.exe "${BUILD_DIR}/cpack_artifacts/"*.zip
}

if [[ $# -eq 0 ]]; then
  set -- configure build test package
fi

for step in "$@"; do
  echo "==> ${step}"
  case "${step}" in
    configure) configure ;;
    build) build ;;
    test) run_tests ;;
    package) package ;;
    *)
      echo "error: unknown step '${step}' (expected: configure, build, test, package)" >&2
      exit 1
      ;;
  esac
done
