#!/usr/bin/env bash
# Configure, build, test and package this project on Windows.
#
# Run it from an MSYS2 UCRT64 shell that has the packages listed in docs/building.md.
# It also needs Node.js and the .NET SDK, and WiX Toolset 3.14 for the "package" step.
#
# Usage:  scripts/windows_build.sh [configure] [build] [test] [package] [installer]
#         Without arguments it runs: configure build test
#
#   configure   Generate the build system in BUILD_DIR.
#   build       Compile everything, the tests included.
#   test        Run the tests with ctest.
#   package     Build the MSI (target package_msi).
#   installer   Build the setup program around the MSI (target package_installer).
#
# Environment:
#   BUILD_VERSION   Version to build, for example 1.0.0. Required for configure.
#   BUILD_DIR       Build directory. Default: build
#   JOBS            Parallel compile jobs. Default: one per 3 GB of free memory, at most
#                   one per processor. The large sources need 2 to 3 GB each, and the
#                   compiler fails with "out of memory" when there are too many of them.
#   REPO_OWNER      Owner and name of the GitHub repository that publishes this build.
#   REPO_NAME       Both the host and the web interface look there for updates, and the
#                   publisher links point there. Default: the upstream repository.
#   PUBLISHER_NAME  Publisher the host reports. Default: REPO_OWNER
#   DOTNET          dotnet executable. Default: the one on PATH
#   NPM             npm executable. Default: npm.cmd or npm on PATH
#   WIX             Root of WiX Toolset 3.14: the folder that contains bin\candle.exe.
#                   Needed for package and installer when WiX is not installed system-wide.
#   WEBRTC_ROOT     Folder of the pinned WebRTC package, as fetched by
#                   scripts/download_webrtc_release.ps1. Streaming to a browser is only
#                   built when this is set.
#   CMAKE_ARGS      Extra arguments for the configure step.
#   CTEST_ARGS      Extra arguments for ctest, for example: -L fast
#
# The fixed file version of the Windows binaries counts two-minute steps from the tag of
# the version being built (for example v1.0.0) or, without such a tag, from the commit that
# is checked out. A build directory remembers the last value and refuses to go back. After
# a new commit without a tag that is exactly what happens: delete
# BUILD_DIR/generated_versioninfo and configure again, or create the tag first.
set -euo pipefail

if [[ "${MSYSTEM:-}" != "UCRT64" && "${MSYSTEM:-}" != "CLANGARM64" ]]; then
  echo "Run this from an MSYS2 UCRT64 (or CLANGARM64) shell; MSYSTEM is '${MSYSTEM:-}'." >&2
  exit 1
fi

