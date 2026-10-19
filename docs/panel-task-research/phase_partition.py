"""Pure arithmetic for alternative, conserved monthly phase-share scenarios.

This module does not choose phase weights, resolve routes or convert commissioning
episodes to monthly occurrences. A phase slice retains the root per-occurrence
duration and panel fraction; those are explicit shared analytical assumptions.
"""
from copy import deepcopy
import math


_MONTHLY_PHASES = frozenset(('day-to-day', 'debugging', 'maintenance'))
_SHARE_SUM_TOLERANCE = 1e-12


def _identifier(value):
    return isinstance(value, str) and bool(value.strip())


def _finite_number(value):
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return False
    try:
        return math.isfinite(value)
    except OverflowError:
        return False


def effective_profile(task, machine_id, profile_id):
    """Return an independent base+machine override profile, failing on bad maps.

    Every override map is checked, including unselected machine/profile entries,
    so malformed or misspelled overrides cannot silently disappear. Numeric
    monthly intervals are validated by ``monthly_phase_slices`` instead.
    """
    if not isinstance(task, dict):
        raise ValueError('Task must be a mapping')
    machines = task.get('machine_ids')
    profiles = task.get('profiles')
    if (not isinstance(machines, (list, tuple)) or not machines
            or not all(_identifier(machine) for machine in machines)
            or len(set(machines)) != len(machines)):
        raise ValueError('Task requires distinct machine identifiers')
    if (not isinstance(profiles, dict) or not profiles
            or not all(_identifier(key) and isinstance(value, dict)
                       for key, value in profiles.items())):
        raise ValueError('Task requires named profile mappings')
    if not _identifier(machine_id) or machine_id not in machines:
        raise ValueError('Unknown machine identifier')
    if not _identifier(profile_id) or profile_id not in profiles:
        raise ValueError('Unknown profile identifier')
    overrides = task.get('machine_profile_overrides', {})
    if not isinstance(overrides, dict):
        raise ValueError('Machine profile overrides must be a mapping')
    for machine, machine_overrides in overrides.items():
        if machine not in machines or not isinstance(machine_overrides, dict):
            raise ValueError('Invalid machine override mapping')
        if not all(profile in profiles and isinstance(override, dict)
                   for profile, override in machine_overrides.items()):
            raise ValueError('Invalid override profile identifier or mapping')
    return deepcopy({**profiles[profile_id],
                     **overrides.get(machine_id, {}).get(profile_id, {})})


def _interval(profile, field, maximum=None):
    pair = profile.get(field)
    if (not isinstance(pair, (list, tuple)) or len(pair) != 2
            or not all(_finite_number(value) for value in pair)):
        raise ValueError(f'{field} must be a finite nonboolean interval')
    if not 0 <= pair[0] <= pair[1] or (maximum is not None and pair[1] > maximum):
        raise ValueError(f'{field} interval is outside its allowed range')
    return list(pair)


def _attention_product(frequency, minutes, fraction):
    # Separate scale from mantissa so a finite final product is not lost to an
    # overflowing/underflowing intermediate multiplication. Exact zero is valid.
    if frequency == 0 or minutes == 0 or fraction == 0:
        return 0.0
    factors = [math.frexp(value) for value in (frequency, minutes, fraction)]
    try:
        return math.ldexp(math.prod(value[0] for value in factors),
                          sum(value[1] for value in factors))
    except OverflowError as error:
        raise ValueError('Root panel-minute product must remain finite') from error


def monthly_phase_slices(profile, phase_shares, applicable_phases):
    """Split one monthly envelope using a complete, coupled phase simplex.

    Return ``root_totals`` and ``phase_slices`` with frequency and panel-minute
    interval endpoints, plus units and analytical provenance. Setup is rejected
    even at zero share. Supplied weights are preserved, never silently
    normalized; their sum must equal one within absolute tolerance 1e-12.
    Endpoint conservation consequently holds to floating-point/share tolerance.
    Commissioning fields, if present in a profile, are never read or returned.
    """
    if not isinstance(profile, dict):
        raise ValueError('Profile must be a mapping')
    frequency = _interval(profile, 'frequency')
    minutes = _interval(profile, 'minutes')
    fraction = _interval(profile, 'panel_fraction', maximum=1)
    if (not isinstance(applicable_phases, (list, tuple, set, frozenset))
            or not applicable_phases
            or not all(_identifier(phase) for phase in applicable_phases)):
        raise ValueError('Applicable phases must be a nonempty phase collection')
    phases = list(applicable_phases)
    if len(set(phases)) != len(phases) or not set(phases) <= _MONTHLY_PHASES:
        raise ValueError('Only distinct non-setup monthly phases are allowed')
    if not isinstance(phase_shares, dict) or set(phase_shares) != set(phases):
        raise ValueError('Shares must name exactly all applicable phases')
    if not all(_finite_number(share) and 0 <= share <= 1
               for share in phase_shares.values()):
        raise ValueError('Phase shares must be finite nonboolean values in [0, 1]')
    if not math.isclose(math.fsum(phase_shares.values()), 1,
                        rel_tol=0, abs_tol=_SHARE_SUM_TOLERANCE):
        raise ValueError('Phase shares must sum to one')
    panel_minutes = [_attention_product(frequency[i], minutes[i], fraction[i]) for i in (0, 1)]
    if not all(_finite_number(value) for value in panel_minutes):
        raise ValueError('Root panel-minute product must remain finite')
    slices = {
        phase: {'share': phase_shares[phase],
                'frequency': [value * phase_shares[phase] for value in frequency],
                'panel_minutes': [value * phase_shares[phase] for value in panel_minutes]}
        for phase in sorted(phases)
    }
    return {'units': 'per 30 calendar days',
            'provenance': 'analytical sensitivity, not measured',
            'root_totals': {'frequency': frequency, 'panel_minutes': panel_minutes},
            'phase_slices': slices}
