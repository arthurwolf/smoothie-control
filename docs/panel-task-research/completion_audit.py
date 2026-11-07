#!/usr/bin/env python3
"""Expose the original research requirements and their current evidence gaps."""
import argparse
import hashlib
import html
import json
import math
from pathlib import Path
import re
from diary_evidence import validate_diary_evidence
from cnc_time_evidence import validate_cnc_time_evidence
from task_evidence import validate_task_evidence


def render_reported_percentage_finding(finding):
    """Keep published rounded shares separate from exact respondent counts."""
    if not isinstance(finding.get('denominator'), str) or not finding['denominator'].strip():
        raise ValueError('Published percentages need an explicit denominator qualification')
    groups = finding.get('groups', [])
    values = [group.get('percentage') for group in groups]
    if not values or any(type(value) not in (int, float) or not math.isfinite(value)
                         or not 0 <= value <= 100 for value in values):
        raise ValueError('Invalid published percentages')
    # These records describe exhaustive, mutually exclusive whole-percent charts.
    # Each independently rounded category can differ by at most half a point.
    if abs(sum(values) - 100) > len(values) * .5 + 1e-9:
        raise ValueError('Published percentage distribution exceeds its rounding envelope')
    rows = []
    for group in groups:
        rows.append('<tr><td>' + html.escape(group['label']) + '</td><td>'
                    + format(group['percentage'], 'g') + '%</td></tr>')
    return ('<h3>' + html.escape(finding['title']) + '</h3><p>'
            + html.escape(finding['basis']) + '</p><p>Denominator: '
            + html.escape(finding['denominator'])
            + '</p><table><thead><tr><th>Reported category</th><th>Published share</th></tr></thead><tbody>'
            + ''.join(rows) + '</tbody></table><p>' + html.escape(finding['limits']) + '</p>')



def presentation_evidence(browser_record):
    """Summarize retained observations without promoting them to full acceptance."""
    followups = browser_record.get('followups', [])
    # Only promote a complete, successful two-viewport observation; malformed
    # or partial later records must not erase the retained historical evidence.
    for row in reversed(followups):
        if row.get('subject') != 'Current 2107-record catalogue at desktop and mobile' or row.get('status') != 'pass':
            continue
        observations = row.get('observations', [])
        if not isinstance(observations, list):
            continue
        desktop = next((item for item in observations if isinstance(item, dict) and item.get('viewport') == 1440), None)
        mobile = next((item for item in observations if isinstance(item, dict) and item.get('viewport') == 390), None)
        if not desktop or not mobile:
            continue
        if any(item.get('cards') != item.get('images_loaded') or item.get('cards') != item.get('dialogs')
               or not isinstance(item.get('cards'), int) or item['cards'] <= 0
               or item.get('errors') != [] or item.get('overflow_cards') != []
               for item in (desktop, mobile)) or desktop['cards'] != mobile['cards']:
            continue
        return (f"Recorded browser observation on {row.get('checked_at', 'unknown date')}: "
                f"{desktop.get('groups', 'unknown')} type groups and {desktop['cards']} cards; "
                f"{desktop['images_loaded']} desktop images and {mobile['images_loaded']} mobile images loaded; "
                f"{desktop['dialogs']} desktop and {mobile['dialogs']} mobile dialogs checked at "
                f"{desktop['viewport']} and {mobile['viewport']} CSS-pixel widths. "
                'Six research sections were checked at their initial states; configuration combinations, '
                'historical dialogs and primary-source fidelity remain open. '
                'These are retained loading/layout observations, not source-fidelity or native-runtime acceptance.')
    observed = next((row for row in reversed(followups)
                     if row.get('scope') == 'All catalogue image loading and layout; focused mobile note overflow regression'), None)
    if not observed:
        return None
    desktop, mobile = observed.get('desktop', {}), observed.get('mobile_before', {})
    return (f"Recorded browser observation on {observed.get('checked_at', 'unknown date')}: "
            f"{desktop.get('groups_open', 'unknown')} type groups and "
            f"{desktop.get('cards', 'unknown')} cards expanded; "
            f"{desktop.get('images_loaded', 'unknown')} desktop images loaded and "
            f"{mobile.get('images_loaded', 'unknown')} images loaded at measured "
            f"{mobile.get('viewport_css_px', 'unknown')} CSS-pixel mobile width. "
            'Two mobile source-note overflows were repaired and rechecked in the affected Prusa subset. '
            'These are retained loading/layout observations, not source-fidelity or native-runtime acceptance.')


