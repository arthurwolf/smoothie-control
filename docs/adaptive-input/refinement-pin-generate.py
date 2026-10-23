#!/usr/bin/env python3
"""Rebuild qualified Prime2660 GPIO routes from owned netlist and pin-YAML snapshots.

No network, firmware or board I/O. Rerun with Python 3 + PyYAML. The XML is
an unmodified `kicad-cli sch export netlist --format kicadxml` export; connector
geometry is a source-hash-checked PCB snapshot. Deliberate component/channel
traces below do not treat arbitrary resistor networks as electrical continuity.
"""
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import yaml

ROOT = Path(__file__).resolve().parent
PREFIX = 'refinement-pin-'

def read_json(name):
    return json.loads((ROOT / (PREFIX + name)).read_text())

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

geometry = read_json('source-geometry.json')
netlist = ET.parse(ROOT / (PREFIX + 'source-netlist.xml')).getroot()
fixture = yaml.safe_load((ROOT / (PREFIX + 'source-fixture.yaml')).read_text())
nets = {net.get('name'): [dict(node.attrib) for node in net.findall('node')]
        for net in netlist.findall('./nets/net')}
node_net = {(node['ref'], node['pin']): name for name, nodes in nets.items() for node in nodes}
gpio_pattern = re.compile(r'P[A-K](?:[0-9]|1[0-5])\Z')
rail_pattern = re.compile(r'^(?:GND|/(?:3V3|5V|VMOT|VFET)(?:_|$)|/mosfets/(?:VFET|GND_FET)$)')

# Firmware reserved set is a qualified source snapshot inherited with geometry.
# Debug pins also remain informational, so the picker cannot silently claim them.
reserved = set(geometry['reserved']) | {'PA13', 'PA14', 'PA15', 'PB3'}
pins = {}
for net, nodes in nets.items():
    for node in nodes:
        gpio = node.get('pinfunction', '')
        if node['ref'] != 'U2' or not gpio_pattern.fullmatch(gpio):
            continue
        supplemental = fixture['pins'].get(gpio, {})
        pins[gpio] = {'gpio': gpio, 'net': net, 'bga': node['pin'],
                      'reserved': gpio in reserved or bool(rail_pattern.match(net)),
                      'fixture_assignment': supplemental.get('assignment'),
                      'assignment': supplemental.get('assignment'),
                      'fixture_description': supplemental.get('description'),
                      'fixture_functions': supplemental.get('pin_functions', []),
                      'fixture_modifiers': supplemental.get('supported_modifiers', []),
                      'fixture_config_examples': supplemental.get('config_examples', []),
                      'fixture_electrical': supplemental.get('electrical_characteristics', {}),
                      'metadata_status': 'Documentation test fixture: supplementary, not board-revision verified'}

def mcu_gpio(net):
    found = [node.get('pinfunction') for node in nets[net]
             if node['ref'] == 'U2' and gpio_pattern.fullmatch(node.get('pinfunction', ''))]
    return found[0] if len(found) == 1 and not rail_pattern.match(net) else None

def node(ref, pin):
    return node_net[(ref, str(pin))]

def signal(net, label, contact, path, kind='direct'):
    gpio = mcu_gpio(net)
    assert gpio, ('Missing unique MCU pin', net, label)
    return {'gpio': gpio, 'net': net, 'name': label, 'contact': contact, 'path': path,
            'kind': kind, 'selectable': not pins[gpio]['reserved']}

