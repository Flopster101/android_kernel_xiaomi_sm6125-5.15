#!/usr/bin/env bash

dtbo_build() {
    echo -e "\n$(log_info "Building DTBO image...")"
    mkdir -p "$DTBO_TMP"

    if [ ! -f "$IN_DTBO" ]; then
        log_err "Missing DTBO source at $IN_DTBO"
        exit 1
    fi

    python3 "$MKDTBOIMG" create "$OUT_DTBO" \
        --custom0=0x00000000 \
        --custom1=0x00000000 \
        --page_size=4096 \
        "$IN_DTBO" || {
        log_err "Failed to build DTBO image!"
        exit 1
    }
}