def generate():
    folder = Path(__file__).resolve().parent
    names = ['catalog.json', 'classification-review-coverage.json', 'tasks.json',
             'usage-model.json', 'scores.json', 'allocation-coverage.json', 'canonical-coverage.json']
    catalog, review, tasks, usage, scores, coverage, canonical = [json.loads((folder / name).read_text()) for name in names]
    browser_path = folder / 'browser-acceptance.json'
    browser_record = json.loads(browser_path.read_text()) if browser_path.exists() else {}
    browser_evidence = presentation_evidence(browser_record)
    if browser_evidence:
        names.append('browser-acceptance.json')
    hypothetical_path = folder / 'hypothetical-results.json'
    hypothetical = json.loads(hypothetical_path.read_text()) if hypothetical_path.exists() else None
    task_evidence = validate_task_evidence(tasks['tasks'], json.loads((folder / 'supplemental-model.json').read_text())['canonical_task_models'])
    names.extend(['supplemental-model.json', 'task_evidence.py'])
    examples = []
    phase_reconciliation=[]
    waterjet_path=folder/'waterjet-task-review.json'
    waterjet=json.loads(waterjet_path.read_text()) if waterjet_path.exists() else None
    if waterjet:
        source=waterjet['source']
        local=(folder/source['local_path']).resolve()
        assert local.is_relative_to(folder), 'Waterjet source escapes the owned asset folder'
        assert hashlib.sha256(local.read_bytes()).hexdigest()==source['sha256'], 'Waterjet source drifted'
        task_ids={task['id'] for task in tasks['tasks']}
        assert all(set(row['existing_parent_candidates'])<=task_ids for row in waterjet['tasks']), 'Unknown waterjet parent task'
        names.extend(['waterjet-task-review.json',source['local_path']])
    prevalence_path=folder/'profile-prevalence-evidence.json'
    prevalence=json.loads(prevalence_path.read_text()) if prevalence_path.exists() else None
    cnc_path=folder/'cnc-operator-time-evidence.json'
    cnc=json.loads(cnc_path.read_text()) if cnc_path.exists() else None
    if cnc:
        validate_cnc_time_evidence(cnc)
        local=(folder/cnc['source']['local_path']).resolve()
        assert local.is_relative_to(folder), 'CNC source escapes asset folder'
        assert hashlib.sha256(local.read_bytes()).hexdigest()==cnc['source']['local_pdf_sha256'], 'CNC source drifted'
        names.extend(['cnc-operator-time-evidence.json','cnc_time_evidence.py','test_cnc_time_evidence.py',cnc['source']['local_path']])
    diary_path=folder/'industrial-am-diary-evidence.json'
    diary=json.loads(diary_path.read_text()) if diary_path.exists() else None
    if diary:
        validate_diary_evidence(diary)
        names.extend(['industrial-am-diary-evidence.json', 'diary_evidence.py', 'test_industrial_diary.py'])
    if prevalence:
        names.extend(['profile-prevalence-evidence.json', 'completion_audit.py', 'test_prevalence_percentages.py'])
        source_ids={source['id'] for source in prevalence['sources']}
        assert len(source_ids)==len(prevalence['sources']), 'Duplicate prevalence source identity'
        for source in prevalence['sources']:
            if source.get('local_path'):
                local=(folder/source['local_path']).resolve()
                assert local.is_relative_to(folder), 'Prevalence source escapes the owned asset folder'
                assert hashlib.sha256(local.read_bytes()).hexdigest()==source['sha256'], 'Offline prevalence source drifted'
                names.append(source['local_path'])
        for finding in prevalence.get('quantitative_findings',[]):
            assert finding['source_id'] in source_ids, 'Unknown quantitative finding source'
            assert type(finding['sample_size']) is int and finding['sample_size']>0, 'Invalid respondent denominator'
            assert all(type(group['count']) is int and group['count']>=0 for group in finding['groups']), 'Invalid respondent count'
            assert sum(group['count'] for group in finding['groups'])==finding['sample_size'], 'Respondent distribution does not conserve its denominator'
    if prevalence:
        for finding in prevalence.get('reported_percentage_findings', []):
            assert finding['source_id'] in source_ids, 'Unknown percentage finding source'
            render_reported_percentage_finding(finding)
    if hypothetical:
        names.append('hypothetical-results.json')
    states = len(catalog['screens'])
    uncertain_reviews = [screen for screen in review['screens']
                         if any(decision['verdict'] == 'uncertain'
                                for decision in screen['individual_review_records'])]
    # A hardware photograph keeps its historical review without becoming an
    # unresolved screen function after explicit physical-reference admission.
    uncertain_classifications = sum(
        screen.get('entity_kind') != 'physical-reference' and
        (screen.get('effective_purpose_review', {}).get('status') in ('uncertain', 'invalid')
         if 'effective_purpose_review' in screen else
         any(decision['verdict'] == 'uncertain' for decision in screen['individual_review_records']))
        for screen in review['screens'])
    physical_review_history = sum(screen.get('entity_kind') == 'physical-reference'
                                  for screen in uncertain_reviews)
    complete_scores = sum(row.get('screen_score') is not None for row in scores)
    timeline_count = sum(len(scenario['timelines']) for scenario in usage['scenarios'])
    missing_families = []
    for machine in sorted({scenario['machine_id'] for scenario in usage['scenarios']}):
        groups = [group for group in coverage['machine_phase_coverage'] if group['machine_id'] == machine]
        if not any(group['actions_with_partial_routes'] for group in groups):
            missing_families.append(machine)
    requirements = [
        {'id': 'screen-catalog', 'request': 'Classify every researched screen into two levels and show its image',
         'status': 'semantic decisions retained; visual acceptance incomplete',
         'evidence': f"{states} retained records in {len(catalog['interfaces'])} interfaces, including {coverage['summary'].get('physical_reference_records', 0)} static physical references excluded from screen demand; {review['states_with_retained_individual_decisions']} retained individual classification decisions, including {uncertain_classifications} screen-state candidates with unresolved functional-type uncertainty. Historical uncertain reviews remain on {physical_review_history} physical references; their screen taxonomy is inapplicable.",
         'remaining': (f"Review the {review['states_with_batch_only_trace']} batch-only classification traces. " if review['states_with_batch_only_trace'] else '') + f'Resolve the {uncertain_classifications} retained uncertain functional classifications and verify category/image presentation in a permitted rendered view.',
         'files': ['catalog.json', 'image-manifest.json', 'classification-review-coverage.json', 'viewer.js', 'build.py', 'test_classification_caveats.test.js']},
        {'id': 'task-taxonomy', 'request': 'Categorize machine setup, operation, debugging and maintenance tasks',
         'status': 'analytical inventory authored; exhaustive real-world coverage unproven',
         'evidence': f"{len(tasks['tasks'])} canonical tasks in {len(tasks['categories'])} categories; documentary support and inferred workflows are distinguished. {len(task_evidence['unknown_usage_task_ids'])} tasks lack canonical numerical demand owners; this does not mean that separately labelled analytical task estimates are absent. {len(task_evidence['unknown_phase_task_ids'])} have unknown workflow phases.",
         'remaining': 'Reconcile model-specific applicability and missing tasks against the remaining source interfaces; an inferred inventory is not an observation of every operator activity.',
         'files': ['tasks.json', 'task-evidence.md', 'mapping.json']},
        {'id': 'frequency-duration', 'request': 'Estimate absolute/relative task frequency and active duration for different users',
         'status': 'analytical frequency and duration estimates authored; empirical calibration separate',
         'evidence': f"{len(usage['scenarios'])} machine/profile scenarios retain analytical occurrence and active-attention ranges, dependency rules and relative phase shares. Canonical timelines expose reference-case shares of task occurrences, active work and interactive attention within each phase; source-specific timelines use the selected complete case and exclusive parent owners.",
         'remaining': 'Validate empirical parameters where evidence is available. Preserve unknown elapsed duration, overlap and adherence; do not reinterpret analytical ranges as measured behavior.',
         'files': ['usage-model.json', 'supplemental-model.json', 'viewer.js', 'test_relative_task_shares.test.js']},
        {'id': 'prevalence', 'request': 'Discuss how common the different user profiles are',
         'status': 'unknown; not achieved',
         'evidence': 'Workload profiles describe hypothetical usage intensity. No defensible population fractions are established.',
         'remaining': 'Obtain applicable population evidence or retain an explicit unknown; scenario counts cannot establish user prevalence.',
         'files': ['usage-model.json']},
        {'id': 'timelines', 'request': 'Provide setup, daily-use, debugging and maintenance timelines',
         'status': 'scenario timelines authored; model-specific procedure validation incomplete',
         'evidence': f"{timeline_count} timelines and {coverage['summary']['scenario_action_instances']} action instances cover all four phases across the selected machine/profile scenarios.",
         'remaining': 'Reconcile remaining action applicability, conditional branches and unsupported controller procedures. These are analytical timelines, not recorded operator sessions.',
         'files': ['usage-model.json', 'allocation-coverage.json']},
        {'id': 'screen-importance', 'request': 'Transfer task demand to every individual screen and derive importance',
         'status': 'incomplete',
         'evidence': f"Composite ledger: {coverage['summary']['partial isolated route only']} states have some isolated route allocation; {coverage['summary']['no individual task allocation']} have none; {coverage['summary'].get('physical_reference_records', 0)} physical references are not applicable. Separately, {canonical['summary']['absent_tasks_with_partial_alternative_routes']} canonical task IDs absent from composite mappings have partial alternative routes; ledgers are never added. Complete individual screen scores: {complete_scores} of {len(scores)} scenario records.",
         'remaining': 'Finish applicable task routes, state identity/version checks, parent attention partitions and shared-encounter accounting before claiming complete scores. Functional-type proxies and partial route indices remain distinct.',
         'files': ['screen-allocation-pilot.json', 'allocation-coverage.json', 'canonical-allocation.json', 'canonical-coverage.json', 'scores.json']},
        {'id': 'html-presentation', 'request': 'Present the research in HTML under docs without reorganizing product interfaces',
         'status': ('loading and focused browser checks recorded; full source-fidelity acceptance incomplete' if browser_evidence else 'authored and structurally checked; rendered acceptance unverified'),
         'evidence': 'The offline atlas bundles catalog images, tasks, timelines, analytical scores, route citations and coverage tables. Product interfaces are outside this research change.' + (' ' + browser_evidence if browser_evidence else ''),
         'remaining': ('Verify source-image fidelity, remaining interactions and cache freshness beyond the recorded browser scopes. Loading and container geometry do not establish complete visual acceptance.' if browser_evidence else 'Perform permitted desktop/mobile rendering and interaction checks. Structural and source checks do not establish visual acceptance.'),
         'files': ['../panel-task-research.html', 'verify.py', 'browser-acceptance.json']},
    ]
    if hypothetical:
        from score_coverage import generate as generate_score_coverage
        score_coverage = generate_score_coverage(hypothetical)['summary']
        results = [row for scope in hypothetical['scopes'] for row in scope['results']]
        covered = {(row['interface_id'], row['screen_id']) for row in results}
        numeric = sum(row.get('score') is not None for row in results)
        importance = next(row for row in requirements if row['id'] == 'screen-importance')
        importance.update(
            status='Hypothetical individual-state estimates authored; empirical validation separate',
            evidence=(f"Separate canonical-only hypothetical model: {len(covered)} retained identities represented in "
                      f"{len(hypothetical['scopes'])} configuration/profile/phase/surface scopes; {numeric} numeric results; {hypothetical['summary']['status_counts'].get('unresolved', 0)} unresolved results. "
                      f"Across all authored scopes, {score_coverage['wholly_unscored_unresolved_keys']} identities have no numerical estimate or explicit zero anywhere ({score_coverage['wholly_unscored_unresolved_rows']} unresolved rows); {score_coverage['partly_scored_unresolved_keys']} other identities have estimates in some scopes and unresolved results in others ({score_coverage['partly_scored_unresolved_rows']} rows). Estimates in one scope do not resolve another. "
                      'Alias and physical-reference dispositions do not add screen demand. Legacy source-supported full scores remain unchanged.'),
            remaining='Reconcile applicable unresolved state participation and residual attention; preserve explicit documentary and source-purpose holds. Named-case ranges are analytical sensitivity, not confidence intervals. Focused rendering receipts apply only to their recorded surfaces; empirical usage remains unverified and is separate from the requested analytical estimates.',
            files=importance['files']+['hypothetical-results.json','hypothetical-method.md','all-screen-score-coverage.json','score_coverage.py'])
        gap_review=json.loads((folder/'phase-gap-review.json').read_text())
        names.append('phase-gap-review.json')
        canonical_timelines=[row for row in hypothetical['timelines'] if not row.get('source_model_id')]
        source_timelines=[row for row in hypothetical['timelines'] if row.get('source_model_id')]
        action_counts={}
        for timeline in canonical_timelines:
            for action in timeline['actions']:
                key=(action['task_id'],timeline['phase'])
                action_counts[key]=action_counts.get(key,0)+1
        for gap in gap_review['deferrals']:
            for phase in gap['missing_phase_models']:
                count=action_counts.get((gap['task_id'],phase),0)
                phase_reconciliation.append({'task_id':gap['task_id'],'phase':phase,'hypothetical_action_rows':count,
                                             'status':'analytical phase treatment authored' if count else 'not represented'})
        timeline_requirement=next(row for row in requirements if row['id']=='timelines')
        represented=sum(bool(row['hypothetical_action_rows']) for row in phase_reconciliation)
        timeline_requirement.update(
            status='Canonical-only analytical timelines authored; controller procedure validation separate',
            evidence=(f"{len(canonical_timelines)} canonical-only machine/profile/phase timelines; "
                      f"{sum(len(row['actions']) for row in canonical_timelines)} canonical action rows; {len(source_timelines)} source-specific replacement timelines. "
                      f"{represented} of {len(phase_reconciliation)} historical task/phase gaps now have analytical treatment, including explicit routine emergency nonuse. "
                      'The older composite timelines and partial source-route ledger remain separate alternatives.'),
            remaining='Retain the original ordered four-phase scenario lists alongside the separate canonical-only allocation inventory. Inventory order is not a prescribed operating sequence; authored phase shares and active-time estimates do not establish observed sessions, hazard-response frequencies or full controller procedures. Further procedure validation is separate from the analytical timeline deliverable.',
            files=timeline_requirement['files']+['hypothetical-results.json','hypothetical-phase-policy.json','phase-gap-review.json'])
        titles={(row['interface_id'],row['screen_id']):row['title'] for row in catalog['screens']}
        for output in hypothetical['scopes']:
            scope=output['scope']
            if (scope['phase']!='steady-state' or scope['user_profile_id']!='prototype'
                    or scope['attention_owner_id']!=scope['interface_id']
                    or any(row['machine_id']==scope['machine_id'] for row in examples)):
                continue
            rows=sorted((row for row in output['results'] if row.get('attention_minutes') is not None),key=lambda row:-row['attention_minutes'])
            total=sum(row['attention_minutes'] for row in rows)
            if not total:
                continue
            # Steady-state combines these phases over the same recurring horizon.
            audits=[row for row in hypothetical['accounting_audit']
                    if row['configuration_id']==scope['configuration_id']
                    and row['interface_id']==scope['interface_id']
                    and row['profile_id']==scope['user_profile_id']
                    and row['case_id']=='reference'
                    and row['phase'] in ('day-to-day','debugging','maintenance')]
            ui_budget=sum(row['ui_budget_minutes'] for row in audits)
            allocated=sum(row['allocated_attention_minutes'] for row in audits)
            unresolved=sum(row['unresolved_attention_minutes'] for row in audits)
            configuration=next(row for row in hypothetical['configurations']
                               if row['configuration_id']==scope['configuration_id'])
            examples.append({'machine_id':scope['machine_id'],'configuration_id':scope['configuration_id'],
                             'profile_id':scope['user_profile_id'],'phase':scope['phase'],
                             'largest_attention_state':titles[(rows[0]['interface_id'],rows[0]['screen_id'])],
                             'attention_minutes':rows[0]['attention_minutes'],
                             'ui_budget_minutes':ui_budget,
                             'allocated_attention_minutes':allocated,
                             'unresolved_attention_minutes':unresolved,
                             'allocated_share_of_ui_budget':allocated/ui_budget if ui_budget else None,
                             'eligible_state_count':len(configuration['eligible_state_ids']),
                             'numeric_state_count':len(rows),'top_state_count':min(5,len(rows)),
                             'top_five_share_of_allocated_surface_attention':sum(row['attention_minutes'] for row in rows[:5])/total,
                             'basis':'First retained compatible native configuration per family; analytical example, not representative sampling or cross-comparator ranking.'})
    if prevalence:
        requirement=next(row for row in requirements if row['id']=='prevalence')
        requirement['status']='Commonness research attempted; available evidence cannot rank workload profiles'
        requirement['evidence']=f"{len(prevalence['sources'])} primary-source pages screened with explicit population and usability decisions. None establishes the requested operator workload shares."
        requirement['remaining']='No numerical or ordinal profile prevalence is supported by the retained evidence. Keep respondent, establishment, shipment, job and machine-hour denominators distinct. Alternative hypothetical mixtures are sensitivity cases, not a population ranking; representative calibration is further research rather than a prerequisite for analytical estimates.'
        requirement['files'].extend(['profile-prevalence-evidence.json', 'completion_audit.py', 'test_prevalence_percentages.py'])
    if diary:
        requirement=next(row for row in requirements if row['id']=='frequency-duration')
        denominator=diary['denominators']
        requirement['evidence']+=f" Separate industrial additive-manufacturing diaries cover {denominator['operators']} operators at {denominator['facilities']} facilities and {denominator['measurements_total']} measurements. Reported work-time shares and daily ranges are retained without conversion into event durations, panel attention or profile weights."
        requirement['files'].extend(['industrial-am-diary-evidence.json', 'diary_evidence.py', 'test_industrial_diary.py'])
    if cnc:
        requirement=next(row for row in requirements if row['id']=='frequency-duration')
        requirement['evidence']+=' Separate CNC pilot covers one experienced operator and ten cycles per mode; 25 source task rows reconstruct projected 100-part totals. Automatic, on-site and remote categories remain distinct; no panel attention or profile weights are inferred.'
        requirement['files'].extend(['cnc-operator-time-evidence.json','cnc_time_evidence.py','test_cnc_time_evidence.py'])
    if waterjet:
        requirement=next(row for row in requirements if row['id']=='task-taxonomy')
        integrated=bool(hypothetical and hypothetical.get('source_model',{}).get('scenarios'))
        candidates=sum(row['disposition'].startswith('candidate') for row in waterjet['tasks'])
        requirement['evidence']+=f" Separate waterjet manual review: {len(waterjet['tasks'])} documented functions, four source-specific roots and four components of existing owners; numerical integration {'present as a separate assumed replacement world' if integrated else 'pending regeneration'}."
        documentary_states=sum(row['interface_id']=='waterjet-wazer-v7' for row in catalog['screens'])
        conditional_worlds=[row for row in (hypothetical or {}).get('configurations', [])
                            if row.get('interface_id')=='waterjet-wazer-v7' and row.get('conditional_world_id')]
        requirement['evidence']+=f" The retained waterjet catalogue has {documentary_states} documentary states; {len(conditional_worlds)} separate conditional attention world is authored. Documentary routes do not establish observed visits or attention."
        requirement['remaining']='Reconcile remaining model-specific source coverage and generic applicability. Independent replacement-world checks cover exclusive owners, component arithmetic, conserved active/panel/physical budgets, sensitivity cases and exported timelines; they do not validate the assumed numerical inputs. Eight reviewed functions and the retained documentary routes do not establish every possible operator activity or complete controller coverage.'
        requirement['files'].extend(['waterjet-task-review.json', 'verify_hypothetical.py', 'test_hypothetical_waterjet.py'])
    fluid_path = folder / 'cnc-fluid-analytical-scenarios.json'
    if fluid_path.exists():
        fluid = json.loads(fluid_path.read_text())
        entries = fluid['task_entries']
        frequency_rows = sum(len(profile['low_reference_high_per_30_calendar_days'])
                             for entry in entries for profile in entry['frequency_by_profile'].values())
        duration_rows = sum(len(profile['low_reference_high_ranges'])
                            for entry in entries for profile in entry['active_minutes_by_profile'].values())
        requirement = next(row for row in requirements if row['id'] == 'task-taxonomy')
        requirement['evidence'] += (f" Separate CNC-fluid analytical scenarios cover {len(entries)} tasks, "
                                    f"{frequency_rows} frequency values and {duration_rows} active-duration ranges. "
                                    'These are conditional analyst assumptions, not canonical demand owners, '
                                    'measured rates, panel-attention estimates or screen allocations.')
        requirement['files'].append(fluid_path.name)
        names.append(fluid_path.name)
    return {'scope': 'Original panel usage research objective; no narrowed completion definition.',
            'complete': False, 'requirements': requirements,
            'task_evidence_gaps': task_evidence,
            'analytical_state_model': hypothetical['summary'] if hypothetical else None,
            'conditional_examples': examples,
            'historical_phase_gap_reconciliation': phase_reconciliation,
            'waterjet_task_review': waterjet,
            'profile_prevalence_evidence': prevalence,
            'industrial_diary_evidence': diary,
            'cnc_operator_time_evidence': cnc,
            'families_without_any_individual_route_allocation': missing_families,
            'input_sha256': {name: hashlib.sha256((folder / name).read_bytes()).hexdigest() for name in names}}