names = {
 'J1':'USB device', 'J2':'USB host', 'J3':'MicroSD card', 'J4':'Ethernet',
 'J5':'Motor 1 coils', 'J6':'Motor 2 coils', 'J7':'Motor 3 coils', 'J8':'Motor 4 coils',
 'J9':'Motor power input 1', 'J10':'Motor power input 2',
 'J11':'MOSFET power input 1', 'J12':'MOSFET power input 2',
 'J13':'Heated bed output 1', 'J14':'Heated bed output 2', 'J15':'3.3 V auxiliary power',
 'J16':'MOSFET power input 3', 'J17':'Small MOSFET 1 · hotend A',
 'J18':'Small MOSFET 2 · hotend B', 'J19':'Small MOSFET 3 · fan A',
 'J20':'Small MOSFET 4 · fan B', 'J21':'Thermistor 1', 'J22':'Thermistor 2',
 'J23':'Thermistor 3', 'J24':'X endstop · minimum', 'J25':'X endstop · maximum',
 'J26':'Y endstop · minimum', 'J27':'Y endstop · maximum',
 'J28':'Z endstop · minimum', 'J29':'Z endstop · maximum',
 'J30':'Debug UART', 'J31':'Probe input', 'J41':'SWD debug',
 'J42':'5 V power input', 'J43':'5 V power output', 'J44':'SSR output 1', 'J45':'SSR output 2'}
for index, letter in enumerate('ABCDEFGHI', 32):
    # Numbers are UI ordering; the board silkscreen identity is G_A ... G_I.
    names['J'+str(index)] = f'Gadgeteer {index-31} · {letter}'

connectors = []
for old in geometry['connectors']:
    connector = {key: old[key] for key in ['ref', 'x', 'y', 'angle', 'pads', 'region']}
    connector.update(name=names[old['ref']], signals=[], source='refinement-pin-source-netlist.xml')
    for pad in connector['pads']:
        gpio = mcu_gpio(pad['net']) if pad['net'] in nets else None
        if gpio:
            connector['signals'].append(signal(pad['net'], pad['net'].lstrip('/'), pad['number'],
                [f"{old['ref']} contact {pad['number']}", f"net {pad['net']}", f"U2 {gpio}"]))
    connectors.append(connector)
by_ref = {connector['ref']: connector for connector in connectors}

# Exact input channel routes from inputs.kicad_sch: contact 3 -> series R ->
# corresponding 74LCX07 U15 channel -> MCU net. These are buffered logical
# mappings, never assertions that the terminal and MCU share an electrical net.
for ref, resistor, input_pin, output_pin in [('J24','R43',1,2), ('J25','R44',3,4),
    ('J26','R45',5,6), ('J27','R40',9,8), ('J28','R41',11,10), ('J29','R42',13,12)]:
    assert node(ref,3) == node(resistor,2)
    assert node(resistor,1) == node('U15',input_pin)
    gpio_net = node('U15',output_pin)
    by_ref[ref]['signals'].append(signal(gpio_net, by_ref[ref]['name'], '3',
        [f'{ref} contact 3', f'{resistor} 2 → 1', f'U15 input {input_pin} → output {output_pin}',
         'net '+gpio_net], 'buffered-input'))

# UART series resistors: preserve both connector contact and MCU signal identity.
for ref, contact, resistor in [('J30',2,'R51'),('J30',3,'R52'),
    ('J33',4,'R74'),('J33',5,'R75'),('J35',4,'R72'),('J35',5,'R73')]:
    assert node(ref,contact) == node(resistor,2)
    by_ref[ref]['signals'].append(signal(node(resistor,1), node(resistor,1).lstrip('/'), str(contact),
        [f'{ref} contact {contact}', f'{resistor} 2 → 1', 'net '+node(resistor,1)], 'series-signal'))

# MOSFET controls use their gate and a 74HCT541 U9 channel. A control GPIO
# is deliberately not labelled as a selectable power terminal contact.
for ref, transistor, y_pin, a_pin in [('J13','Q17',18,2),('J14','Q18',18,2),
    ('J17','Q19',17,3),('J18','Q20',16,4),('J19','Q21',15,5),('J20','Q22',14,6),
    ('J44','Q23',13,7),('J45','Q24',12,8)]:
    gate = 1 if ref in ['J44','J45'] else 4
    assert node(transistor,gate) == node('U9',y_pin)
    drain = 3 if ref in ['J44','J45'] else 5
    contact = 1 if ref in ['J44','J45'] else 2
    assert node(ref,contact) == node(transistor,drain)
    control_net = node('U9',a_pin)
    by_ref[ref]['signals'].append(signal(control_net, 'Control GPIO · '+control_net.lstrip('/'), None,
        [f'{ref} switched output contact {contact}', f'{transistor} drain {drain} / gate {gate}',
         f'U9 output {y_pin} ← input {a_pin}', 'net '+control_net], 'output-control'))

