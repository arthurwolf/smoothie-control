"""Check one primary CNC pilot's projections, without deriving screen use."""
import math


def validate_cnc_time_evidence(data):
    scope=data['scope']
    if (scope['experienced_operators_in_primary_comparison']!=1 or
            scope['measured_cycles_per_mode_reported']!=10 or
            scope['higher_volume_status']!='calculated projections, not observed batches' or
            scope['population_operator_denominator'] is not None):
        raise ValueError('Retain the one-operator, ten-cycle basis and projected batch distinction')
    units=data['units_and_denominators']
    for flag in ('automatic_is_human_attention','site_or_remote_category_is_native_panel_attention','parts_are_jobs_or_panel_visits'):
        if units[flag] is not False:
            raise ValueError('Location, production and attention denominators cannot be conflated')
    integration=data['model_integration']
    if (integration['mode']!='descriptive_evidence_only' or integration['model_inputs_modified'] or
            any(integration[key] is not False for key in ('numeric_calibration_allowed','native_panel_attention_established','population_prevalence_established'))):
        raise ValueError('Pilot evidence does not calibrate screen attention or population prevalence')
    rows=data['operation_rows']
    if len(rows)!=25 or len({r['id'] for r in rows})!=len(rows):
        raise ValueError('Preserve 25 unique source operation rows')
    counts={'once_per_batch':1,'per_workpiece':100,'once_per_100_parts':1,'once_per_50_parts':2}
    categories=('manual_on_site','automatic_on_site','remote_execution')
    summaries=data['reported_100_part_summaries']
    expected={'baseline':(46590,49600,0,96190),'remote_mode':(29970,49600,16590,96160)}
    for mode in expected:
        total=dict.fromkeys(categories,0)
        for row in rows:
            if row['incidence'] not in counts:
                raise ValueError('Unknown source projection incidence')
            value=row[mode]
            if value is None:continue
            seconds=value['seconds'];category=value['category']
            if (type(seconds) not in (int,float) or not math.isfinite(seconds) or seconds<=0 or
                    category not in categories or not value['table']):
                raise ValueError('Invalid source operation duration/category')
            if (category=='automatic_on_site')!=(row['id']=='workpiece_machining'):
                raise ValueError('Automatic machining must remain separate from human task time')
            total[category]+=seconds*counts[row['incidence']]
        summary=summaries[mode]
        if summary['parts']!=100:
            raise ValueError('Printed summaries describe projected 100-part batches')
        actual=tuple(total[c] for c in categories)+(sum(total.values()),)
        printed=tuple(summary[c+'_seconds'] for c in categories)+(summary['total_production_seconds'],)
        if actual!=expected[mode] or printed!=actual:
            raise ValueError('Operation rows must reconcile every printed category and batch total')
    equation=data['equation_2']
    for count in (100,500):
        baseline=157.5+3*(count//100)+8*(count//50)+6*count
        remote=81.5+2*(count//100)+8*(count//50)+4*count
        result=equation[f'recomputed_{count}_parts']
        if (result['baseline_minutes']!=baseline or result['remote_mode_minutes']!=remote or
                abs(result['reduction_percent']-(1-remote/baseline)*100)>.005):
            raise ValueError('Discrete projection equation does not reconcile')
    if not math.isclose(equation['asymptotic_reduction_percent'],(1-4.18/6.19)*100,abs_tol=1e-9):
        raise ValueError('Equation limit must retain periodic intervention rates')
