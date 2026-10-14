"""Extract the pinned CMake wheel into a fresh remote job tooling directory."""
import hashlib
import os
from pathlib import Path
import stat
import sys
import urllib.request
import zipfile

URL = 'https://files.pythonhosted.org/packages/7e/d5/664ea06d01864f25d6067f09fa218404e4d588edd5e495135ac91429fecb/cmake-4.4.4-py3-none-manylinux2014_x86_64.manylinux_2_17_x86_64.whl'
SHA256 = 'f773a0544c66370408f451acd487c2c643b0dfebb48c5d64f3638bc1bb820238'


def main():
    if not os.environ.get('NI_BUILD_REMOTE_JOB'):
        raise SystemExit('Remote whole-job execution required')
    destination = Path(sys.argv[1]).resolve()
    destination.relative_to(Path.cwd().resolve())
    destination.mkdir(exist_ok=False)
    archive = destination / 'cmake.whl'
    digest = hashlib.sha256()
    total = 0
    with urllib.request.urlopen(URL, timeout=120) as response, archive.open('xb') as output:
        while chunk := response.read(1024 * 1024):
            total += len(chunk)
            if total > 64 * 1024 * 1024:
                raise RuntimeError('CMake archive exceeds download bound')
            digest.update(chunk)
            output.write(chunk)
    if digest.hexdigest() != SHA256:
        raise RuntimeError('Pinned CMake archive checksum mismatch')
    with zipfile.ZipFile(archive) as wheel:
        members = wheel.infolist()
        if len(members) > 8192 or sum(m.file_size for m in members) > 256 * 1024 * 1024:
            raise RuntimeError('CMake archive exceeds extraction bounds')
        for member in members:
            relative = Path(member.filename)
            mode = member.external_attr >> 16
            if relative.is_absolute() or '..' in relative.parts or stat.S_ISLNK(mode):
                raise RuntimeError('Unsafe CMake archive member')
            target = destination / relative
            if member.is_dir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with wheel.open(member) as source, target.open('xb') as output:
                import shutil
                shutil.copyfileobj(source, output)
            target.chmod(0o755 if mode & 0o111 else 0o644)
    archive.unlink()


if __name__ == '__main__':
    main()
