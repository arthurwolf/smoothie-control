# Sourced inside the image recipe’s fakeroot sessions.
: "${SOURCE_DATE_EPOCH:?Image build epoch must be set}"
export E2FSPROGS_FAKE_TIME="$SOURCE_DATE_EPOCH"
build_ext4() {
    local source=$1 output=$2 label=$3 size=$4 uuid=$5 hash_seed=$6
    local archive="$output.tar"
    # Tar preserves fakeroot ownership while omitting the staging tree's inode change times.
    tar --sort=name --format=posix --pax-option=delete=atime,delete=ctime \
        --mtime="@$SOURCE_DATE_EPOCH" --numeric-owner \
        -cf "$archive" -C "$source" .
    mkfs.ext4 -q -F -L "$label" -U "$uuid" -E "hash_seed=$hash_seed" \
        -d "$archive" "$output" "$size"
    rm -f -- "$archive"
}