source_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${BUILD_DIR:-build}"
[[ "$build_dir" = /* || "$build_dir" =~ ^[A-Za-z]: ]] || build_dir="$source_dir/$build_dir"

default_jobs() {
  local processors free_kb by_memory
  processors="$(nproc 2>/dev/null || echo 4)"
  free_kb="$(awk '/^MemFree:/ {print $2}' /proc/meminfo 2>/dev/null || true)"
  if [[ "$free_kb" =~ ^[0-9]+$ ]]; then
    by_memory=$(( free_kb / (3 * 1024 * 1024) ))
    (( by_memory < 1 )) && by_memory=1
    (( by_memory < processors )) && processors="$by_memory"
  fi
  echo "$processors"
}
jobs="${JOBS:-$(default_jobs)}"

find_tool() {
  # usage: find_tool <explicit value> <name>...
  local explicit="$1"; shift
  if [[ -n "$explicit" ]]; then
    echo "$explicit"
    return
  fi
  local name path
  for name in "$@"; do
    if path="$(command -v "$name" 2>/dev/null)"; then
      cygpath -m "$path"
      return
    fi
  done
  return 1
}

warn_if_tree_looks_modified() {
  # MSYS2's git does not read the settings of Git for Windows. A tree that was checked out by
  # Git for Windows with core.autocrlf looks entirely modified to it, and the build then labels
  # the installer "<version>-dirty".
  local changed
  changed="$(git -C "$source_dir" status --porcelain --untracked-files=no 2>/dev/null | wc -l)"
  if (( changed > 100 )); then
    echo "warning: $(command -v git) sees $changed modified files in $source_dir." >&2
    echo "         If the tree was checked out by another git with core.autocrlf, run" >&2
    echo "         'git config core.autocrlf true' in it; otherwise the build is labelled dirty." >&2
  fi
}

step_configure() {
  if [[ -z "${BUILD_VERSION:-}" ]]; then
    echo "Set BUILD_VERSION, for example: BUILD_VERSION=1.0.0 $0 configure" >&2
    exit 1
  fi
  warn_if_tree_looks_modified
  local dotnet npm
  dotnet="$(find_tool "${DOTNET:-}" dotnet)" || { echo "dotnet was not found; install the .NET SDK or set DOTNET." >&2; exit 1; }
  npm="$(find_tool "${NPM:-}" npm.cmd npm)" || { echo "npm was not found; install Node.js or set NPM." >&2; exit 1; }
  if ! "$dotnet" --list-sdks 2>/dev/null | grep -q .; then
    echo "'$dotnet' has no SDK, only a runtime. Install the .NET SDK or set DOTNET." >&2
    exit 1
  fi

  local args=(
    -S "$source_dir" -B "$build_dir" -G Ninja
    -DCMAKE_BUILD_TYPE=Release
    -DBUILD_TESTS=ON
    -DBUILD_DOCS=OFF
    # The drivers come as signed packages; they are not built here.
    -DBUILD_SUNSHINE_VIRTUAL_DISPLAY_DRIVER=OFF
    -DBUILD_VIRTUALDISPLAY_PROBE=OFF
    -DBUILD_VIRTUALDISPLAY_TOOLS=OFF
    -DBUILD_VIRTUALDISPLAY_VULKAN_LAYER=OFF
    -DSUNSHINE_ASSETS_DIR=assets
    "-DSUNSHINE_DOTNET_EXECUTABLE=$dotnet"
    "-DSUNSHINE_NPM_EXECUTABLE=$npm"
  )
  if [[ -n "${REPO_OWNER:-}" || -n "${REPO_NAME:-}" ]]; then
    if [[ -z "${REPO_OWNER:-}" || -z "${REPO_NAME:-}" ]]; then
      echo "Set both REPO_OWNER and REPO_NAME, or neither." >&2
      exit 1
    fi
    args+=(
      "-DSUNSHINE_REPO_OWNER=$REPO_OWNER"
      "-DSUNSHINE_REPO_NAME=$REPO_NAME"
      "-DSUNSHINE_PUBLISHER_NAME=${PUBLISHER_NAME:-$REPO_OWNER}"
      "-DSUNSHINE_PUBLISHER_WEBSITE=https://github.com/$REPO_OWNER/$REPO_NAME"
      "-DSUNSHINE_PUBLISHER_ISSUE_URL=https://github.com/$REPO_OWNER/$REPO_NAME/issues"
    )
  fi
  if [[ -n "${WEBRTC_ROOT:-}" ]]; then
    local webrtc
    webrtc="$(cygpath -m "$WEBRTC_ROOT")"
    args+=(
      -DSUNSHINE_ENABLE_WEBRTC=ON
      "-DWEBRTC_ROOT=$webrtc"
      "-DWEBRTC_INCLUDE_DIR=$webrtc/include"
      "-DWEBRTC_LIBRARY=$webrtc/lib/libwebrtc.dll.a"
    )
  fi
  # shellcheck disable=SC2206  # CMAKE_ARGS is a list of words by design
  args+=(${CMAKE_ARGS:-})

  BUILD_VERSION="$BUILD_VERSION" cmake "${args[@]}"
}

require_configured() {
  if [[ ! -f "$build_dir/build.ninja" ]]; then
    echo "'$build_dir' is not configured yet; run the configure step first." >&2
    exit 1
  fi
}

step_build() {
  require_configured
  echo "Compiling with $jobs parallel jobs"
  cmake --build "$build_dir" --target all --parallel "$jobs"
}

step_test() {
  require_configured
  # shellcheck disable=SC2086  # CTEST_ARGS is a list of words by design
  ctest --test-dir "$build_dir" --output-on-failure --no-tests=error ${CTEST_ARGS:-}
}

step_package() {
  require_configured
  cmake --build "$build_dir" --target package_msi --parallel "$jobs"
  ls -l "$build_dir"/cpack_artifacts/*.msi
}

step_installer() {
  require_configured
  cmake --build "$build_dir" --target package_installer --parallel "$jobs"
  ls -l "$build_dir"/cpack_artifacts/*.exe
}

refresh_git_index() {
  # Different gits record file times differently. If the tree was last touched by another git
  # than the one on PATH here, this one sees stale index entries. A git that the build starts
  # while another holds the index lock then reports the tree as modified, and the installer is
  # labelled "<version>-dirty" although nothing changed.
  git -C "$source_dir" update-index -q --refresh >/dev/null 2>&1 || true
}

(( $# )) || set -- configure build test
refresh_git_index
for step in "$@"; do
  case "$step" in
    configure|build|test|package|installer)
      echo "=== $step ($(date +%H:%M:%S))"
      "step_$step"
      ;;
    *)
      echo "Unknown step '$step'. Steps: configure build test package installer" >&2
      exit 2
      ;;
  esac
done
echo "=== done ($(date +%H:%M:%S))"
