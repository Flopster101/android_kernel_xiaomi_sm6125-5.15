#!/bin/bash
set -e

all_devs=("ginkgo")
ck_script="build/ckbuild.sh"

export WP=${WP:-$(realpath "${PWD}/../")}

if [[ -z "$1" ]]; then
    echo "ERROR: Please specify device or 'all' to build!"
    exit 1
fi

arg_target="$1"
shift
arg_opts="$*"

v_param=false
build_opts="$arg_opts"
if [[ "$arg_opts" == *v* ]]; then
    v_param=true
    build_opts="${arg_opts//v/}"
fi

c_param=false
if [[ "$arg_opts" == *c* ]]; then
    c_param=true
fi

k_param=false
if [[ "$build_opts" == *k* ]]; then
    k_param=true
fi

s_param=false
if [[ "$build_opts" == *s* ]]; then
    s_param=true
fi

f_param=false
if [[ "$build_opts" == *f* ]]; then
    f_param=true
fi

first_build_done=false

run_build() {
    local dev="$1"
    local current_opts="$2"
    local effective_opts="$current_opts"

    if $c_param && ! $first_build_done; then
        if [[ "$effective_opts" != *c* ]]; then
            effective_opts="${effective_opts}c"
        fi
    else
        effective_opts="${effective_opts//c/}"
    fi

    effective_opts="${effective_opts//v/}"

    echo -e "==> Building target: \"$dev\" with options: \"${effective_opts:-none}\"\n"
    if [[ -n "$effective_opts" ]]; then
        bash "$ck_script" "$dev" "$effective_opts"
    else
        bash "$ck_script" "$dev"
    fi

    first_build_done=true
}

devices_to_process=()
if [[ "$arg_target" == "all" ]]; then
    echo -e "\n==> Selecting all valid targets: \"${all_devs[*]}\""
    devices_to_process=("${all_devs[@]}")
else
    devices_to_process=("$arg_target")
fi

for device_name in "${devices_to_process[@]}"; do
    if $k_param; then
        ksu_opts="${build_opts//s/}"
        ksu_opts="${ksu_opts//f/}"
        run_build "$device_name" "$ksu_opts"
    fi

    if $s_param; then
        baka_opts="${build_opts//k/}"
        baka_opts="${baka_opts//f/}"
        run_build "$device_name" "$baka_opts"
    fi

    if $f_param; then
        fina_opts="${build_opts//k/}"
        fina_opts="${fina_opts//s/}"
        run_build "$device_name" "$fina_opts"
    fi

    if (! $k_param && ! $s_param && ! $f_param) || ($v_param && ($k_param || $s_param || $f_param)); then
        vanilla_opts="${build_opts//k/}"
        vanilla_opts="${vanilla_opts//s/}"
        vanilla_opts="${vanilla_opts//f/}"
        run_build "$device_name" "$vanilla_opts"
    fi
done

echo "All targets built."
