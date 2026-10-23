"""Pure, fail-closed validation of descriptive research claims.

Descriptions neither classify records nor participate in numerical demand. The
caller owns source loading; this module performs no filesystem writes or reads.
"""
import copy
import hashlib
import json
import re

SCOPE = 'descriptive_only_not_classification_or_demand'
KINDS = {'single_scene', 'documentary_aggregate', 'mode_dependent_surface', 'unknown'}
CO_PRESENCE = {'established', 'conditional', 'unknown'}
RELATIONS = {'displayed_information', 'direct_operation', 'destination',
             'conditional_information', 'conditional_direct_operation', 'control_labels'}
SHA256 = re.compile(r'^[0-9a-f]{64}$')


def _digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, ensure_ascii=False,
        separators=(',', ':'), allow_nan=False).encode('utf-8')).hexdigest()


def validate_annotations(document, catalog, source_loader):
    """Return {status, records, errors}; invalid registries expose no records.

    Catalogue record digests bind the entire current record, while non-null type
    hints bind the complete type definition. Hints are descriptive references,
    never replacements for the record's accepted placement or purpose review.
    """
    errors = []

    def error(path, message):
        errors.append(f'{path}: {message}')

    def shape(value, required, optional, path):
        if not isinstance(value, dict):
            error(path, 'expected object')
            return False
        if set(value) != set(required) | (set(value) & set(optional)):
            error(path, 'missing required or unsupported keys')
        return True

    def string(value, path):
        if not isinstance(value, str) or not value.strip():
            error(path, 'expected nonempty string')
            return False
        return True

    def strings(value, path, nonempty=False, unique=False):
        if not isinstance(value, list):
            error(path, 'expected array of strings')
            return False
        ok = all([string(v, f'{path}[{i}]') for i, v in enumerate(value)])
        if nonempty and not value:
            error(path, 'expected at least one value')
            ok = False
        if unique and ok and len(set(value)) != len(value):
            error(path, 'duplicate values')
            ok = False
        return ok

    def enumeration(value, choices, path):
        if not isinstance(value, str) or value not in choices:
            error(path, 'unsupported value')

    def digest_matches(value, expected, path):
        if not isinstance(value, str) or not SHA256.fullmatch(value) or value != expected:
            error(path, 'missing, malformed or stale SHA256 binding')

    def pair(value, path):
        if not shape(value, {'category_id', 'type_id'}, set(), path):
            return None
        if not string(value.get('category_id'), path+'.category_id') or not string(value.get('type_id'), path+'.type_id'):
            return None
        return value['category_id'], value['type_id']

    def safe_path(value, path):
        if not string(value, path):
            return False
        if '\\' in value or ':' in value or any(part in ('', '.', '..') for part in value.split('/')) or '\x00' in value:
            error(path, 'expected relative local path without traversal')
            return False
        return True

    def result():
        return {'status': 'invalid' if errors else 'valid',
                'records': [] if errors else copy.deepcopy(document['records']), 'errors': errors}

    if not shape(document, {'version', 'scope', 'records'}, set(), 'document'):
        return {'status': 'invalid', 'records': [], 'errors': errors}
    if type(document.get('version')) is not int or document['version'] != 1:
        error('document.version', 'expected integer 1')
    if document.get('scope') != SCOPE:
        error('document.scope', 'expected descriptive-only research scope')
    if not isinstance(document.get('records'), list):
        error('document.records', 'expected array')
        return {'status': 'invalid', 'records': [], 'errors': errors}
    try:
        if not isinstance(catalog['screens'], list) or not isinstance(catalog['categories'], list):
            raise ValueError('catalogue inventories must be arrays')
        category_ids = set()
        definitions = {}
        for category in catalog['categories']:
            category_id = category['id']
            if not isinstance(category_id, str) or not category_id.strip() or category_id in category_ids:
                raise ValueError('invalid or duplicate category')
            category_ids.add(category_id)
            if not isinstance(category['types'], list):
                raise ValueError('type inventory must be an array')
            for definition in category['types']:
                type_id = definition['id']
                if not isinstance(type_id, str) or not type_id.strip():
                    raise ValueError('invalid type identity')
                key = category_id, type_id
                if key in definitions:
                    raise ValueError('duplicate type identity')
                definitions[key] = definition
        screens = {(r['interface_id'], r['screen_id']): r for r in catalog['screens']}
        if len(screens) != len(catalog['screens']):
            raise ValueError('duplicate catalogue identities')
    except (KeyError, TypeError, ValueError):
        error('catalog', 'malformed or duplicate identity/type inventory')
        return result()
    seen_records = set()
    for index, record in enumerate(document['records']):
        path = f'records[{index}]'
        if not shape(record, {'interface_id', 'screen_id', 'catalog_record_sha256', 'baseline_pair',
                'representation', 'sources', 'claims', 'remaining_questions'}, set(), path):
            continue
        identity_ok = string(record.get('interface_id'), path+'.interface_id')
        identity_ok = string(record.get('screen_id'), path+'.screen_id') and identity_ok
        identity = (record.get('interface_id'), record.get('screen_id')) if identity_ok else None
        if identity is not None:
            if identity in seen_records:
                error(path, 'duplicate retained identity')
            seen_records.add(identity)
        screen = screens.get(identity)
        if screen is None:
            error(path, 'unknown retained identity')
        else:
            try:
                digest_matches(record.get('catalog_record_sha256'), _digest(screen), path+'.catalog_record_sha256')
            except (ValueError, TypeError):
                error(path, 'catalogue record is not finite JSON')
        baseline = pair(record.get('baseline_pair'), path+'.baseline_pair')
        if screen is not None and baseline != (screen.get('category_id'), screen.get('type_id')):
            error(path+'.baseline_pair', 'does not match current catalogue placement')
        representation = record.get('representation')
        if shape(representation, {'kind', 'co_presence', 'conditions'}, set(), path+'.representation'):
            enumeration(representation.get('kind'), KINDS, path+'.representation.kind')
            enumeration(representation.get('co_presence'), CO_PRESENCE, path+'.representation.co_presence')
            strings(representation.get('conditions'), path+'.representation.conditions')
        strings(record.get('remaining_questions'), path+'.remaining_questions')
        source_ids = set()
        source_paths = set()
        sources = record.get('sources')
        if not isinstance(sources, list):
            error(path+'.sources', 'expected array')
            sources = []
        for i, source in enumerate(sources):
            sp = f'{path}.sources[{i}]'
            if not shape(source, {'id', 'path', 'sha256', 'version', 'locator'}, set(), sp):
                continue
            if string(source.get('id'), sp+'.id'):
                if source['id'] in source_ids:
                    error(sp, 'duplicate source identity')
                source_ids.add(source['id'])
            string(source.get('version'), sp+'.version')
            string(source.get('locator'), sp+'.locator')
            valid_sha = isinstance(source.get('sha256'), str) and SHA256.fullmatch(source['sha256'])
            if not valid_sha:
                error(sp+'.sha256', 'expected lowercase SHA256')
            path_ok = safe_path(source.get('path'), sp+'.path')
            if path_ok:
                if source['path'] in source_paths:
                    error(sp+'.path', 'duplicate source path')
                source_paths.add(source['path'])
            if path_ok and valid_sha:
                try:
                    body = source_loader(source['path'])
                    if not isinstance(body, bytes):
                        raise TypeError('loader must return bytes')
                    digest_matches(source['sha256'], hashlib.sha256(body).hexdigest(), sp+'.sha256')
                except Exception:
                    error(sp+'.path', 'source unavailable or loader did not return bytes')
        claims = record.get('claims')
        if not isinstance(claims, list):
            error(path+'.claims', 'expected array')
            claims = []
        claim_ids = set()
        for i, claim in enumerate(claims):
            cp = f'{path}.claims[{i}]'
            if not shape(claim, {'id', 'text', 'relation', 'source_ids', 'scope'},
                    {'type_hint', 'type_definition_sha256'}, cp):
                continue
            if string(claim.get('id'), cp+'.id'):
                if claim['id'] in claim_ids:
                    error(cp, 'duplicate claim identity')
                claim_ids.add(claim['id'])
            string(claim.get('text'), cp+'.text')
            string(claim.get('scope'), cp+'.scope')
            enumeration(claim.get('relation'), RELATIONS, cp+'.relation')
            if strings(claim.get('source_ids'), cp+'.source_ids', nonempty=True, unique=True):
                if not set(claim['source_ids']) <= source_ids:
                    error(cp+'.source_ids', 'unknown source reference')
            if claim.get('type_hint') is None:
                if 'type_definition_sha256' in claim:
                    error(cp, 'definition digest requires a non-null type hint')
                continue
            hinted = pair(claim['type_hint'], cp+'.type_hint')
            definition = definitions.get(hinted)
            if definition is None:
                error(cp+'.type_hint', 'unknown current category/type pair')
                continue
            try:
                digest_matches(claim.get('type_definition_sha256'), _digest(definition), cp+'.type_definition_sha256')
            except (ValueError, TypeError):
                error(cp, 'type definition is not finite JSON')
    return result()
