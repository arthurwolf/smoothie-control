"""Provision a mounted Smoothieware V2 card on an offline Linux computer."""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import secrets
import stat
import sys


MARKER = 'sc-installation-id.txt'


@contextmanager
def directory(path, parent=None):
    fd = os.open(path, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=parent)
    try:
        yield fd
    finally:
        os.close(fd)


def provision(card, expected_root):
    with directory(card) as root, directory('www', root) as web:
        if not os.path.samestat(expected_root, os.fstat(root)):
            raise OSError('Controller card changed before provisioning')
        config = os.stat('config.ini', dir_fd=root, follow_symlinks=False)
        device = os.fstat(root).st_dev
        if (not stat.S_ISREG(config.st_mode) or not config.st_size or
                config.st_dev != device or os.fstat(web).st_dev != device):
            raise ValueError('Check config.ini and www on the intended controller card')
        identifier = secrets.token_hex(16)
        payload = f'sc-installation-v1:{identifier}\n'.encode('ascii')
        # FAT has no hard links. Reserve the final name exclusively and never
        # unlink it on error. The panel refuses a partial or malformed marker.
        flags = os.O_CREAT | os.O_EXCL | os.O_WRONLY | os.O_NOFOLLOW
        fd = os.open(MARKER, flags, 0o644, dir_fd=web)
        with os.fdopen(fd, 'wb') as output:
            if output.write(payload) != len(payload):
                raise OSError('Incomplete marker write')
            output.flush()
            os.fsync(fd)
            created = os.fstat(fd)
        os.fsync(web)
        with directory(card) as current, directory('www', current) as actual:
            if not os.path.samestat(os.fstat(web), os.fstat(actual)):
                raise OSError('Controller card changed during provisioning')
            flags = os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK
            with os.fdopen(os.open(MARKER, flags, dir_fd=actual), 'rb') as saved:
                if (not os.path.samestat(created, os.fstat(saved.fileno())) or
                        saved.read(len(payload) + 1) != payload):
                    raise OSError('Controller card marker failed readback')
        return identifier


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--controller-card', type=Path, required=True,
                        help='Mount point of the physically identified V2 card containing config.ini and www')
    card = parser.parse_args().controller_card.absolute()
    try:
        expected_root = card.lstat()
        if card == Path('/') or card.is_symlink() or not card.is_mount():
            raise ValueError('Supply the controller card mount point')
        identifier = provision(card, expected_root)
    except (OSError, ValueError) as error:
        print(json.dumps(dict(type='error', message=str(error), path=str(card / 'www' / MARKER))))
        return 1
    print(json.dumps(dict(type='result', installation_id=identifier, path=str(card / 'www' / MARKER))))
    return 0


if __name__ == '__main__':
    sys.exit(main())
