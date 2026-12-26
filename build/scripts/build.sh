#!/usr/bin/env bash

run_make() {
    local echo_out=0 rc

    if [ "$1" = "-v" ]; then
        echo_out=1
        shift
    fi

    set +e
    if [ "$echo_out" = "1" ]; then
        make "$@" 2>&1 | tee -a log.txt
    else
        make "$@" 2>&1 | tee -a log.txt > /dev/null
    fi
    rc=${PIPESTATUS[0]}
    set -e
    if [ "$rc" -ne 0 ]; then
        echo -e "\n$(log_err "make failed with status $rc -- aborting before packaging")\n"
        exit 1
    fi
}

check_build_log() {
    local hits

    hits=$(grep -nE "^(ERROR:|.*modpost: .*undefined!|Error [0-9]+$)" log.txt | head -5 || true)
    if [ -n "$hits" ]; then
        echo -e "\n$(log_err "Build log reports errors -- aborting before packaging")\n"
        echo "$hits"
        exit 1
    fi
}

check_links() {
    local rel

    for rel in \
        sm6125-modules \
        arch/arm64/boot/dts/vendor/qcom \
        techpack/display \
        techpack/audio \
        techpack/bt \
        techpack/graphics \
        techpack/securemsm \
        techpack/wlan \
        techpack/dataipa/drivers/platform/msm/gsi \
        techpack/dataipa/drivers/platform/msm/ipa \
        drivers/net/ethernet/qualcomm/rmnet_vendor/src; do
        if [ ! -e "$KDIR/$rel" ]; then
            log_err "Required link does not resolve: $rel"
            log_info "Ensure ../sm6125-modules and ../sm6125-devicetrees point to valid trees."
            exit 1
        fi
    done
}