def render(result):
    rows = []
    for requirement in result['requirements']:
        cells = [requirement['request'], requirement['status'], requirement['evidence'], requirement['remaining']]
        rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
    examples=[]
    for row in result.get('conditional_examples',[]):
        coverage=(f"{row['allocated_attention_minutes']:.2f} / {row['ui_budget_minutes']:.2f} min"
                  f" ({100*row['allocated_share_of_ui_budget']:.2f}%)"
                  if row['allocated_share_of_ui_budget'] is not None else 'No modeled UI budget')
        cells=[row['machine_id'],row['configuration_id'],row['largest_attention_state'],f"{row['attention_minutes']:.2f}",
               coverage,f"{row['unresolved_attention_minutes']:.2f}",
               f"{row['numeric_state_count']} / {row['eligible_state_count']}",
               f"{100*row['top_five_share_of_allocated_surface_attention']:.1f}% ({row['top_state_count']} states)"]
        examples.append('<tr>'+''.join('<td>'+html.escape(cell)+'</td>' for cell in cells)+'</tr>')
    conditional=('<details><summary>Conditional findings by machine family</summary><p>Prototype reference-case workload, recurring 30-day horizon, first retained compatible native configuration per family. These are explicit examples, not representative sampling or a universal ranking. Top-five shares exclude unresolved UI attention and external surfaces; allocated/UI-budget percentages include unresolved UI attention in the denominator. Allocation is conditional on authored task-to-state links, which may use reconstructed states; it is not observed screen use or verified native identity. A top-five share of 100% can simply mean that five or fewer states have numeric allocation. Largest attention in minutes is not the importance-score rank. Some machine families have no retained compatible controller example.</p><div style="overflow-x:auto"><table><thead><tr><th>Machine family</th><th>Configuration</th><th>Largest modeled attention state</th><th>Minutes / 30 days</th><th>Allocated / modeled UI budget</th><th>Unresolved UI minutes</th><th>Numeric / eligible states</th><th>Top five share of allocated surface attention</th></tr></thead><tbody>'+''.join(examples)+'</tbody></table></div></details>') if examples else ''
    prevalence=result.get('profile_prevalence_evidence')
    waterjet=result.get('waterjet_task_review')
    if waterjet:
        source=waterjet['source']
        task_rows=[]
        for task in waterjet['tasks']:
            cells=[task['title'],task['disposition'],task['phase_interpretation'],task['cadence_or_trigger'],task['ownership_limit'],f"Printed {task['printed_page']}; PDF {task['pdf_page']}"]
            task_rows.append('<tr>'+''.join('<td>'+html.escape(cell)+'</td>' for cell in cells)+'</tr>')
        conditional+='<details><summary>Waterjet task coverage: eight source-qualified ownership decisions</summary><p>WAZER User Manual V7.0: eight reviewed functions. Four distinct roots and four existing-owner components have a separate hypothetical WAZER replacement model. Do not add its budgets to generic worlds. This source-ownership table alone supplies no screen importance; the separate conditional attention configuration uses additional explicit analyst assumptions. Phases are analytical interpretations; prescribed runtime/cut cadences are not observed usage.</p><p><a href="panel-task-research/'+html.escape(source['local_path'],quote=True)+'">Read the offline manufacturer manual</a> · <a href="panel-task-research/waterjet-task-review.json" download>Inspect task decisions and source checksum</a></p><div style="overflow-x:auto"><table><thead><tr><th>Task</th><th>Inventory disposition</th><th>Phase interpretation</th><th>Documented cadence / trigger</th><th>Ownership limit</th><th>Source locator</th></tr></thead><tbody>'+''.join(task_rows)+'</tbody></table></div></details>'
    applicability=waterjet.get('generic_applicability_review') if waterjet else None
    if applicability:
        checks=[]
        for decision in applicability['decisions']:
            locator=(f"Printed {decision['printed_page']}; PDF {decision['pdf_page']}" if decision['pdf_page'] else 'No positive procedure locator established')
            checks.append('<tr>'+''.join('<td>'+html.escape(value)+'</td>' for value in (decision['task_id'],decision['status'],decision['finding'],locator))+'</tr>')
        conditional+='<details><summary>Waterjet generic-task applicability: two limited matches, three unresolved</summary><p>'+html.escape(applicability['scope'])+'</p><p>'+html.escape(applicability['manual_text_search'])+'</p><div style="overflow-x:auto"><table><thead><tr><th>Generic task</th><th>Source qualification</th><th>Boundary</th><th>Source locator</th></tr></thead><tbody>'+''.join(checks)+'</tbody></table></div></details>'
    if prevalence:
        source_rows=[]
        for source in prevalence['sources']:
            link='<a href="'+html.escape(source['url'],quote=True)+'">'+html.escape(source['publisher']+' — '+source['title'])+'</a>'
            if source.get('local_path'):
                link+=' · <a href="panel-task-research/'+html.escape(source['local_path'],quote=True)+'">Offline source</a>'
            cells=[source['edition'],source['observed_scope'],source['usable_claim'],source['reason']]
            source_rows.append('<tr><td>'+link+'</td>'+''.join('<td>'+html.escape(cell)+'</td>' for cell in cells)+'</tr>')
        quantitative=[]
        for finding in prevalence.get('quantitative_findings',[]):
            counts=[]
            for group in finding['groups']:
                cells=[group['label'],str(group['count']),f"{100*group['count']/finding['sample_size']:.1f}%"]
                counts.append('<tr>'+''.join('<td>'+html.escape(cell)+'</td>' for cell in cells)+'</tr>')
            quantitative.append('<h3>'+html.escape(finding['title'])+'</h3><p>'+html.escape(finding['basis'])+'</p><table><thead><tr><th>Reported category</th><th>Respondents</th><th>Share of this sample</th></tr></thead><tbody>'+''.join(counts)+'</tbody></table><p>'+html.escape(finding['limits'])+'</p>')
        quantitative.extend(render_reported_percentage_finding(finding) for finding in prevalence.get('reported_percentage_findings', []))
        conditional+='<details><summary>How common are the workload profiles? Primary-source checks</summary><p>'+html.escape(prevalence['decision_rule'])+'</p><p>This is an initial evidence screen, not an exhaustive literature review. No numerical population weights are established.</p>'+''.join(quantitative)+'<div style="overflow-x:auto"><table><thead><tr><th>Primary source</th><th>Edition / access</th><th>Population described</th><th>Usable finding</th><th>Why it cannot supply profile weights</th></tr></thead><tbody>'+''.join(source_rows)+'</tbody></table></div></details>'
    return '<!-- completion-audit:start --><section class="findings"><h2>Progress against the complete research request</h2><p>Analytical modeling, empirical evidence and rendered acceptance are separate. Hypothetical state estimates use declared assumptions; they do not establish observed behavior, population prevalence or visual acceptance. The requirement audit records each remaining boundary.</p>'+conditional+'<details><summary>Requirement-by-requirement evidence and remaining work</summary><div style="overflow-x:auto"><table><thead><tr><th>Requested result</th><th>Current status</th><th>Evidence</th><th>Remaining work</th></tr></thead><tbody>' + ''.join(rows) + '</tbody></table></div></details><p><a href="panel-task-research/completion-audit.json" download>Inspect the requirement audit and input hashes</a></p></section><!-- completion-audit:end -->'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument('--verify-only', action='store_true')
    modes.add_argument('--data-only', action='store_true',
                       help='Update audit JSON without reading or changing historical HTML')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    output = folder / 'completion-audit.json'
    document = folder.parent / 'panel-task-research.html'
    result = generate()
    rendered = render(result) if not args.data_only else None
    text = document.read_text() if not args.data_only else None
    if args.verify_only:
        assert json.loads(output.read_text()) == result, 'Requirement audit is stale'
        assert rendered in text, 'Requirement audit presentation is stale'
    else:
        output.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
        if args.data_only:
            pass  # Publication is appended separately so historical chapters stay intact.
        elif '<!-- completion-audit:start -->' in text:
            text, count = re.subn(r'<!-- completion-audit:start -->.*?<!-- completion-audit:end -->', lambda match: rendered, text, count=1, flags=re.S)
            assert count == 1, 'Live requirement audit section was not found'
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', rendered + '<main id="research-app">')
        if not args.data_only:
            document.write_text(text)
    print(json.dumps({'type': 'result', 'requirements_audited': len(result['requirements']), 'complete': False,
                      'families_without_routes': result['families_without_any_individual_route_allocation']}))


if __name__ == '__main__':
    main()
