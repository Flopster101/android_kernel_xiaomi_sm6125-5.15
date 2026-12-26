#!/bin/bash
#
# Build script for FloppyKernel (ginkgo).
# Based on build script for Quicksilver, by Ghostrider.
# Copyright (C) 2020-2021 Adithya R. (original version)
# Copyright (C) 2022-2026 Flopster101 (rewrite)
#
# Additional credits:
# * Gabriel2392: Logic previously used for module packaging.
# * ExtremeXT: Logic for generating modules.load on the fly.
#

set -e

source "$(pwd)/build/lib/log.sh"
SCRIPTS_DIR="build/scripts"
source "$SCRIPTS_DIR/upload.sh"

if [ "$1" = "upload" ]; then
    if [ "$#" -ne 2 ]; then
        log_err "Usage: $0 upload <build.zip>"
        exit 2
    fi
    telegram_upload "$2"
    exit $?
fi

if [[ -z "$1" ]]; then
    echo -e "\n$(log_err "Please specify device to build!")\n"
    exit 1
fi

TARGET_DEVICE="$1"
shift

case "$TARGET_DEVICE" in
    ginkgo)
        DEFAULT_DEFCONFIG="trinket_defconfig"
        DEVICE_FRAGMENT=""
        AK3_BRANCH="${AK3_BRANCH:-floppy-refresh}"
        DEVICE="Redmi Note 8/8T"
        CODENAME="ginkgo"
        ;;
    *)
        echo -e "\n$(log_err "Unknown device: $TARGET_DEVICE (supported: ginkgo)")\n"
        exit 1
        ;;
esac

if [ ! -f "arch/arm64/configs/$DEFAULT_DEFCONFIG" ]; then
    echo -e "\n$(log_err "Defconfig not found for $TARGET_DEVICE: $DEFAULT_DEFCONFIG")\n"
    exit 1
fi

WP="${WP:-$(realpath "$PWD/../")}"

if [[ -z "$WP" ]]; then
    echo -e "\n$(log_err "Please set the WP env var.")\n"
    exit 1
fi

if [[ ! -d drivers ]]; then
    echo -e "\n$(log_err "Please execute from top-level kernel tree")\n"
    exit 1
fi

KERNEL_URL="${KERNEL_URL:-https://github.com/Flopster101/android_kernel_xiaomi_sm6125-5.15}"
AK3_URL="${AK3_URL:-https://github.com/Flopster101/AnyKernel3}"
AK3_DIR="${AK3_DIR:-$WP/AnyKernel3}"
SECONDS=0
DATE="$(date '+%Y%m%d-%H%M')"
BUILD_HOST="$USER@$(hostname)"

KDIR="$(readlink -f .)"
OUTDIR="$KDIR/out"
DTBO_TMP="$OUTDIR/dtbotmp"
OUT_IMAGE="$OUTDIR/arch/arm64/boot/Image.gz"
OUT_DTB="$OUTDIR/arch/arm64/boot/dts/vendor/qcom/ginkgo.dtb"
IN_DTBO="$OUTDIR/arch/arm64/boot/dts/vendor/qcom/ginkgo-overlay.dtbo"
OUT_DTBO="$DTBO_TMP/dtbo.img"
MKDTBOIMG="$KDIR/build/dtb/mkdtboimg.py"

FK_VER="${FK_VER:-v3.0b}"

USE_CCACHE="${USE_CCACHE:-1}"
DO_ZIP="${DO_ZIP:-1}"
DROIDSPACES="${DROIDSPACES:-1}"

DO_KSU=0
DO_BAKA=0
DO_FINASU=0
DO_CLEAN=0
DO_MENUCONFIG=0
IS_RELEASE=0
DO_TG=0
DO_BASHUP=0
DO_REGEN=0
DO_FLTO=0
DO_QUIET=0

