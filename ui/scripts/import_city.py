"""Publish a checked City chapter without modifying prior feedback or releases."""
import argparse
import base64
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import struct

from bs4 import BeautifulSoup
from pymongo import MongoClient, UpdateOne


def parse_report(path):
    """Select the revised chapter and check every before/after pair before writing."""
    raw = path.read_bytes()
    release = hashlib.sha256(raw).hexdigest()
    chapter = BeautifulSoup(raw, 'lxml').select_one('details#chapter')
    rows = []
    for number, article in enumerate(chapter.select(':scope > main > article'), 1):
        if article['id'] != f'r{number}':
            raise ValueError(f'Unexpected article at {number}')
        story = [p.get_text().removeprefix(p.strong.get_text()).strip() for p in article.select('.story p')]
        if len(story) != 3 or not all(story):
            raise ValueError(f'Incomplete story at {number}')
        pairs = article.select(':scope > .pair')
        steps = article.select('.guide .pair')
        if len(pairs) != 2 or len(steps) not in (0, 3):
            raise ValueError(f'Invalid sizes or wizard at {number}')
        for index, pair in enumerate(pairs):
            images = pair.select('img')
            if len(images) != 2:
                raise ValueError(f'Incomplete comparison at {number}')
            width, height = (int(images[0][key]) for key in ('width', 'height'))
            assets = {}
            for key, image in [('current', images[0]), ('proposal', images[1])] + [
                    (f'step{n}', step.select('img')[index]) for n, step in enumerate(steps, 1)]:
                data = base64.b64decode(image['src'].removeprefix('data:image/png;base64,'), validate=True)
                if data[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', data[16:24]) != (width, height):
                    raise ValueError(f'Invalid {key} at {number}')
                assets[key] = data
            if assets['current'] == assets['proposal']:
                raise ValueError(f'No change at {number}')
            key = f'{number:03}-{width}x{height}'
            rows.append(dict(_id=f'{release}/{key}', release=release, key=key, number=number,
                             family=article['data-family'], machine=article['data-machine'],
                             title=article.h2.get_text(strip=True), story=story, width=width, height=height,
                             screen=article.select_one('details summary').get_text().split(' · ')[-1],
                             steps=len(steps), assets=assets))
    if len(set(r['key'] for r in rows)) != 400 or sorted(Counter(r['family'] for r in rows).values()) != [40]*10:
        raise ValueError('Expected 20 two-size proposals for each of ten interfaces')
    return release, rows


def main():
    """Commit the active pointer only after every immutable row is present."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report', type=Path)
    parser.add_argument('--publish', action='store_true')
    args = parser.parse_args()
    release, rows = parse_report(args.report)
    if args.publish:
        with MongoClient(os.getenv('REVIEW_MONGO_URI', 'mongodb://127.0.0.1:27017'), serverSelectionTimeoutMS=4000) as client:
            db = client[os.getenv('REVIEW_MONGO_DB', 'smoothie_control_review')]
            db.city_cases.bulk_write([UpdateOne({'_id': r['_id']}, {'$setOnInsert': r}, upsert=True) for r in rows])
            if db.city_cases.count_documents({'release': release}) != len(rows):
                raise ValueError('Incomplete City import')
            db.city_events.create_index('release')
            db.city_versions.update_one({'_id':'current'}, {'$set':{'release':release}}, upsert=True)
    print(json.dumps(dict(type='result', release=release, cases=len(rows), published=args.publish)))


if __name__ == '__main__':
    main()
