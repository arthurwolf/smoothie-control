"""Build the ESP32-S3 console page once, in HTTP deflate (zlib) format."""
import argparse
import json
from pathlib import Path
import zlib

from embed_demo import publish_header, write_array


def generate(source: Path, output: Path):
    html = source.read_bytes()
    if not html or len(html) > 256 * 1024:
        raise ValueError("Console HTML exceeds the uncompressed response budget or is empty")
    body = zlib.compress(html, 9)
    with publish_header(output) as target:
        target.write('#pragma once\n#include <cstdint>\n#include <cstddef>\n')
        target.write('namespace smoothie_control::platform {\n')
        target.write(f'static constexpr size_t console_html_size = {len(html)};\n')
        write_array(target, 'console_deflate', body)
        target.write('}\n')
    return len(html), len(body)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    size, stored = generate(args.source, args.output)
    print(json.dumps(dict(type='result', operation='embed_console', bytes=size, stored=stored, output=str(args.output))))