for arg in "$@"; do
    if [[ "$arg" == *m* ]]; then
        log_info "menuconfig argument passed, kernel configuration menu will be shown"
        DO_MENUCONFIG=1
    fi
    if [[ "$arg" == *k* ]]; then
        log_info "KernelSU-Next argument passed, a KernelSU-Next build will be made"
        DO_KSU=1
    fi
    if [[ "$arg" == *s* ]]; then
        log_info "BakaSU argument passed, a BakaSU build will be made"
        DO_BAKA=1
    fi
    if [[ "$arg" == *f* ]]; then
        log_info "FinaSU argument passed, a FinaSU build will be made"
        DO_FINASU=1
    fi
    if [[ "$arg" == *c* ]]; then
        log_info "clean argument passed, output directory will be wiped"
        DO_CLEAN=1
    fi
    if [[ "$arg" == *R* ]]; then
        log_info "Release argument passed, build marked as release"
        IS_RELEASE=1
    fi
    if [[ "$arg" == *t* ]]; then
        log_info "Telegram argument passed, build will be uploaded to Telegram"
        DO_TG=1
    fi
    if [[ "$arg" == *b* ]]; then
        log_info "bashupload.com argument passed, build will be uploaded to bashupload.com"
        DO_BASHUP=1
    fi
    if [[ "$arg" == *r* ]]; then
        log_info "config regeneration mode"
        DO_REGEN=1
    fi
    if [[ "$arg" == *l* ]]; then
        log_info "Full-LTO argument passed"
        log_warn "Full-LTO is VERY resource heavy and may take a long time to compile"
        DO_FLTO=1
    fi
    if [[ "$arg" == *q* ]]; then
        log_info "Quiet argument passed"
        log_warn "Only errors and warnings will be shown"
        DO_QUIET=1
    fi
done

SU_COUNT=0
[ "$DO_KSU" = "1" ] && SU_COUNT=$((SU_COUNT + 1))
[ "$DO_BAKA" = "1" ] && SU_COUNT=$((SU_COUNT + 1))
[ "$DO_FINASU" = "1" ] && SU_COUNT=$((SU_COUNT + 1))
if [ "$SU_COUNT" -gt 1 ]; then
    log_err "Multiple SU variants are mutually exclusive. Please select only one."
    exit 1
fi

DEFCONFIG="$DEFAULT_DEFCONFIG"
if [ "$IS_RELEASE" = "1" ]; then
    BUILD_TYPE="Release"
else
    BUILD_TYPE="Testing"
fi

LINUX_VER=$(make kernelversion 2>/dev/null || echo "unknown")

if [ "$DO_KSU" = "1" ]; then
    FK_TYPE="KSUNext"
    FK_TYPE_SHORT="KN"
elif [ "$DO_BAKA" = "1" ]; then
    FK_TYPE="BakaSU"
    FK_TYPE_SHORT="BK"
elif [ "$DO_FINASU" = "1" ]; then
    FK_TYPE="FinaSU"
    FK_TYPE_SHORT="FS"
else
    FK_TYPE="Vanilla"
    FK_TYPE_SHORT="V"
fi

ZIP_PATH="$KDIR/build/Floppy_$FK_VER-$FK_TYPE-$CODENAME-$DATE.zip"

echo -e "\n$(log_info "Build info:")
- Device: $DEVICE ($CODENAME)
- Addons: $FK_TYPE
- FloppyKernel version: $FK_VER
- Linux version: $LINUX_VER
- Defconfig: $DEFCONFIG
- Build date: $DATE
- Build type: $BUILD_TYPE
- Package ZIP: $([ "$DO_ZIP" -eq 1 ] && echo "Yes" || echo "No")
- Clean build: $([ "$DO_CLEAN" -eq 1 ] && echo "Yes" || echo "No")
"

source "$SCRIPTS_DIR/deps.sh"
source "$SCRIPTS_DIR/tc.sh"
source "$SCRIPTS_DIR/build.sh"
source "$SCRIPTS_DIR/images.sh"
source "$SCRIPTS_DIR/post.sh"

cleanup() {
    if [ "${AK3_MANAGED:-0}" = "1" ]; then
        rm -rf "$AK3_DIR"
    fi
}

trap cleanup EXIT

prep_build() {
    if [ "$USE_CCACHE" = "1" ]; then
        if command -v ccache >/dev/null 2>&1; then
            log_info "Using ccache"
        else
            log_warn "ccache not found, building without ccache"
        fi
    fi

    echo -e "$(log_info "Compiler: $KBUILD_COMPILER_STRING")\n"
}

clean() {
    local target rc

    for target in clean mrproper; do
        log_info "Running make $target"
        if make O="$OUTDIR" ARCH=arm64 LLVM=1 LLVM_IAS=1 "$target"; then
            continue
        else
            rc=$?
            log_err "make $target failed with status $rc -- aborting build"
            exit "$rc"
        fi
    done

    rm -rf -- "$DTBO_TMP"
}

if [ "$DO_CLEAN" = "1" ]; then
    clean
fi

prep_build
build
dtbo_build
prepare_ak3
post_build
clean_tmp

upload

unset AC_DIR AC_R510928_DIR PC_DIR LZ_DIR SL_DIR GC_DIR ZC_DIR RV_DIR CUST_DIR KBUILD_COMPILER_STRING
