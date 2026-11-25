#!/usr/bin/env python3
"""Normalize reachable inode times in a newly assembled ext4 image."""

import argparse
import os
import re
import stat
import subprocess


def debugfs(image, commands, epoch, *, write=False):
    arguments = ["debugfs", "-f", "/dev/stdin", image]
    if write:
        arguments.insert(1, "-w")
    result = subprocess.run(
        arguments, input="\n".join(commands) + "\n", text=True, errors="surrogateescape",
        capture_output=True, check=True, env=dict(os.environ, LC_ALL="C", E2FSPROGS_FAKE_TIME=str(epoch)),
    )
    # debugfs can return zero even when one batch command fails.
    diagnostics = result.stderr.splitlines()
    if diagnostics and diagnostics[0].startswith("debugfs "):
        diagnostics.pop(0)
    if diagnostics:
        raise RuntimeError("\n".join(diagnostics))
    return result.stdout.split("\n")


def reachable_inodes(image, epoch):
    inodes = {2}
    pending = [2]
    while pending:
        commands = [f"ls -p <{inode}>" for inode in pending]
        pending = []
        for line in debugfs(image, commands, epoch):
            if not line or line.startswith("debugfs: ls -p <"):
                continue
            entry = re.fullmatch(r"/(\d+)/([0-7]+)/\d+/\d+/([^/]*)/\d*/", line)
            if not entry:
                raise RuntimeError(f"Unexpected debugfs directory entry: {line!r}")
            inode, mode, name = entry.groups()
            number = int(inode)
            if not number or name in {".", ".."} or number in inodes:
                continue
            inodes.add(number)
            if stat.S_ISDIR(int(mode, 8)):
                pending.append(number)
    return sorted(inodes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image")
    parser.add_argument("epoch", type=int)
    args = parser.parse_args()
    inodes = reachable_inodes(args.image, args.epoch)
    commands = [
        f"set_inode_field <{inode}> {field} {value}"
        for inode in inodes
        for clock in ("atime", "mtime", "ctime", "crtime")
        for field, value in ((clock, f"@{args.epoch}"), (clock + "_extra", "0"))
    ]
    debugfs(args.image, commands, args.epoch, write=True)


if __name__ == "__main__":
    main()
