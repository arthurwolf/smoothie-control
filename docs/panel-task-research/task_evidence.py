"""Validate deliberate research gaps separately from accidental missing data."""
PHASES = {'setup', 'day-to-day', 'debugging', 'maintenance'}


def validate_task_evidence(tasks, models):
    """Return explicit unknown task IDs; reject contradictory or missing coverage.

    Legacy modeled records need no status migration. An absent model is only
    legitimate when the task explicitly declares unknown usage; it is never zero.
    """
    task_ids = [task['id'] for task in tasks]
    model_ids = [model['task_id'] for model in models]
    if len(set(task_ids)) != len(task_ids) or len(set(model_ids)) != len(model_ids):
        raise ValueError('Duplicate task or supplemental model identity')
    unknown_usage, unknown_phase = [], []
    for task in tasks:
        usage_status = task.get('usage_model_status', 'modeled')
        phase_status = task.get('phase_status', 'specified')
        if usage_status not in ('modeled', 'unknown') or phase_status not in ('specified', 'unknown'):
            raise ValueError('Invalid task evidence status: ' + task['id'])
        phases = task.get('phases')
        if not isinstance(phases, list) or any(phase not in PHASES for phase in phases) or len(phases) != len(set(phases)):
            raise ValueError('Invalid canonical phases: ' + task['id'])
        if (phase_status == 'unknown') != (not phases):
            raise ValueError('Unknown phase requires an explicit status and empty phases: ' + task['id'])
        if phase_status == 'unknown':
            unknown_phase.append(task['id'])
            if usage_status != 'unknown':
                raise ValueError('Unknown phase cannot have a numeric usage model: ' + task['id'])
        if usage_status == 'unknown':
            unknown_usage.append(task['id'])
    if set(model_ids) != set(task_ids) - set(unknown_usage):
        raise ValueError('Supplemental coverage must match modeled tasks; unknown usage has no numeric model')
    return {'unknown_usage_task_ids': sorted(unknown_usage),
            'unknown_phase_task_ids': sorted(unknown_phase)}
