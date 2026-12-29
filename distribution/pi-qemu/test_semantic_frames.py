#!/usr/bin/env python3
"""Check that incomplete or ambiguous emulator metadata cannot select a control."""
import json

from semantic_frames import plugin_control, orientation_control, disabled_cancellation, reviewed_publication, panel_matches_image, selected_boot, storage_capacity, visible_control


def main():
    button = {'id': 'go'.encode().hex(), 'button': True, 'enabled': True, 'x': 10, 'y': 20}
    boot_id = b"00000000-0000-0000-0000-000000000001".hex()
    back = dict(button, id=b"plugin-back".hex())
    message = dict(id=b"plugin-message".hex(), text=b"Plugin inputs: 0 sound:e4 machine:e4".hex())
    guest = dict(screen=b"hello".hex(), nodes=[message, back], boot=boot_id,
                 interface=b"sd:plugin-hello".hex(), truncated=False)
    assert plugin_control(guest, "scene", 800, 480, boot_id) == (10, 20)
    assert plugin_control(guest, "home", 800, 480, boot_id) is None
    for bad in (dict(guest, boot=boot_id[:-1]+"2"), dict(guest, truncated=True), dict(guest, nodes=[back]),
                dict(guest, interface=b"sd:demo".hex()), dict(guest, nodes=[message, message, back]),
                dict(guest, nodes=[dict(message, text=b"Plugin inputs: 0 sound:e4 machine:ok".hex()), back]),
                dict(guest, nodes=[message, dict(back, enabled=False)])):
        assert plugin_control(bad, "scene", 800, 480, boot_id) is None
    start = dict(button, id=b"start".hex())
    choose = dict(button, id=b"plugin_interfaces".hex(), y=108)
    returned = dict(guest, screen=b"home".hex(), nodes=[start, choose])
    assert plugin_control(returned, "returned", 800, 480, boot_id) == (10, 108)
    assert plugin_control(dict(returned, nodes=[start]), "returned", 800, 480, boot_id) is None
    rows = [dict(button, id=f"shared_interface_{i}".encode().hex(), y=100 + i * 70, text=title.hex())
            for i, title in enumerate((b"CNC mill / router", b"Laser"))]
    chooser = dict(guest, screen=b"shared-interfaces".hex(), nodes=rows)
    assert plugin_control(chooser, "interfaces", 800, 480, boot_id) == (10, 170)
    for bad in (dict(chooser, nodes=rows[:1]), dict(chooser, interface=b"sd:cnc".hex()),
                dict(chooser, boot=boot_id[:-1]+"2"), dict(chooser, nodes=[rows[0], dict(rows[1], text=rows[0]["text"])]),
                dict(chooser, nodes=[dict(rows[0], enabled=False), rows[1]])):
        assert plugin_control(bad, "interfaces", 800, 480, boot_id) is None
    title = dict(id=b"pi_orientation_title".hex(), text="Display and touch · 180°".encode().hex())
    keep = dict(button, id=b"pi_orientation_keep".hex())
    trial = dict(screen=b"pi-orientation".hex(), nodes=[title, keep], boot=boot_id, truncated=False)
    args = ("pi_orientation_keep", 800, 480, boot_id)
    assert orientation_control(trial, *args, 180) == (789, 459)
    assert orientation_control(trial, *args, 0) is None
    normal = dict(trial, nodes=[dict(title, text="Display and touch · 0°".encode().hex()), keep])
    assert orientation_control(normal, *args, 0) == (10, 20)
    for bad in (dict(trial, boot=boot_id[:-1]+"2"), dict(trial, truncated=True),
                dict(trial, nodes=[title, keep, keep]), dict(trial, nodes=[title, dict(keep, enabled=False)])):
        assert orientation_control(bad, *args, 180) is None
    frame = {'screen': 'home'.encode().hex(), 'nodes': [button], 'truncated': False}
    assert visible_control(frame, 'home', 'go', 100, 100) == (10, 20)
    disabled = dict(frame, nodes=[dict(button, enabled=False)])
    reason = {"id": b"locked-job-cancel".hex(), "text": b"Job control not permitted".hex()}
    cancel = dict(button, id=b"n10".hex(), enabled=False)
    review = dict(frame, screen=b"machine-v1-common-cancel-confirm".hex(), interface=b"sd:printer".hex(),
                  nodes=[reason, cancel])
    assert disabled_cancellation(review, 800, 480) == (10, 20)
    assert disabled_cancellation(review, 480, 800) is None
    message = {"id": b"n7".hex(), "text": "Cancel unavailable · file identity unverified".encode().hex()}
    unverified = dict(review, nodes=[message, cancel])
    assert disabled_cancellation(unverified, 800, 480, unverified=True) == (10, 20)
    assert disabled_cancellation(unverified, 800, 480) is None
    for nodes in ([reason, message, cancel], [message, message, cancel], [message, dict(cancel, enabled=True)],
                  [reason, cancel], [dict(message, text=b"active".hex()), cancel]):
        assert disabled_cancellation(dict(review, nodes=nodes), 800, 480, unverified=True) is None
    for bad in (dict(review, nodes=[cancel]), dict(review, nodes=[reason, cancel, cancel]),
                dict(review, nodes=[reason, dict(cancel, enabled=True)]), dict(review, truncated=True),
                dict(review, interface=b"sd:laser".hex()), dict(review, nodes=[reason, dict(cancel, x=-1)])):
        assert disabled_cancellation(bad, 800, 480) is None
    assert visible_control(disabled, 'home', 'go', 100, 100, enabled=False) == (10, 20)
    assert visible_control(frame, 'home', 'go', 100, 100, enabled=False) is None
    assert visible_control(disabled, 'home', 'go', 100, 100, enabled=0) is None
    assert visible_control(dict(frame, nodes=[dict(button, enabled=None)]), 'home', 'go', 100, 100, enabled=False) is None
    field = dict(button, button=False, editable=True)
    assert visible_control(dict(frame, nodes=[field]), 'home', 'go', 100, 100, kind='editable') == (10, 20)
    assert visible_control(frame, 'home', 'go', 100, 100, kind='editable') is None
    entries = dict(button, button=False, list=True)
    assert visible_control(dict(frame, nodes=[entries]), 'home', 'go', 100, 100, kind='list') == (10, 20)
    assert visible_control(frame, 'home', 'go', 100, 100, kind='list') is None
    toggle = dict(button, button=False, toggle=True)
    assert visible_control(dict(frame, nodes=[toggle]), 'home', 'go', 100, 100, kind='toggle') == (10, 20)
    assert visible_control(frame, 'home', 'go', 100, 100, kind='toggle') is None
    assert visible_control(frame, 'home', 'go', 100, 100, kind='other') is None
    for bad in (dict(frame, truncated=True), dict(frame, screen=''), dict(frame, nodes=[]),
                dict(frame, nodes=[button, button]), dict(frame, nodes=[dict(button, enabled=False)]),
                dict(frame, nodes=[dict(button, button=False)]), dict(frame, nodes=[dict(button, x=100)]),
                dict(frame, nodes=[dict(button, y=float('nan'))])):
        assert visible_control(bad, 'home', 'go', 100, 100) is None
    label = "At last check: 269.4 MB available of 360.3 MB"
    storage = {"id": b"pi_storage_space".hex(), "text": label.encode().hex()}
    page = {"screen": b"pi-data-storage".hex(), "nodes": [storage], "truncated": False}
    assert storage_capacity(page) == label
    assert storage_capacity(dict(page, truncated=True)) is None
    assert storage_capacity(dict(page, nodes=[storage, storage])) is None
    for value in ("No reading", "At last check: 0 B available of 360.3 MB",
                  "At last check: 2.0 GB available of 360.3 MB", "x available of y"):
        assert storage_capacity(dict(page, nodes=[dict(storage, text=value.encode().hex())])) is None
    status = {"id": b"pi_diagnostics_status".hex(),
              "text": b"Panel matches image\nChecked 2026-12-26 05:04:58 +0100".hex()}
    services = {"id": b"pi_diagnostics_services".hex(), "text": b"Panel: active\nDesktop: inactive".hex()}
    report = dict(page, screen=b"pi-diagnostics".hex(), nodes=[status, services])
    assert panel_matches_image(report)
    for bad in (dict(report, truncated=True), dict(report, screen=page["screen"]),
                dict(report, nodes=[status, status, services]), dict(report, nodes=[status]),
                dict(report, nodes=[status, dict(services, text=b"Panel: inactive".hex())])):
        assert not panel_matches_image(bad)
    for text in ("zz", "ff", b"Panel matches image".hex(),
                 b"Panel differs from image\nChecked 2026-12-26 05:04:58 +0100".hex()):
        assert not panel_matches_image(dict(report, nodes=[dict(status, text=text), services]))
    boot = b"0b93c1e3-e3af-45f2-94d2-51fca4695788".hex()
    mill = dict(frame, boot=boot, screen=b"system_connection_recovery".hex(), interface=b"sd:cnc".hex())
    assert selected_boot(mill, "cnc") == boot
    assert selected_boot(mill, "laser") is None
    assert selected_boot(dict(frame, boot=boot, interface=b"sd:demo".hex()), "demo") == boot
    for bad in (dict(mill, truncated=True), dict(mill, boot=None), dict(mill, boot=""),
                dict(mill, boot="ff"*36), dict(mill, screen=b"home".hex())):
        assert selected_boot(bad, "cnc") is None
    path = "/sd/www/sc-stage-" + "0a" * 16 + ".gcode"
    status = dict(id=b"local_programs_transfer_status".hex(),
                  text=("Verified on controller at " + path).encode().hex())
    publication = dict(frame, interface=b"sd:printer".hex(), boot=boot,
                       screen=b"local-programs".hex(), nodes=[status])
    filename = dict(id=b"n7".hex(), text=path.encode().hex())
    start = dict(button, id=b"review-start".hex(), enabled=False)
    review = dict(publication, screen=b"printer-job-review".hex(), nodes=[filename, start])
    assert reviewed_publication(publication, review, 800, 480) == path
    invalid = [
        dict(review, boot=""),
        dict(review, interface=b"sd:cnc".hex()),
        dict(review, truncated=True),
        dict(review, nodes=[filename, filename, start]),
        dict(review, nodes=[filename, dict(start, enabled=True)]),
        dict(review, nodes=[dict(filename, text=path.replace("0a","0b").encode().hex()), start]),
        dict(review, nodes=[dict(filename, text=("Reported: " + path).encode().hex()), start]),
        dict(review, nodes=[filename]),
    ]
    for bad in invalid:
        assert reviewed_publication(publication, bad, 800, 480) is None
    assert reviewed_publication(dict(publication, truncated=True), review, 800, 480) is None
    print(json.dumps({'type': 'result', 'test': 'Emulator control metadata', 'cases': 55 + 7 + len(invalid) + 17 + 7}))


if __name__ == '__main__':
    main()
