#!/usr/bin/env bash

prepare_ak3() {
    local ak3_clone_ok=0 ak3_try

    AK3_MANAGED=0
    AK3_TEST=0

    if [ "$DO_ZIP" != "1" ]; then
        export AK3_MANAGED AK3_TEST
        return
    fi

    if [ -d "$AK3_DIR/.git" ]; then
        AK3_TEST=1
        log_info "Local AnyKernel3 directory found at $AK3_DIR, preserving it after packaging"
        export AK3_MANAGED AK3_TEST
        return
    fi

    if [ -e "$AK3_DIR" ]; then
        log_warn "AnyKernel3 path exists at $AK3_DIR but is not a git checkout, skipping ZIP packaging"
        DO_ZIP=0
        export AK3_MANAGED AK3_TEST
        return
    fi

    mkdir -p "$(dirname "$AK3_DIR")"

    for ak3_try in 1 2 3 4 5; do
        if git clone -q -b "$AK3_BRANCH" --depth=1 "$AK3_URL" "$AK3_DIR"; then
            ak3_clone_ok=1
            AK3_MANAGED=1
            break
        fi

        rm -rf "$AK3_DIR"
        if [ "$ak3_try" -lt 5 ]; then
            log_warn "AnyKernel3 clone failed (attempt $ak3_try/5), retrying in 1 second..."
            sleep 1
        fi
    done

    if [ "$ak3_clone_ok" != "1" ]; then
        log_err "Failed to clone AnyKernel3 after 5 attempts!"
        exit 1
    fi

    export AK3_MANAGED AK3_TEST
}

post_build() {
    if [ ! -f "$OUT_IMAGE" ] || [ ! -f "$OUT_DTBO" ] || [ ! -f "$OUT_DTB" ]; then
        echo -e "\n$(log_err "Kernel files not found! Compilation failed?")"
        exit 1
    fi

    if [ "$DO_ZIP" != "1" ]; then
        echo -e "\n$(log_info "Completed in $((SECONDS / 60)) minute(s) and $((SECONDS % 60)) second(s) !")"
        return
    fi

    echo -e "\n$(log_info "Kernel compiled successfully! Zipping up...")"

    cd "$AK3_DIR" || return 1
    git checkout "$AK3_BRANCH" &> /dev/null || true

    rm -f boot.img dtb dtb.img Image* zImage* dtbo*.img

    cp -f "$OUT_IMAGE" "$AK3_DIR/"
    cp -f "$OUT_DTBO" "$AK3_DIR/"
    cp -f "$OUT_DTB" "$AK3_DIR/dtb"

    rm -f "$ZIP_PATH"
    zip -r9 -q "$ZIP_PATH" . -x '*.git*' '.github*' README.md '*placeholder'
    cd "$KDIR" || return 1

    echo -e "\n$(log_info "Completed in $((SECONDS / 60)) minute(s) and $((SECONDS % 60)) second(s) !")"
    echo "Zip: $ZIP_PATH"
    echo ""
}

clean_tmp() {
    log_info "Cleaning after build..."
    rm -f "$OUT_DTBO"
    rm -rf "$DTBO_TMP"
}
