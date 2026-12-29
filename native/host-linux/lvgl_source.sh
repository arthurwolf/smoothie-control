#!/usr/bin/env bash
# Called from a dispatcher-owned job with a private, marked work directory.
prepare_linux_lvgl() {
    local work=$1 revision=7f07a129e8d77f4984fff8e623fd5be18ff42e74
    local digest=8a5e30223fd5b08cdeccb060f45b37a29868d6b1fdfc5bdbdf0dd89aaefb5a0e
    [[ -n ${NI_BUILD_REMOTE_JOB:-} && -f "$work/.scratch-reaper" &&
       ! -e "$work/lvgl.tar.gz" && ! -e "$work/lvgl-$revision" ]] || return 64
    curl -fsSL --retry 5 --retry-all-errors --retry-delay 3 -m 300 \
        "https://codeload.github.com/lvgl/lvgl/tar.gz/$revision" -o "$work/lvgl.tar.gz" || return 65
    printf '%s  %s\n' "$digest" "$work/lvgl.tar.gz" | sha256sum -c - || return 65
    tar -xzf "$work/lvgl.tar.gz" -C "$work" || return 65
    test -f "$work/lvgl-$revision/src/libs/tjpgd/tjpgd.c" || return 65
    export SC_LVGL_SOURCE_DIR="$work/lvgl-$revision"
}