build() {
    local cc_cmd="clang"
    local merge_frags=()

    rm -f log.txt
    mkdir -p "$OUTDIR"

    check_links

    if [ "$USE_CCACHE" = "1" ] && command -v ccache >/dev/null 2>&1; then
        cc_cmd="ccache clang"
    fi

    export LLVM=1
    export LLVM_IAS=1
    export ARCH=arm64
    export CROSS_COMPILE="${CROSS_COMPILE:-$CCARM64_PREFIX}"
    export CLANG_TRIPLE="${CLANG_TRIPLE:-$CCARM64_PREFIX}"
    export LD=ld.lld
    export AR=llvm-ar
    export NM=llvm-nm
    export OBJCOPY=llvm-objcopy
    export OBJDUMP=llvm-objdump
    export STRIP=llvm-strip
    export READELF=llvm-readelf
    export HOSTCC="$cc_cmd"
    export HOSTCXX="${HOSTCXX:-clang++}"
    export HOSTLD=ld.lld
    export HOSTAR=llvm-ar

    if [ "$DO_REGEN" = "1" ]; then
        if [ "$SU_COUNT" -gt 0 ]; then
            log_err "Can't regenerate with an SU variant argument"
            exit 1
        fi
    fi

    if [ "$DO_QUIET" = "1" ]; then
        run_make O="$OUTDIR" ARCH=arm64 "$DEFCONFIG"
    else
        run_make -v O="$OUTDIR" ARCH=arm64 "$DEFCONFIG"
    fi

    if [ "$DO_REGEN" != "1" ] && [ -n "${DEVICE_FRAGMENT:-}" ]; then
        if [ -f "arch/arm64/configs/$DEVICE_FRAGMENT" ]; then
            merge_frags+=("arch/arm64/configs/$DEVICE_FRAGMENT")
        else
            log_warn "Config fragment not found: arch/arm64/configs/$DEVICE_FRAGMENT"
        fi
    fi

    if [ "$DO_KSU" = "1" ]; then
        if [ ! -f "arch/arm64/configs/ksunext.config" ]; then
            log_err "Missing arch/arm64/configs/ksunext.config"
            exit 1
        fi
        merge_frags+=("arch/arm64/configs/ksunext.config")
    fi
    if [ "$DO_BAKA" = "1" ]; then
        if [ ! -f "arch/arm64/configs/bakasu.config" ]; then
            log_err "Missing arch/arm64/configs/bakasu.config"
            exit 1
        fi
        merge_frags+=("arch/arm64/configs/bakasu.config")
    fi
    if [ "$DO_FINASU" = "1" ]; then
        if [ ! -f "arch/arm64/configs/finasu.config" ]; then
            log_err "Missing arch/arm64/configs/finasu.config"
            exit 1
        fi
        merge_frags+=("arch/arm64/configs/finasu.config")
    fi
    if [ "$DROIDSPACES" = "1" ] && [ "$DO_REGEN" != "1" ] && [ -f "arch/arm64/configs/droidspaces.config" ]; then
        merge_frags+=("arch/arm64/configs/droidspaces.config")
    fi

    if [ "${#merge_frags[@]}" -gt 0 ]; then
        log_info "Merging fragments: ${merge_frags[*]}"
        set +e
        "$KDIR/scripts/kconfig/merge_config.sh" -m -O "$OUTDIR" \
            "$OUTDIR/.config" "${merge_frags[@]}" 2>&1 | tee -a log.txt
        local merge_rc=${PIPESTATUS[0]}
        set -e
        if [ "$merge_rc" -ne 0 ]; then
            log_err "merge_config.sh failed with status $merge_rc"
            exit 1
        fi
    fi

    scripts/config --file "$OUTDIR/.config" --disable WERROR

    if [ "$DO_QUIET" = "1" ]; then
        run_make O="$OUTDIR" ARCH=arm64 olddefconfig
    else
        run_make -v O="$OUTDIR" ARCH=arm64 olddefconfig
    fi

    check_build_log

    if [ "$DO_REGEN" = "1" ]; then
        cp -f "$OUTDIR/.config" "arch/arm64/configs/$DEFCONFIG"
        log_info "Configuration regenerated. Check the changes!"
        exit 0
    fi

    if grep -q '^CONFIG_.*=m$' "$OUTDIR/.config"; then
        log_err "Modules remain in final config; monolithic build requires =y everywhere"
        grep '^CONFIG_.*=m$' "$OUTDIR/.config" | head >&2
        exit 1
    fi

    rm -f "$OUTDIR/arch/arm64/boot/Image"*
    rm -f "$OUTDIR/arch/arm64/boot/dtbo"*

    if [ "$DO_MENUCONFIG" = "1" ]; then
        make O="$OUTDIR" ARCH=arm64 CC="$cc_cmd" menuconfig
    fi

    if [ "$IS_RELEASE" = "1" ]; then
        VERSION_STR="-Floppy-$FK_VER-$FK_TYPE_SHORT-release"
        scripts/config --file "$OUTDIR/.config" --disable LOCALVERSION_AUTO
        scripts/config --file "$OUTDIR/.config" --disable MODULE_SCMVERSION
    else
        VERSION_STR="-Floppy-$FK_VER-$FK_TYPE_SHORT"
        scripts/config --file "$OUTDIR/.config" --enable LOCALVERSION_AUTO
        scripts/config --file "$OUTDIR/.config" --enable MODULE_SCMVERSION
    fi

    scripts/config --file "$OUTDIR/.config" --set-str LOCALVERSION "$VERSION_STR"

    if [ "$DO_FLTO" = "1" ]; then
        scripts/config --file "$OUTDIR/.config" --enable CONFIG_LTO_CLANG_FULL
        scripts/config --file "$OUTDIR/.config" --disable CONFIG_LTO_CLANG_THIN
    fi

    echo -e "\n$(log_info "Starting compilation...")\n"

    if [ "$DO_QUIET" = "1" ]; then
        run_make -j"$(nproc --all)" O="$OUTDIR" ARCH=arm64 \
            CC="$cc_cmd" HOSTCC="$cc_cmd" \
            Image.gz dtbs
    else
        run_make -v -j"$(nproc --all)" O="$OUTDIR" ARCH=arm64 \
            CC="$cc_cmd" HOSTCC="$cc_cmd" \
            Image.gz dtbs
    fi

    check_build_log
}
