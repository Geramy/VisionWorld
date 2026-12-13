#!/usr/bin/env bash
# Builds the Lemonade Nexus SDK at a pinned commit, with the patches beside this
# script, for cmake/libraries/nexus.cmake.
#
#   build.sh <platform> <output directory> [--sanitize]
#
# Platforms: macos, linux, visionos, visionos-simulator, ios, ios-simulator. Needs
# git, curl, cmake, ninja, a C++ compiler and rustup; linux also needs libssl-dev.
# Everything it downloads is pinned and stays below the output directory.
set -euo pipefail

readonly COMMIT=70da552ec5133eff52b0a72e98499c67d87f649d
readonly REPOSITORY="${VW_NEXUS_REPOSITORY:-https://github.com/lemonade-sdk/lemonade-nexus.git}"
readonly RUST=1.89.0
readonly OPENSSL=openssl-3.5.9
readonly OPENSSL_SHA256=603f5602e2eef00d77fbd429d34dcd5822bb301757a1bc9cdb24c670f1eb859a
readonly MOBILE_VERSION=26.0

usage() { sed -n '2,10s/^# \{0,1\}//p' "$0" >&2; exit 2; }

[[ $# -ge 2 ]] || usage
platform="$1"
mkdir -p "$2"
output="$(cd "$2" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
work="$output/work"
source="$work/source"
options=()
if [[ "${3:-}" == --sanitize ]]; then
  options+=("-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer")
fi

checksum() { if command -v sha256sum >/dev/null; then sha256sum "$1"; else shasum -a 256 "$1"; fi; }

# fetch <url> <sha256> <file>
fetch() {
  [[ -f "$3" ]] || curl --fail --silent --show-error --location --output "$3" "$1"
  if [[ "$(checksum "$3")" != "$2 "* ]]; then
    rm -f "$3"
    echo "Wrong checksum: $1" >&2
    exit 1
  fi
}

get_source() {
  rm -rf "$source"
  git init --quiet "$source"
  git -C "$source" fetch --quiet --depth 1 "$REPOSITORY" "$COMMIT"
  git -C "$source" -c advice.detachedHead=false checkout --quiet FETCH_HEAD
  local patch
  for patch in "$here"/patches/*.patch; do
    git -C "$source" apply --index "$patch"
  done
}

# patch_crate <name>-<version>: gets a crate at the version that the SDK locks,
# and replaces it with a copy that knows visionOS.
patch_crate() {
  local crate="$1" name="${1%-*}" sha256
  sha256="$(grep -A3 "^name = \"$name\"$" "$source/crates/boringtun-ffi/Cargo.lock" |
            sed -n 's/^checksum = "\(.*\)"$/\1/p')"
  fetch "https://static.crates.io/crates/$name/$crate.crate" "$sha256" "$work/$crate.crate"
  rm -rf "${work:?}/$crate"
  tar -xzf "$work/$crate.crate" -C "$work"
  patch --quiet --directory "$work/$crate" --strip 1 < "$here/crates/$crate.patch"
  echo "$name = { path = \"$work/$crate\" }" >> "$source/.cargo/config.toml"
}

# prepare_mobile <system> <sdk> <openssl platform> <rust target>
prepare_mobile() {
  fetch "https://github.com/openssl/openssl/releases/download/$OPENSSL/$OPENSSL.tar.gz" \
    "$OPENSSL_SHA256" "$work/$OPENSSL.tar.gz"
  "$source/scripts/build-openssl-mobile.sh" "$3" "$work/$OPENSSL.tar.gz" \
    "$work/openssl" > "$work/openssl.log"

  options+=("-DCMAKE_SYSTEM_NAME=$1" "-DCMAKE_OSX_SYSROOT=$2" -DCMAKE_OSX_ARCHITECTURES=arm64
            "-DCMAKE_OSX_DEPLOYMENT_TARGET=$MOBILE_VERSION" "-DRust_CARGO_TARGET=$4"
            "-DLEMONADE_NEXUS_OPENSSL_ROOT=$work/openssl")
}

prepare_ios() {
  export RUSTUP_HOME="$work/rustup" IOS_DEPLOYMENT_TARGET="$MOBILE_VERSION"
  export IPHONEOS_DEPLOYMENT_TARGET="$MOBILE_VERSION"
  rustup --quiet toolchain install "$RUST" --profile minimal --target "$3" --no-self-update
  prepare_mobile iOS "$@"
}

# Rust builds its standard library for visionOS only from source.
prepare_visionos() {
  export RUSTUP_HOME="$work/rustup" RUSTC_BOOTSTRAP=1 XROS_DEPLOYMENT_TARGET="$MOBILE_VERSION"
  rustup --quiet toolchain install "$RUST" --profile minimal --component rust-src --no-self-update

  mkdir -p "$source/.cargo"
  printf '[unstable]\nbuild-std = ["std", "panic_unwind"]\n[patch.crates-io]\n' \
    > "$source/.cargo/config.toml"
  patch_crate nix-0.31.3
  patch_crate boringtun-0.7.1
  (cd "$source/crates/boringtun-ffi" &&
    cargo "+$RUST" update --quiet -p nix --precise 0.31.3 &&
    cargo "+$RUST" update --quiet -p boringtun --precise 0.7.1)
  prepare_mobile visionOS "$@"
}

build() {
  cmake -S "$source" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DLEMONADE_NEXUS_SDK_ONLY=ON -DBUILD_TESTING=OFF \
    -DBUILD_SDK_SHARED=OFF "-DRust_TOOLCHAIN=$RUST" "${options[@]}" > "$work/configure.log"
  cmake --build "$work/build" --target LemonadeNexusSDK
}

collect() {
  rm -rf "${output:?}/lib" "${output:?}/include"
  mkdir -p "$output/lib" "$output/include"
  local built="$work/build"
  cp "$built"/projects/LemonadeNexusSDK/*.a "$built"/liblemonade_*.a "$output/lib/"
  cp "$built/_deps/spdlog-build/libspdlog.a" "$built/_deps/sodium-build/libsodium.a" "$output/lib/"
  cp -R "$source/projects/LemonadeNexusSDK/include/LemonadeNexusSDK" \
    "$source/projects/LemonadeNexus/include/LemonadeNexus" "$output/include/"
  cp "$built/_deps/httplib-src/httplib.h" "$output/include/"
  cp -R "$(dirname "$(find "$built/_deps" -path '*include/nlohmann/json.hpp' | head -1)")" \
    "$output/include/"
  cp -R "$built/_deps/spdlog-src/include/spdlog" "$output/include/"
  cp -R "$built"/_deps/sodium-src/libsodium/src/libsodium/include/sodium{,.h} "$output/include/"
  # Headers mean something else without the definitions of the library.
  sed -n '/LemonadeNexusSDK.dir\/src\/LemonadeNexusClient.cpp.o:/,/DEFINES = /s/.*DEFINES = //p' \
    "$built/build.ninja" | sed 's/-D//g; s/ /;/g' > "$output/definitions.txt"
  # For the stand-in network of projects/VWNexusNet/tests.
  mkdir -p "$output/include/support"
  cp "$source"/tests/support/{tier1_chain,committee,localhost_cert}.hpp "$output/include/support/"
  # On Linux the system's OpenSSL is used, which its updates keep patched.
  local openssl
  openssl="$(sed -n 's/^OPENSSL_ROOT_DIR:[A-Z]*=//p' "$built/CMakeCache.txt")"
  if [[ "$platform" != linux ]]; then
    cp "$openssl"/lib/lib{ssl,crypto}.a "$output/lib/"
    cp -R "$openssl/include/openssl" "$output/include/"
  fi
}

mkdir -p "$work"
get_source
case "$platform" in
  macos|linux)
    # Rust would otherwise build for the newest system.
    [[ "$platform" == linux ]] || export MACOSX_DEPLOYMENT_TARGET=26.0
    rustup --quiet toolchain install "$RUST" --profile minimal --no-self-update ;;
  visionos)
    prepare_visionos xros visionos-arm64 aarch64-apple-visionos ;;
  visionos-simulator)
    prepare_visionos xrsimulator visionossimulator-arm64 aarch64-apple-visionos-sim ;;
  ios)
    prepare_ios iphoneos ios-arm64 aarch64-apple-ios ;;
  ios-simulator)
    prepare_ios iphonesimulator iossimulator-arm64 aarch64-apple-ios-sim ;;
  *) usage ;;
esac
build
collect
echo "Nexus SDK for $platform: $output"
