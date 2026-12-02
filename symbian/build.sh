#!/usr/bin/env bash
set -euo pipefail

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
toolchain_dir="$HOME/symbian-toolchain"
export TMPDIR="$toolchain_dir/tmp"
mkdir -p "$TMPDIR" "$toolchain_dir/ngage-sdk" "$toolchain_dir/build-tools/zlib"

fetch_release() {
    local url=$1 checksum=$2 destination=$3
    if [[ ! -f "$destination" ]]; then
        curl --fail --location --silent --show-error --retry 2 \
            --output "$destination.partial" "$url"
        mv -- "$destination.partial" "$destination"
    fi
    printf '%s  %s\n' "$checksum" "$destination" | sha256sum --check
}

sdk_dir="$toolchain_dir/ngage-sdk"
export NGAGESDK="$sdk_dir/v2.0.4"
if [[ ! -f "$NGAGESDK/VERSION" ]]; then
    archive="$sdk_dir/ngagesdk-linux-x64.tar.xz"
    fetch_release \
        "https://github.com/ngagesdk/ngage-toolchain/releases/download/v2.0.4/ngagesdk-linux-x64.tar.xz" \
        620f1b6d202617c3ab5f621d77eff986bb29c2cbc33ea9bdbc383865563aa14c "$archive"
    staging_dir=$(mktemp -d "$sdk_dir/unpack.XXXXXXXX")
    trap 'rm -rf -- "$staging_dir"' EXIT
    tar -xJf "$archive" -C "$staging_dir"
    mv -T -- "$staging_dir/ngagesdk-linux-x64" "$NGAGESDK"
    rmdir -- "$staging_dir"
    trap - EXIT
fi

host_tools="$toolchain_dir/build-tools/venv"
if [[ ! -x "$host_tools/bin/cmake" || ! -x "$host_tools/bin/ninja" ]]; then
    python3 -m venv "$host_tools"
    "$host_tools/bin/python" -m pip --disable-pip-version-check install \
        cmake==3.31.6 ninja==1.11.1.4
fi

gnupoc_dir="$toolchain_dir/gnupoc-package"
gnupoc_rev=d3ddaf58c734ad3ab34dc60a012f9d4768a9ed3e
if [[ ! -d "$gnupoc_dir/.git" ]]; then
    git init -q "$gnupoc_dir"
fi
if ! git -C "$gnupoc_dir" rev-parse --verify HEAD >/dev/null 2>&1; then
    git -C "$gnupoc_dir" fetch --depth 1 https://github.com/mstorsjo/gnupoc-package.git "$gnupoc_rev"
    git -C "$gnupoc_dir" checkout -q --detach FETCH_HEAD
fi
if [[ "$(git -C "$gnupoc_dir" rev-parse HEAD)" != "$gnupoc_rev" ]]; then
    printf 'Expected GnuPoc revision %s in %s\n' "$gnupoc_rev" "$gnupoc_dir" >&2
    exit 1
fi

zlib_dir="$toolchain_dir/build-tools/zlib"
if [[ ! -f "$zlib_dir/usr/include/zlib.h" ]]; then
    fetch_release \
        "https://archive.ubuntu.com/ubuntu/pool/main/z/zlib/zlib1g-dev_1.3.dfsg-3.1ubuntu2_amd64.deb" \
        7360405fbf49e35dca2f7a4ebeac7d4fe5fe3b2db99adac70e11e104f53b2642 "$zlib_dir/noble-dev.deb"
    dpkg-deb -x "$zlib_dir/noble-dev.deb" "$zlib_dir"
fi

packager_dir="$gnupoc_dir/tools/makesis-2.0.0/src"
resource_dir="$gnupoc_dir/tools/rcomp-7.0.1/src"
CPLUS_INCLUDE_PATH="$zlib_dir/usr/include:$zlib_dir/usr/include/x86_64-linux-gnu" \
    LIBRARY_PATH="$zlib_dir/usr/lib/x86_64-linux-gnu" make -C "$packager_dir"
make -C "$resource_dir"

build_dir="$repo_dir/build"
"$host_tools/bin/cmake" -S "$repo_dir" -B "$build_dir" -G Ninja \
    -DCMAKE_MAKE_PROGRAM="$host_tools/bin/ninja" \
    -DCMAKE_TOOLCHAIN_FILE="$NGAGESDK/cmake/ngage-toolchain.cmake" \
    -DMAKESIS="$packager_dir/makesis" -DRCOMP="$resource_dir/rcomp"
"$host_tools/bin/cmake" --build "$build_dir"
printf 'Installer written to %s\n' "$build_dir/pogoda.sis"
