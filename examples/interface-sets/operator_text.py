# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Screens are an interface, not documentation (see the project CLAUDE.md).

Last pass over every generated screen: drop procedures, tips and explanations,
shorten the sentences that report state or a consequence, and name links.
"""

# Instructional or descriptive sentences that never reach a screen.
REMOVED = frozenset((
    '01  Build surface',
    '02  Material path',
    '03  Thermal setup',
    '1. Load sheet or roll. 2. Align and clamp. 3. Raise pen with the machine-approved control. 4. Set drawing origin.',
    'A clear path from cold machine to reviewed print.',
    'A dash means no current reading.',
    'A deliberate operating sequence',
    'A partial list can omit files. Refresh the list before choosing a file.',
    'Applies to movement pages for this session. Choose the interface, theme and input scheme in host settings.',
    'Available controls depend on the configured machine and controller.',
    'Care and inspection',
    'Change settings through controller maintenance. Then read the configuration again.',
    'Check X units and Z datum; no diameter conversion is assumed.',
    'Check clearance before stepping.',
    'Check connection and machine status before operating.',
    'Check extraction and physical interlocks.',
    'Check extrusion, adhesion and clearance. Use live Z only when authorized and appropriate.',
    'Check material suitability, extraction, cooling and enclosure interlocks. An unknown door observation is not a closed-door indication.',
    'Check material thickness and clearance. No automatic focus or test-fire action is supplied.',
    'Check motion, outputs and safe handling first.',
    'Check physical setup before starting.',
    'Check scale, origin, paper size, units and drawing bounds in the source file.',
    'Check scale, units, origin and operation parameters in the source workflow.',
    'Check seating, wear and the approved tool-change procedure.',
    'Check spool, filament path and material compatibility.',
    'Check the actual machine before unclamping or measuring the part.',
    'Check the measured temperature against the loading range for your material.',
    'Check the tool, material and machine state before resuming.',
    'Check tool, units, spindle direction and cutting parameters in the approved CAM workflow.',
    'Choose a machine-side file before reviewing or starting.',
    'Confirm motion has stopped and temperatures are suitable before removing the part.',
    'Confirm output is off and the material can be safely handled.',
    'Confirm the carriage has stopped before removing the media.',
    'Confirm workholding, tool and coordinate convention.',
    'Datum · Confirm X radius/diameter convention and Z face datum.',
    'Datum · Confirm the active work system, units and program origin.',
    'Detected modules describe the SD configuration. The host profile controls command permissions.',
    'Diagnose the alarm before using the machine’s recovery procedure.',
    'Drawing · Check scale, media bounds and chosen origin.',
    'Each jog press is bounded. Start with fine movement and verify the configured units.',
    'Editor bounds are not machine ratings. The host mapping and machine policy may impose stricter limits.',
    'Enclosure · Inspect physical interlocks, cooling and guards.',
    'Enter the full machine-side path if the file is absent from the list. Panel screens use separate storage.',
    'Establish the mechanical setup before loading a program.',
    'Files here are on the controller. Selecting a file prepares it for review.',
    'Fixture · Check stock grip and clamp / cutter clearance.',
    'Focus / origin · Check focus and artwork scale/origin in the approved workflow.',
    'Fresh controller observations, with separate deliberate running controls.',
    'G54 through G59 · select, observe, deliberately zero',
    'Go back and select Refresh. Wait for current values to appear. If they do not, check the controller connection and power, reconnect if needed, and refresh again. Check reference status separately and follow your machine’s referencing procedure if required.',
    'Heat · Review mapped hotend / bed setpoints and fresh readings.',
    'Home offset is not a live work-origin adjustment. M206 Z takes effect after homing and is not persisted by this interface.',
    'Home only where a reviewed homing sequence exists.',
    'How to prevent it',
    'How to restore updates',
    'Inspect adhesion, debris and clearance.',
    'Inspect debris, surface condition and nozzle clearance.',
    'Inspect edge condition, orientation and clearance. Tool geometry is not written here.',
    'Inspect edges, feed rollers and clamps. No automatic alignment cycle is claimed.',
    'Inspect extraction, cooling and physical interlocks. Software observations do not replace interlocks.',
    'Inspect fixation, stock protrusion and clearance. No automatic fixture check is claimed.',
    'Inspect grip, protrusion and clearance.',
    'Inspect grip, protrusion, guards and tool clearance before spindle operation.',
    'Inspect pen seating and clearance.',
    'Inspect pen seating, tip condition and physical lift control.',
    'Inspect probe state and wiring. No generic automated cycle is offered.',
    'Inspect spool travel, guides and extruder engagement. This interface does not run a load macro.',
    'Inspect stock, clamps and travel. The interface does not simulate program bounds.',
    'Inspect the machine and compare its reported job with the interrupted program before deciding whether to continue.',
    'Inspect the reported alarm and the machine before deciding how to recover.',
    'Inspect travel, fixtures and configured reference switches before issuing the request.',
    'Interface for Smoothie Control.',
    'Keep the controller connection stable. After motion or a reconnect, wait for a fresh reading before relying on the displayed coordinates.',
    'Load and secure sheet / roll; check pen clearance before motion.',
    'Load, align and clamp the sheet or roll.',
    'Maintenance record. Record the date, work performed and anything that needs follow-up.',
    'Manual full-path selection is also available for entries outside the returned listing.',
    'Material · Verify laser-compatible material and extraction.',
    'Material · Verify spool path, filament and material suitability.',
    'Media · Check alignment, feed and clamp clearance.',
    'Motion-system inspection. Inspect wear, obstruction and lubrication requirements. This page performs no maintenance movement.',
    'Multiple machine kinds can be present together. Unknown configuration keeps machine-specific shortcuts hidden.',
    'Normalized spindle mappings use fractions of the configured full-scale output, not RPM.',
    'One bounded movement per press.',
    'Only a matching explicit output mapping enables requests.',
    'Only an explicitly configured host output mapping enables these controls. Check the material and rated limits.',
    'Only mapped host outputs enable controls. Verify the expected hotend or bed mapping.',
    'Only operations reported by automatic configuration discovery are shown. A discovered module does not grant command authority.',
    'Operating sequences, inspection and recovery',
    'Pen · Verify pen seating and approved physical lift control.',
    'Prepare material, enclosure and focus before artwork.',
    'Prepare the machine, review the selected program, then run with clear observations.',
    'Presets request a percentage. The displayed value updates when the controller reports it.',
    'Probe updates depend on the controller and host input mapping. Use the machine’s reviewed routine for probing cycles.',
    'Requests are confirmed by fresh controller observations.',
    'Requires a configured host output. Check material and rated limits.',
    'Review homed observations and the active work offset separately.',
    'Review the active work offset. Zeroing changes the program datum, not the machine reference.',
    'Review the setup for the intended operation',
    'Secure stock and inspect cutter travel.',
    'Selection does not start motion or outputs.',
    'Send only commands you understand. Check host diagnostics for delivery and responses.',
    'Set focus using the machine-approved procedure.',
    'Set the drawing datum with pen raised.',
    'Setpoints use the configured output and units.',
    'Setpoints use the configured output identity and wire units.',
    'Smoothie Control has an older position reading. The machine may have moved since that reading. Wait for fresh coordinates before using them to decide where to move or set a work origin.',
    'Spindle speed is measured in RPM. Normalized output is a fraction of the configured range. Check the rated limits.',
    'Surface care. Inspect contamination and damage while the machine is in an appropriate stopped state.',
    'Surface · Inspect adhesion, nozzle clearance and the build surface.',
    'The controller reports reference status separately.',
    'The last reading can expire if the controller stops sending updates. A motion request can also invalidate a previous reading until the controller reports back.',
    'This interface sends configured axis units unchanged. Verify the program convention and Z face datum.',
    'Tool care. Review wear, seating and replacement requirements before the next operation.',
    'Tool geometry and wear are maintained on the controller.',
    'Tool tables are maintained on the controller.',
    'Tool · Verify insert condition, tool number and orientation.',
    'Tool · Verify tool identity, seating and approved change procedure.',
    'Toolpath generation remains in your CAM / machine program. Jog X is the configured axis unit; no radius/diameter conversion is assumed.',
    'Universal / large workspace',
    'Use mapped hotend and bed controls; verify actual readings.',
    'Use the controller’s filament load or unload controls when available.',
    'Use the machine-approved removal and measurement procedure.',
    'Use the machine’s verified probing routine to build or refresh a bed mesh.',
    'Verify composition and suitability. No material recipe or assumed power is supplied.',
    'Verify insert, orientation and tool number.',
    'Verify machine motion and outputs after a software stop.',
    'Verify mapping and observed cooling before changing a running process.',
    'Verify sign, coordinate system and current position before committing an offset.',
    'Verify the active work offset and tool datum.',
    'Verify the controller has paused before approaching the machine.',
    'Verify the material is approved for this laser.',
    'Verify the selected path, machine setup and program before starting.',
    'What it means',
    'When it happens',
    'Workholding · Inspect chuck grip, protrusion and guard clearance.',
    'X and Z use the configured machine units. Check the program’s radius or diameter convention.',
))

SHORTENED = {
    'After canceling, confirm motion and outputs have stopped. Use the physical emergency stop if immediate action is needed.':
        'Ends the job.',
    'Set the chosen G54 axes to zero at the current position. This changes machining coordinates.':
        'Sets the chosen G54 axes to zero here.',
    'Verify the physical tool and follow the approved procedure. Selection may move the machine.':
        'Selection may move the machine.',
    'Use the physical emergency stop if immediate safety is at risk. Verify machine motion and outputs after a software stop.':
        'Software stop, not an E-stop.',
    'Danger? Use physical E-stop.':
        'Not an E-stop.',
    'The new reference takes effect after the next homing cycle. This screen does not save it to controller storage.':
        'Temporary · not saved to controller storage.',
    'Configure network transport and credentials in the host.':
        'Network is set in the host.',
    'No conversational cycle generator or spindle synchronization contract exists in the generic machine service.':
        'Turning cycles unavailable',
    'Servo or switch mapping is installation-specific. No unverified pin, angle or M-code is guessed.':
        'Pen lift not configured',
    'The machine interface does not expose a verified autofocus or non-firing boundary routine.':
        'Autofocus and framing unavailable',
    'Manual firing requires a dedicated reviewed laser authority and output policy; this package deliberately has no firing command.':
        'Test fire unavailable',
    'No vision or registration-cycle capability is configured.':
        'Registration not configured',
    'Original GLCD custom commands depend on local configuration. Add reviewed typed actions instead of importing arbitrary command strings.':
        'No commands defined in this panel package.',
}

# Controls are named after what they open, not phrased as steps.
NAMES = {
    'Load and align media': 'Media', 'Set up pen': 'Pen', 'Review drawing origin': 'Drawing origin',
    'Choose drawing': 'Drawings', 'Choose print': 'Prints', 'Choose program': 'Programs',
    'Choose artwork': 'Artwork', 'Guided preparation': 'Preparation', 'Jog pen carriage': 'Motion',
    'Set drawing origin': 'Drawing origin', 'Select pen tool': 'Tools', 'Reference machine': 'Homing',
    'Choose tool': 'Tools', 'Set work origin': 'Work origin', 'Inspect probe': 'Probe',
    'Move carriage': 'Motion', 'Set origin': 'Work origin', 'After an interruption': 'Job recovery',
}

# Advice appended to state messages inside bound expressions.
STATE_ADVICE = (
    ('. Check the controller and retry.', '.'),
    ('. Refresh and check the controller before retrying.', '.'),
    ('. Refresh and inspect before retrying.', '.'),
    ('. Check Current job for reported playback.', '.'),
    ('. Open Current job.', '.'),
    ('. Return to files and review again.', '.'),
    ('Check setup below before starting.', 'File selected · verify setup.'),
    ('Refresh and inspect alarms before operating.', 'Check alarms separately.'),
    ('Open Connection to check controller setup.', 'Not connected.'),
    ('Check the selected file before starting.', 'File selected · verify setup.'),
    ('The Pi reads its controller profile at startup from /data/state/machine.yaml.', 'Profile loads at startup.'),
    ('The machine profile enforces its own allowed range. Laser scale is not spindle RPM.', 'Laser scale, not spindle RPM.'),
    ('The machine profile enforces its own allowed range; a request is not an observed result.', 'Range set by the machine profile.'),
    ('This changes the named axes in G54 at the current position. It does not select G54.', 'Changes these G54 axes here.'),
    ('This changes the named axes in G55 at the current position. It does not select G55.', 'Changes these G55 axes here.'),
    ('This changes the named axes in G56 at the current position. It does not select G56.', 'Changes these G56 axes here.'),
    ('This changes the named axes in G57 at the current position. It does not select G57.', 'Changes these G57 axes here.'),
    ('This changes the named axes in G58 at the current position. It does not select G58.', 'Changes these G58 axes here.'),
    ('This changes the named axes in G59 at the current position. It does not select G59.', 'Changes these G59 axes here.'),
    ('. Check the travel path.', '.'),
    ('Confirm the edited value, then apply it.', 'Finish editing to enable Apply.'),
    ('Press Enter to confirm, then apply.', 'Enter saves the draft · Apply sends it.'),
    ('Review the committed command before sending.', 'Command not sent.'),
    ('Review connection and alarms before operating.', 'Check alarms separately.'),
    ('Review link and alarms.', 'Check alarms separately.'),
)

# Pages that held only prose, or prose and one link.
REMOVED_PAGES = ('about',)


def _state_text(value):
    for advice, short in STATE_ADVICE:
        value = value.replace(advice, short)
    return value


def _removed_node(node):
    if node.get('kind') == 'text' and not (node.get('bindings') or {}).get('text'):
        return node.get('text') in REMOVED
    return any(action.get('kind') == 'navigate' and
               str(action.get('target', '')).removesuffix('.yaml') in REMOVED_PAGES
               for actions in (node.get('events') or {}).values() for action in actions)


def interface_text(node):
    """Apply the rule in place to a screen, including every variant."""
    if isinstance(node, list):
        for child in node:
            interface_text(child)
        return node
    if not isinstance(node, dict):
        return node
    for key, value in node.items():
        if isinstance(value, str):
            if key in ('text', 'label', 'title', 'disabled_reason'):
                value = SHORTENED.get(value, NAMES.get(value, value))
            node[key] = _state_text(value)
        elif key == 'children':
            kept = []
            for child in value:
                if _removed_node(child):
                    continue
                had_children = bool(child.get('children'))
                interface_text(child)
                # A card that only framed removed prose goes with it.
                if had_children and child.get('kind') == 'container' and not child['children']:
                    continue
                kept.append(child)
            node[key] = kept
        else:
            interface_text(value)
    return node
