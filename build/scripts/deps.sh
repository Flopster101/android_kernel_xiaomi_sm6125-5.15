#!/usr/bin/env bash

DEPS=( lz4 brotli flex bc cpio kmod zip binutils-aarch64-linux-gnu ccache aria2 python3 curl )

get_root_cmd() {
    if [ -f /etc/doas.conf ] && command -v "doas" &>/dev/null; then
        echo "doas"
    elif command -v "sudo" &>/dev/null; then
        echo "sudo"
    else
        log_err "neither doas nor sudo found."
        return 1
    fi
}

UBUNTU() {
    local CMDS=( lz4 brotli flex bc cpio kmod zip ccache aarch64-linux-gnu-ld aria2c python3 curl )
    local PKGS=( lz4 brotli flex bc cpio kmod zip ccache binutils-aarch64-linux-gnu aria2 python3 curl )
    local MISSING=()
    local ROOT

    for i in "${!CMDS[@]}"; do
        if ! command -v "${CMDS[i]}" >/dev/null 2>&1; then
            MISSING+=("${PKGS[i]}")
        fi
    done

    if [ ${#MISSING[@]} -gt 0 ]; then
        ROOT=$(get_root_cmd) || return 1
        $ROOT apt-get update -qq || true
        $ROOT apt-get install -y "${MISSING[@]}"
    fi
}

ARCH() {
    local PKGS=( lz4 brotli flex bc cpio kmod zip aarch64-linux-gnu-binutils ccache aria2 python curl )
    local MISSING
    local ROOT

    MISSING=$(pacman -T "${PKGS[@]}" 2>/dev/null || true)

    if [ -n "$MISSING" ]; then
        ROOT=$(get_root_cmd) || return 1
        $ROOT pacman -S --needed --noconfirm $MISSING
    fi
}

GENTOO() {
    local CMDS=( lz4 brotli flex bc cpio kmod ccache zip aria2c python3 curl )
    local PKGS=( app-arch/lz4 app-arch/brotli sys-devel/flex sys-devel/bc app-arch/cpio sys-apps/kmod dev-util/ccache app-arch/zip net-misc/aria2 dev-lang/python net-misc/curl )
    local MISSING=()
    local ROOT

    for i in "${!CMDS[@]}"; do
        if ! command -v "${CMDS[i]}" >/dev/null 2>&1; then
            MISSING+=("${PKGS[i]}")
        fi
    done

    if [ ${#MISSING[@]} -gt 0 ]; then
        ROOT=$(get_root_cmd) || return 1
        $ROOT emerge -nvq "${MISSING[@]}"
    fi
}

if [ -f /etc/os-release ]; then
    source "/etc/os-release"
fi
DISTRO_IDS="${ID:-} ${ID_LIKE:-}"

if echo "$DISTRO_IDS" | grep -Eq 'ubuntu|debian'; then
    UBUNTU
elif echo "$DISTRO_IDS" | grep -Eq 'arch'; then
    ARCH
elif echo "$DISTRO_IDS" | grep -Eq 'gentoo'; then
    GENTOO
else
    echo ""
    log_info "distro not supported, install manually: ${DEPS[*]}"
    echo ""
fi