# Probe input follows the comparator path, not the connector voltage net.
assert node('J31',4) == node('R115',2)
assert node('R115',1) == node('R47',2)
assert node('R47',1) == node('R50',2)
assert node('R50',1) == node('U24',1)
by_ref['J31']['signals'].append(signal(node('U24',4), 'Probe comparator input', '4',
    ['J31 contact 4','R115 → R47 → R50','U24 comparator input 1 → output 4','net '+node('U24',4)], 'buffered-input'))

for connector in connectors:
    if connector['ref'] in ['J5','J6','J7','J8']:
        connector['note'] = 'Motor coil power terminals. These are not GPIO pins; no GPIO selection is offered.'
    elif connector['signals'] and all(not item['selectable'] for item in connector['signals']):
        connector['note'] = 'Dedicated peripheral or reserved debug signal. Information only in this picker.'
    elif not connector['signals']:
        connector['note'] = 'Power, ground or an indirect analogue circuit without a qualified GPIO route in this snapshot.'
    elif any(item['kind']=='output-control' for item in connector['signals']):
        connector['note'] = 'Select the controlling MCU GPIO. The output contacts are switched power, not MCU pins.'
    else:
        connector['note'] = 'GPIO identity traced through the exact Prime2660 schematic; verify electrical use separately.'

sources = []
for name, purpose in [('source-netlist.xml','Exact Prime2660 schematic connectivity export'),
    ('source-geometry.json','Exact Prime2660 PCB geometry snapshot'),
    ('source-inputs.kicad_sch','Primary input schematic and buffer channels'),
    ('source-mosfets.kicad_sch','Primary MOSFET schematic and driver channels'),
    ('source-fixture.yaml','Documentation test fixture: supplementary metadata only')]:
    file = ROOT / (PREFIX + name)
    sources.append({'file': file.name, 'sha256': digest(file), 'purpose': purpose})

data = {'version':'prime2660-p11-refinement-1', 'board':'Smoothieboard V2 Prime · P11 / TMC2660',
    'sources': sources, 'pcb_sha256': geometry['sha256'],
    'source_qualification':'Source snapshot, not physical board identification or electrical qualification. Connector names follow nets and PCB silkscreen; Gadgeteer numbers are UI ordering, letters are board identities.',
    'metadata_qualification':'The only available pin YAML is a ladder test fixture (2025-11-26). Several assignments conflict with this exact board netlist; all fixture fields are supplementary and unverified, never used to establish GPIO routing.',
    'known_fixture_conflicts': ['PG0: fixture says Motor A Step; exact board routes /PG0 to Gadgeteer F contact 6.',
       'PJ13: exact board Motor A chip select /CS_A; fixture assigns Motor A chip select to PJ2.'],
    'bounds':geometry['bounds'], 'landmarks':geometry['landmarks'],
    'regions':[{'id':'left','name':'Inputs & services','bounds':geometry['regions'][0]['bounds']},
               {'id':'center','name':'Expansion & outputs','bounds':geometry['regions'][1]['bounds']},
               {'id':'right','name':'Motor & power','bounds':geometry['regions'][2]['bounds']}],
    'connectors':connectors, 'pins':pins,
    'counts':{'connectors':len(connectors),'gpio_routes':sum(len(c['signals'])for c in connectors),
              'selectable_routes':sum(s['selectable'] for c in connectors for s in c['signals']),
              'documented_mcu_gpio':len(pins), 'fixture_records':len(fixture['pins'])}}
(ROOT / (PREFIX+'data.js')).write_text('/* Generated by refinement-pin-generate.py; owned source snapshots, no network. */\nwindow.RefinementPinData = '+json.dumps(data,ensure_ascii=False,indent=2)+';\n')
print(json.dumps({'type':'result',**data['counts']}))
