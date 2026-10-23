(() => {
  'use strict';
  const data = window.PANEL_RESEARCH;
  const app = document.getElementById('research-app');
  if (!app) return;
  const el = (tag, attrs = {}, ...children) => {
    const node = document.createElement(tag);
    for (const [key, value] of Object.entries(attrs)) {
      if (key.startsWith('on')) node.addEventListener(key.slice(2), value);
      else if (key === 'class') node.className = value;
      else if (value !== undefined && value !== null) node.setAttribute(key, String(value));
    }
    for (const child of children.flat(Infinity)) {
      if (child !== undefined && child !== null) node.append(child instanceof Node ? child : document.createTextNode(String(child)));
    }
    return node;
  };
  if (!data || !data.catalog) { app.append(el('p', {role:'alert'}, 'Research data is unavailable. Keep this document with its sibling asset folder.')); return; }
  const catalog = data.catalog;
  const task_data = data.tasks || {};
  const usage = data.usage || {};
  const screens = catalog.screens || [];
  const types = new Map((catalog.categories || []).flatMap(c => c.types.map(t => [t.id, {...t, category:c.title}])));
  const screen_by_key = new Map(screens.map(s => [`${s.interface_id}/${s.screen_id}`, s]));
  const classification_reviews = new Map((data.classification_review?.screens || []).map(row => [`${row.interface_id}/${row.screen_id}`, row]));
  function classification_caveat(review){
    const effective=review?.effective_purpose_review;
    if(effective?.status==='resolved' && !effective.errors?.length) return null;
    const historical=(review?.individual_review_records || []).filter(row=>row.verdict==='uncertain').map(row=>row.reason);
    const reasons=effective?.status==='uncertain' ? (effective.active_uncertainty_reasons || historical) : historical;
    const diagnostics=effective?.errors || [];
    const messages=[...new Set([...reasons,...diagnostics])];
    const label=effective?.status==='not-applicable' ? 'Historical classification review (screen purpose inapplicable)' : 'Functional classification uncertain';
    return messages.length ? `${label}: ${messages.join('; ')}` : null;
  }
  const entity_kind = record => record.entity_kind || 'screen-state';
  const is_reference = record => entity_kind(record) === 'physical-reference';
  const entity_label = record => is_reference(record) ? 'Physical reference' : entity_kind(record) === 'screen-state' ? 'Screen-state candidate' : `Other operational entity: ${entity_kind(record)}`;
  const review_label = record => `Entity review: ${record.entity_kind_review_status || 'legacy-unverified'}`;
  const entity_counts = records => {
    const references = records.filter(is_reference).length;
    const candidates = records.filter(record => entity_kind(record) === 'screen-state').length;
    return `${records.length.toLocaleString()} retained records · ${candidates.toLocaleString()} screen-state candidates · ${references.toLocaleString()} physical references · ${(records.length-references-candidates).toLocaleString()} other operational entities`;
  };
  const entity_badges = record => el('span',{class:'entity-badges'},el('span',{class:'image-kind'},entity_label(record)),el('span',{class:'image-kind'},review_label(record)));
  const functional_label = record => is_reference(record) ? 'Historical functional type: inapplicable to physical reference' : `Functional type: ${types.get(record.type_id)?.title || record.type_id}`;

  const machine_labels = new Map((usage.machines || []).map(m => [m.id,m.label]));
  const profile_labels = new Map((usage.user_profiles || []).map(p => [p.id,p.label]));
  const format_number = value => typeof value === 'number' && Number.isFinite(value) ? new Intl.NumberFormat('en', {maximumFractionDigits:2}).format(value) : value == null ? 'Not estimated' : String(value);
  const range = value => Array.isArray(value) ? value.map(format_number).join('–') : format_number(value);
  /** Keep allocated contributions distinct from complete demand when owners remain unknown. */
  function hypothetical_metric_text(result,field){
    const complete=range(result[field]);
    const allocated=result[`allocated_${field}`];
    return result.owner_coverage_complete===false && allocated!=null
      ? `${complete}; allocated contribution only: ${range(allocated)} (owner coverage incomplete)`
      : complete;
  }
  /** Normalize each complete phase dimension independently; unknown data is never zero. */
  function relative_task_shares(rows){
    const result=rows.map(()=>({}));
    for(const field of ['occurrences','active_minutes','ui_minutes']){
      const values=rows.map(row=>row[field]);
      const valid=values.every(value=>typeof value==='number'&&Number.isFinite(value)&&value>=0);
      const maximum=valid?values.reduce((largest,value)=>Math.max(largest,value),0):0;
      // Scaling keeps finite, very large workloads from overflowing the denominator.
      const total=maximum>0?values.reduce((sum,value)=>sum+value/maximum,0):0;
      result.forEach((row,index)=>{row[field]=total>0?(values[index]/maximum)/total:null;});
    }
    return result;
  }
  /** Project one jointly selected reference case, rather than multiplying marginal bounds. */
  function reference_task_metrics(action){
    const valid=value=>typeof value==='number'&&Number.isFinite(value)&&value>=0;
    // Conditional worlds export joint receipts; their marginal display ranges cannot reconstruct a joint case.
    if(Object.hasOwn(action,'reference_metrics')){
      const metrics=action.reference_metrics;
      return Object.fromEntries(['occurrences','active_minutes','ui_minutes'].map(field=>[field,valid(metrics?.[field])?metrics[field]:null]));
    }
    const frequency=action.frequency?.[1],duration=action.active_minutes?.[1],fraction=action.panel_fraction?.[1];
    const active=valid(frequency)&&valid(duration)?frequency*duration:null;
    const active_minutes=valid(active)?active:null;
    return {occurrences:valid(frequency)?frequency:null,active_minutes,
      ui_minutes:active_minutes!==null&&valid(fraction)&&fraction<=1?active_minutes*fraction:null};
  }
  function select_hypothetical_timelines(timelines,configuration,phase,profile){
    if(!configuration)return [];
    const world=configuration.conditional_world_id;
    return timelines.filter(t=>t.machine_id===configuration.machine_id&&
      (world?t.conditional_world_id===world:!t.source_model_id&&!t.conditional_world_id)&&
      (!profile||t.profile_id===profile)&&(phase==='steady-state'?t.phase!=='setup':t.phase===phase));
  }
  const share_label=value=>value==null?'Not estimated':`${format_number(100*value)}%`;
  const pretty = value => typeof value === 'string' ? value : JSON.stringify(value, null, 2);
  const disclosure = (title, value) => el('details', {class:'evidence'}, el('summary',{},title), el('pre',{},pretty(value)));
  const note = text => el('p',{class:'research-note'},text);
  const title = (heading, description) => el('header',{class:'section-heading'},el('h2',{},heading),el('p',{},description));
  const select = (label, options, changed) => {
    const input=el('select',{'aria-label':label},options.map(([value,text])=>el('option',{value},text)));
    input.addEventListener('change',()=>changed(input.value));
    return el('label',{class:'field'},el('span',{},label),input);
  };
  const search = (label, changed) => {
    const input=el('input',{type:'search',placeholder:label,'aria-label':label}); let timer;
    input.addEventListener('input',()=>{clearTimeout(timer);timer=setTimeout(()=>changed(input.value.toLowerCase().trim()),180);});
    return el('label',{class:'field search-field'},el('span',{},label),input);
  };
  const table = (headers, rows) => el('div',{class:'table-scroll',tabindex:'0','aria-label':'Scrollable data table'},el('table',{},el('thead',{},el('tr',{},headers.map(x=>el('th',{scope:'col'},x)))),el('tbody',{},rows.map(row=>el('tr',{},row.map(cell=>el('td',{},cell)))))));
  const dialog = el('dialog', {class:'image-dialog','aria-label':'Full-size research image'});
  const dialog_body = el('div',{class:'dialog-content'});
  dialog.append(dialog_body); document.body.append(dialog);
  dialog.addEventListener('click',event=>{if(event.target===dialog || event.target.tagName==='IMG')dialog.close();});
  let image_opener = null;
  dialog.addEventListener('close',()=>{
    const opener=image_opener;
    image_opener=null;
    if(opener?.isConnected)opener.focus({preventScroll:true});
  });
  const open_image = (screen, opener=document.activeElement) => {
    image_opener=opener;
    const image=screen.image || {};
    dialog_body.replaceChildren(el('button',{type:'button',class:'dialog-close',onclick:()=>dialog.close()},'Close image'),el('h2',{},screen.title),el('p',{},image.caption_prefix || image.type || 'Source image'),el('img',{src:image.src,alt:image.alt || screen.title}),el('p',{},`${screen.interface_id} / ${screen.screen_id}`),el('p',{},image.locator || ''),image.note ? note(image.note) : null);
    dialog.showModal();
  };
  // Chapter figures are authored outside the generated catalogue. Native buttons
  // supply Enter/Space activation and keep existing linked/button images intact.
  document.querySelectorAll('.chapter img').forEach(image=>{
    if(image.closest('a,button,dialog') || app.contains(image))return;
    const chapter=image.closest('.chapter');
    const caption=image.closest('figure')?.querySelector('figcaption')?.textContent?.trim() || '';
    const heading=image.alt || caption || 'Research chapter figure';
    const button=el('button',{type:'button',class:'chapter-image-open',
      'aria-label':`Open full-size image: ${heading}`,
      onclick:event=>open_image({title:heading,interface_id:'Research chapter',screen_id:chapter.id || 'figure',
        image:{src:image.currentSrc || image.src,alt:image.alt || heading,
          caption_prefix:'Documentary chapter figure',locator:caption}},event.currentTarget)});
    image.replaceWith(button);
    button.append(image);
  });
  const screen_card = screen => {
    const image = screen.image || {};
    const available = image.src && image.status !== 'missing';
    const figure=el('figure',{class:'screen-figure'},available ? el('button',{type:'button',class:'image-open','aria-label':`Open full-size image: ${screen.title}`,onclick:()=>open_image(screen)},el('img',{src:image.src,alt:image.alt || screen.title,loading:'lazy',decoding:'async'})) : el('div',{class:'missing-image'},'No source image available'),el('figcaption',{},el('strong',{},screen.title),el('span',{class:image.type==='reconstruction'?'reconstruction':'image-kind'},image.caption_prefix || image.type || 'Image kind unspecified'),el('span',{},screen.interface_id),el('code',{},screen.screen_id)));
    const caveat=classification_caveat(classification_reviews.get(`${screen.interface_id}/${screen.screen_id}`));
    return el('article',{class:'screen-card'},figure,entity_badges(screen),caveat ? note(caveat) : null,el('p',{},functional_label(screen)),disclosure('Evidence and classification',{entity_kind:entity_kind(screen),entity_kind_review_status:screen.entity_kind_review_status || 'legacy-unverified',entity_kind_reason:screen.entity_kind_reason,entity_kind_evidence:screen.entity_kind_evidence,attention_surface:screen.attention_surface,current_type_id:screen.type_id,functional_type_applicable:!is_reference(screen),classification_review:classification_reviews.get(`${screen.interface_id}/${screen.screen_id}`),image,evidence:screen.evidence,confidence:screen.confidence,rationale:screen.rationale,features:screen.features,conditions:screen.conditions}));
  };
  const navigation = el('nav',{class:'research-tabs','aria-label':'Research sections'});
  const content = el('section',{class:'research-content',id:'research-panel',role:'tabpanel',tabindex:'-1'});
  const intro=el('div',{class:'atlas-intro'},el('h1',{},'From machine screens to operator work'),el('p',{},'An evidence atlas and an explicit scenario model. Browse recorded panels, trace user tasks, then compare the attention those tasks ask of an interface.'),el('p',{class:'scope-line'},`${entity_counts(screens)}. ${catalog.categories.length} functional categories · ${types.size} functional types. Legacy-unverified candidates have not received individual entity acceptance. Usage ranges are model assumptions, not observed behavior.`));
  app.append(intro,navigation,content);

  function render_catalog() {
    let query='', machine='';
    const body=el('div');
    const controls=el('div',{class:'filters'},search('Search screens, labels or controller',v=>{query=v;draw();}),select('Machine family',[['','All researched machines'],...Array.from(new Set(screens.map(s=>s.machine_type))).sort().map(x=>[x,x])],v=>{machine=v;draw();}));
    content.append(title('Research catalogue','Every recorded node is retained. Screen-state candidates and other operational entities are grouped by functional type; physical references appear separately because their historical type is inapplicable. Entity review status is separate from functional classification and visual acceptance.'),controls,body);
    function draw() {
      const filtered=screens.filter(s=>(!machine||s.machine_type===machine)&&(!query||`${s.title} ${s.screen_id} ${s.interface_id} ${(s.features||[]).join(' ')}`.toLowerCase().includes(query)));
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${entity_counts(filtered)} match, out of ${screens.length.toLocaleString()} retained records.`));
      for(const category of catalog.categories){
        const in_category=filtered.filter(s=>!is_reference(s)&&s.category_id===category.id);if(!in_category.length)continue;
        const section=el('section',{class:'category-block'},el('h3',{},category.title,el('span',{class:'count'},in_category.length)));
        for(const type of category.types){
          const items=in_category.filter(s=>s.type_id===type.id);if(!items.length)continue;
          const gallery=el('div',{class:'screen-gallery'});let shown=0;
          const more=el('button',{class:'load-more',type:'button'});
          const render_more=()=>{const next=items.slice(shown,shown+24);gallery.append(...next.map(screen_card));shown+=next.length;more.textContent=`Show next ${Math.min(24,items.length-shown)} images (${shown} of ${items.length} shown)`;more.hidden=shown>=items.length;};
          more.addEventListener('click',render_more);
          const details=el('details',{class:'type-disclosure'},el('summary',{},el('span',{},type.title),el('span',{class:'count'},`${items.length} operational records`)),el('p',{class:'type-definition'},type.definition),gallery,more);
          details.addEventListener('toggle',()=>{if(details.open&&!shown)render_more();});section.append(details);
        }
        body.append(section);
      }
      const references=filtered.filter(is_reference);
      if(references.length)body.append(el('section',{class:'category-block'},el('h3',{},'Physical references',el('span',{class:'count'},references.length)),note('Retained evidence of physical controls or hardware. Historical functional types do not apply; these entries are excluded from screen attention and score allocation.'),el('div',{class:'screen-gallery'},references.map(screen_card))));
      const ungrouped=filtered.filter(s=>!is_reference(s)&&!catalog.categories.some(c=>c.id===s.category_id&&c.types.some(t=>t.id===s.type_id)));
      if(ungrouped.length)body.append(el('section',{class:'category-block'},el('h3',{},'Operational records without a current functional group'),el('div',{class:'screen-gallery'},ungrouped.map(screen_card))));
      if(!filtered.length)body.append(note('No retained record matches these filters. Clear the search or select all machines.'));
    }draw();
  }

  /** Keep absent phase evidence visible without implying nonuse. */
  function task_phase_label(task){
    if(task.phase_status==='unknown')return 'Unknown — no workflow phase established';
    return (task.phases||[]).join(', ') || 'Unspecified — evidence status missing';
  }

  /** Read existing task-only assumptions without inventing an interactive-attention share. */
  function fluid_task_scenario_rows(document,task_id){
    if(!document)return [];
    const entries=(document.task_entries||[]).filter(entry=>entry.id===task_id);
    if(!entries.length)return [];
    if(entries.length!==1)throw new Error('Ambiguous separate task estimate');
    const entry=entries[0],rows=[];
    const valid=value=>typeof value==='number'&&Number.isFinite(value)&&value>=0;
    for(const profile_id of Object.keys(document.profiles||{})){
      const frequencies=entry.frequency_by_profile?.[profile_id]?.low_reference_high_per_30_calendar_days;
      const durations=entry.active_minutes_by_profile?.[profile_id]?.low_reference_high_ranges;
      if(!Array.isArray(frequencies)||frequencies.length!==3||!Array.isArray(durations)||durations.length!==3)
        throw new Error('Incomplete separate task estimate');
      for(const [index,workload_case] of ['low','reference','high'].entries()){
        const frequency=frequencies[index],active_minutes=durations[index];
        if(!valid(frequency)||!Array.isArray(active_minutes)||active_minutes.length!==2||
           !active_minutes.every(valid)||active_minutes[0]>active_minutes[1])
          throw new Error('Invalid separate task estimate');
        rows.push({profile_id,workload_case,frequency,active_minutes:[...active_minutes],
          panel_fraction:null,screen_importance:null});
      }
    }
    if(rows.length!==9)throw new Error('Separate task estimate requires three declared profiles');
    return rows;
  }

  function render_tasks(){
    let query='', machine='';const body=el('div');const tasks=task_data.tasks || [];
    const canonical_models=new Map((data.supplemental?.canonical_task_models||[]).map(model=>[model.task_id,model]));
    function separate_fluid_model(task){
      const document=data.fluid_task_scenarios;
      let rows;
      try{rows=fluid_task_scenario_rows(document,task.id);}
      catch{return el('p',{role:'alert'},'Separate analytical estimates are unavailable because their data failed validation. Frequency, duration and panel attention are not inferred.');}
      if(!rows.length)return null;
      const entry=document.task_entries.find(entry=>entry.id===task.id);
      return el('section',{class:'separate-fluid-task-model'},el('h4',{},'Separate CNC-fluid analytical estimates'),
        note('Existing analyst assumptions, not measured behavior or manufacturer intervals. These estimates are separate from canonical task owners and composite timelines; do not add their budgets together. Panel attention and screen importance remain unknown, not zero.'),
        el('p',{},`Applies only to: ${entry.proposed_applicability}`),
        el('p',{},`Frequency rule: ${entry.frequency_formula}`),
        table(['User profile','Workload case','Task occurrences / 30 calendar days','Active human minutes / task episode','Panel fraction'],
          rows.map(row=>[profile_labels.get(row.profile_id)||row.profile_id,row.workload_case,
            String(row.frequency),range(row.active_minutes),'Unknown — not estimated'])),
        note(document.integration_constraints?.episode_interpretation||'Task occurrences are not service visits.'),
        note(document.time_method),disclosure('Task-specific evidence, conditions and estimate provenance',entry),
        disclosure('Shared service opportunities and non-additive ownership',document.overlap_ledger));
    }
    function canonical_model(task){
      const model=canonical_models.get(task.id);
      if(!model)return separate_fluid_model(task)||note('No supplemental task-unit frequency model or separate analytical estimate is available for this task. Frequency and duration remain unknown.');
      return el('section',{class:'canonical-task-model'},el('h4',{},'Task-unit frequency and time model'),note('Alternative decomposition: do not add this task-unit ledger to a composite timeline that already covers the same work. Replace/decompose that composite, or use this ledger exclusively. All ranges below are analyst assumptions, not observed behavior or recommended maintenance intervals.'),el('p',{},`Trigger: ${model.trigger || 'Unspecified'}. Phase: ${model.phase || 'Unspecified'}.`),el('p',{class:'model-machines'},`Applicable machine IDs: ${(model.machine_ids||[]).join(', ')}`),table(['User profile','Occurrences / 30 days','Active minutes / event','Panel fraction','Count / commissioning episode'],Object.entries(model.profiles||{}).map(([profile,values])=>[profile_labels.get(profile)||profile,range(values.frequency),range(values.minutes),range(values.panel_fraction),values.commissioning_episode_count==null?'Not a commissioning episode':range(values.commissioning_episode_count)])),el('p',{},model.rationale || ''),el('p',{class:'model-basis'},model.basis || 'Basis unspecified'),model.machine_profile_overrides?disclosure('Per-machine and profile overrides — replace baseline values',model.machine_profile_overrides):note('No machine-specific override is recorded; baseline estimates remain conditional on supported features.'),disclosure('Normalization and aggregation assumptions',{normalization:model.normalization,aggregation_rule:model.aggregation_rule}));
    }
    content.append(title('What operators need to do','A task is a user goal with a completion outcome. Physical handling and work away from the panel remain visible, even when no screen represents them.'),note('Modelled tasks include an alternative task-unit ledger for three user profiles. Tasks without a model retain unknown frequency and duration. These estimates must not be summed with the composite timelines on the Profiles & timelines tab; they are a different decomposition of the same work.'),el('div',{class:'filters'},search('Search tasks and outcomes',v=>{query=v;draw();}),select('Task machine family',[['','All machine families'],...Array.from(new Set(tasks.flatMap(t=>t.machine_types||[]))).sort().map(x=>[x,x])],v=>{machine=v;draw();})),body);
    function draw(){
      const matches=tasks.filter(t=>(!machine||(t.machine_types||[]).includes(machine))&&(!query||`${t.title} ${t.description} ${(t.outcomes||[]).join(' ')}`.toLowerCase().includes(query)));
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${matches.length} of ${tasks.length} tasks match.`));
      for(const category of task_data.categories||[]){const group=matches.filter(t=>t.category_id===category.id);if(!group.length)continue;
        body.append(el('section',{class:'category-block'},el('h3',{},category.title),...group.map(t=>el('details',{class:'task-row'},el('summary',{},el('span',{},t.title),el('span',{class:'basis'},t.basis || 'Basis unspecified')),el('p',{},t.description),el('dl',{class:'key-values'},el('dt',{},'Machines'),el('dd',{},(t.machine_types||[]).join(', ')),el('dt',{},'Phases'),el('dd',{},task_phase_label(t)),el('dt',{},'Interaction'),el('dd',{},t.interaction_mode || 'Unspecified'),el('dt',{},'Safety significance'),el('dd',{},t.safety_critical?'Safety-critical task; assess with the machine manual':'No criticality claim recorded')),canonical_model(t),disclosure('Completion, prerequisites and evidence',t)))));
      }
    }draw();content.append(disclosure('Task taxonomy method and remaining gaps',{methodology:task_data.methodology,gaps:task_data.gaps}),disclosure('Manufacturer frequency anchors',task_data.documented_frequency_anchors||[]),disclosure('Manufacturer duration anchors',task_data.documented_duration_anchors||[]));
  }

  function render_usage(){
    const scenarios=usage.scenarios||[];let selected=scenarios[0]?.id;const body=el('div');
    content.append(title('Profiles and use timelines','Compare commissioning, everyday work, diagnosis and maintenance. These are explicit workload envelopes. Profile population shares are unknown.'),note(usage.population_prevalence?.reason || 'No representative survey establishes population shares.'),el('div',{class:'profile-grid'},...(usage.user_profiles||[]).map(p=>el('article',{class:'profile'},el('h3',{},p.label),el('p',{},`${range(p.sessions)} sessions per 30 days; ${range(p.jobs_per_session)} jobs per session.`),el('p',{},`Population prevalence: ${p.prevalence==null?'unknown':range(p.prevalence)}`),disclosure('Profile assumptions',p)))),select('Machine and user scenario',scenarios.map(s=>[s.id,`${machine_labels.get(s.machine_id)||s.machine_id} — ${profile_labels.get(s.user_profile_id)||s.user_profile_id}`]),v=>{selected=v;draw();}),body);
    function draw(){const s=scenarios.find(x=>x.id===selected);body.replaceChildren();if(!s){body.append(note('No scenario data available.'));return;}
      body.append(el('div',{class:'scenario-summary'},el('h3',{},`${machine_labels.get(s.machine_id)||s.machine_id} / ${profile_labels.get(s.user_profile_id)||s.user_profile_id}`),el('p',{},`${range(s.sessions_per_30_days)} sessions; ${range(s.jobs_per_30_days)} jobs per 30 calendar days.`),note(s.assumption_status || 'Analyst scenario, not observed use.')));
      for(const [phase,rows] of Object.entries(s.timelines||{})){
        const name={setup:'Setup / commissioning episode','day-to-day':'Day-to-day use',daily:'Day-to-day use',day_to_day:'Day-to-day use',debugging:'Debugging problems',maintenance:'Maintenance'}[phase]||phase.replaceAll('_',' ');
        body.append(el('section',{class:'timeline-phase'},el('h3',{},name),phase==='setup'?note('Setup is a separate commissioning episode. The monthly range includes months with or without setup; it is not automatically amortized into steady-state use.'):null,table(['Step / task','Trigger','Active minutes / occurrence','Occurrences / 30 days','Relative frequency in phase','Panel fraction','Evidence / details'],rows.map((r,i)=>[el('div',{},el('strong',{},`${r.sequence||i+1}. ${r.task_label||r.task_id}`),el('code',{},r.task_id)),r.trigger||'Unspecified',range(r.active_minutes_per_occurrence),phase==='setup'?el('div',{},`${range(r.occurrences_per_30_days)} monthly`,el('small',{},`${range(r.occurrences_per_commissioning_episode)} per commissioning episode`)):range(r.occurrences_per_30_days),typeof r.relative_occurrence_share_within_phase_midpoint==='number'?`${format_number(100*r.relative_occurrence_share_within_phase_midpoint)}% midpoint share`:'Not estimated',range(r.panel_fraction_range),disclosure('Inspect timeline assumptions',r)]))));
      }body.append(disclosure('Complete scenario record',s));
    }draw();content.append(disclosure('Units and denominator definitions',usage.units||{}),disclosure('Manufacturer cadence anchors',usage.documented_cadence_anchors||[]));
  }

  function render_importance(){
    const scores=data.scores||[];let machine='',profile='',query='',sort='score',direction=-1,page=0;const size=80;const body=el('div');
    const phases=Array.from(new Set(scores.map(s=>s.phase).filter(Boolean)));
    let phase=phases.includes('steady-state')?'steady-state':phases[0]||'';
    const integration=data.summary?.task_model_integration;
    content.append(note(`Task integration: ${integration?pretty(integration):'Composite timeline tasks plus supplemental task units not already represented in that phase; canonical task mappings exclude duplicates.'} Physical tasks with panel fraction zero contribute no panel attention. Individual screen variants inherit conditional functional-type proxies, not independently measured usage.`));
    const machines=Array.from(new Set(scores.map(s=>s.machine_id).filter(Boolean)));const profiles=Array.from(new Set(scores.map(s=>s.profile_id).filter(Boolean)));
    const phase_options=phase?[[phase,phase==='setup'?'Setup / commissioning episode':'Steady-state / 30 days'],...phases.filter(p=>p!==phase).map(p=>[p,p==='setup'?'Setup / commissioning episode':'Steady-state / 30 days']),['','Both phases (separate records)']]:[['','Phase unspecified']];
    content.append(title('Scenario interaction demand','Scores allocate modelled task visits and panel attention to functional screen types. Eligible screen-state candidates inherit conditional functional-type context; physical references remain excluded with a reason; visits are not measured or independently allocated to every controller variant.'),note('A screen score applies only if that machine, feature and user workflow are relevant. Type-level visits repeated across several catalogue variants must not be added together. Missing mapping stays unscored, never zero; safety consequence remains separate from frequency.'),note('Scores compare screens within a machine/user/phase scenario. “All scenarios” lists separate records; it does not estimate a population-weighted average. Setup is a commissioning episode and stays separate from 30-day steady-state use. Score and rank ranges cover nine tested cases only; they are not exhaustive bounds or statistical confidence intervals. Individual screen scores remain unresolved; the index shown is functional-type context.'),el('div',{class:'filters'},select('Usage phase',phase_options,v=>{phase=v;page=0;draw();}),select('Machine scenario',[['','All scenarios (separate records)'],...machines.map(m=>[m,machine_labels.get(m)||m])],v=>{machine=v;page=0;draw();}),select('User profile',[['','All user profiles'],...profiles.map(p=>[p,profile_labels.get(p)||p])],v=>{profile=v;page=0;draw();}),search('Search importance rows',v=>{query=v;page=0;draw();}),select('Sort rows',[['score','Functional-type demand index'],['visits','Interaction budget proxy'],['panel_minutes','Panel minutes'],['title','Screen title']],v=>{sort=v;page=0;draw();}),el('button',{type:'button',onclick:()=>{direction*=-1;draw();}},'Reverse sort')),body);
    function draw(){let rows=scores.filter(s=>(!phase||s.phase===phase)&&(!machine||s.machine_id===machine)&&(!profile||s.profile_id===profile)&&(!query||`${s.interface_id} ${s.screen_id} ${screen_by_key.get(`${s.interface_id}/${s.screen_id}`)?.title||''} ${s.type_id}`.toLowerCase().includes(query)));
      rows.sort((a,b)=>{const value=x=>sort==='title'?(screen_by_key.get(`${x.interface_id}/${x.screen_id}`)?.title||x.screen_id):Array.isArray(x[sort])?(x[sort][0]+x[sort][1])/2:x[sort];const av=value(a),bv=value(b);if(av==null&&bv==null)return 0;if(av==null)return 1;if(bv==null)return -1;return direction*(typeof av==='string'?av.localeCompare(bv):av-bv);});
      const max_page=Math.max(0,Math.ceil(rows.length/size)-1);page=Math.min(page,max_page);
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${rows.length.toLocaleString()} scenario-record rows. Showing ${rows.length?page*size+1:0}–${Math.min((page+1)*size,rows.length)}. Unscored records sort last.`),table(['Screen / controller','Inherited functional type','Machine / profile / phase','Type demand / tested sensitivity','Interaction budget / phase','Type panel minutes / phase','Criticality / derivation'],rows.slice(page*size,(page+1)*size).map(s=>{const screen=screen_by_key.get(`${s.interface_id}/${s.screen_id}`);return [el('div',{},el('strong',{},screen?.title||s.screen_id),el('small',{},s.interface_id),el('code',{},s.screen_id),screen?entity_badges(screen):null),screen&&is_reference(screen)?'Historical type inapplicable':types.get(s.type_id)?.title||s.type_id,el('div',{},machine_labels.get(s.machine_id)||s.machine_id,el('small',{},profile_labels.get(s.profile_id)||s.profile_id),el('small',{},s.phase==='setup'?'Per commissioning episode':'Per 30 days')),s.score==null?el('div',{class:'unscored'},el('strong',{},'Unscored'),el('small',{},s.unscored_reason||'No scenario estimate is available.')):el('div',{},el('strong',{class:'score-value'},range(s.score)),s.score_low!=null&&s.score_high!=null?el('small',{},`Tested score range ${range([s.score_low,s.score_high])}`):null,s.rank_low!=null&&s.rank_high!=null?el('small',{},`Tested rank range ${range([s.rank_low,s.rank_high])}`):null),range(s.visits),range(s.panel_minutes),el('div',{},s.critical==null?'Not classified':`Consequence: ${pretty(s.critical)}`,disclosure('Task mappings and score basis',s))];})),el('div',{class:'pagination'},el('button',{type:'button',disabled:page===0?'disabled':null,onclick:()=>{page--;draw();}},'Previous rows'),el('span',{},`Page ${page+1} of ${max_page+1}`),el('button',{type:'button',disabled:page>=max_page?'disabled':null,onclick:()=>{page++;draw();}},'Next rows')));
      if(!scores.length)body.append(note('No importance records are available. The catalogue remains accessible; no scores have been invented.'));
    }draw();content.append(disclosure('Importance formula, criticality and sensitivity',usage.importance_model||{}));
  }

  function render_method(){
    const sensitivity=usage.importance_model?.sensitivity;
    content.append(title('Sensitivity coverage','The implemented model and proposed analyses are distinct.'),note(`Implemented: ${sensitivity?.implemented || 'See the scoring record for the exact implemented calculation.'}`),note(`Not implemented: ${sensitivity?.not_implemented || 'No additional sensitivity results are established beyond those explicitly present in the scoring record.'}`));
    content.append(el('h3',{},'How task models are combined'),note(data.summary?.task_model_integration?pretty(data.summary.task_model_integration):'Composite timelines supply the initial phase task list. Supplemental canonical tasks contribute only where that task is not already represented in the same phase. The canonical ledger is not added wholesale.'),note('Physical work with panel fraction zero remains part of user work but contributes no panel attention. Null scores retain missing-mapping or applicability reasons; they do not mean an observed zero-use screen.'));
    content.append(title('Method, evidence and limits','The screen inventory is recorded evidence. Task synthesis is interpretation. Numeric use patterns are scenario assumptions unless a source explicitly establishes an interval or duration.'),el('div',{class:'method-grid'},el('article',{},el('h3',{},'Recorded'),el('p',{},'Screen identities, documented controls, source images, page locators and manufacturer instructions. Reconstructions are explicitly marked.')),el('article',{},el('h3',{},'Inferred'),el('p',{},'Functional taxonomy, tasks and links between tasks and screens. A screen proves that a function exists in that controller, not that all users use it.')),el('article',{},el('h3',{},'Modelled'),el('p',{},'Profile workloads, task durations, occurrence ranges and screen attention. These ranges are not survey estimates or confidence intervals.'))),disclosure('Catalogue coverage and reconciliation',catalog.coverage),disclosure('Catalogue limitations',catalog.limitations),disclosure('Task methodology and gaps',{methodology:task_data.methodology,gaps:task_data.gaps}),disclosure('Population prevalence: unknown',usage.population_prevalence),disclosure('Scoring model and sensitivity',usage.importance_model),disclosure('Additional machine coverage limits',usage.additional_machine_limits),disclosure('Integrated research summary',data.summary||{}),el('h3',{},'Primary-source trail'),note('URLs below are inert citations. This document loads no internet resources. Exact source and image locators are also attached to every catalogue record.'),...(usage.sources||[]).map(s=>el('details',{class:'source-row'},el('summary',{},s.title||s.id),el('p',{},s.evidence||''),el('code',{class:'source-url'},s.url||''),disclosure('Complete source record',s))));
  }
  const hypothetical_loads=new Map();
  function load_hypothetical_configuration(model,configuration_id){
    const cached=window.PANEL_HYPOTHETICAL_SCOPES?.[configuration_id];
    if(cached)return Promise.resolve(cached);
    if(hypothetical_loads.has(configuration_id))return hypothetical_loads.get(configuration_id);
    const promise=new Promise((resolve,reject)=>{
      const source=model.scope_files?.[configuration_id];
      if(!source){reject(new Error('No local result bundle declared for this configuration.'));return;}
      const script=el('script',{src:source});
      script.onload=()=>{script.remove();const result=window.PANEL_HYPOTHETICAL_SCOPES?.[configuration_id];result?resolve(result):reject(new Error('The local result bundle did not define this configuration.'));};
      script.onerror=()=>{script.remove();reject(new Error('The local result bundle could not be opened. Keep the HTML with its asset folder.'));};
      document.head.append(script);
    });
    hypothetical_loads.set(configuration_id,promise);
    promise.catch(()=>hypothetical_loads.delete(configuration_id));
    return promise;
  }
  /** Show source-qualified replacement worlds without mixing their budgets with canonical configurations. */
  function render_source_scenarios(source_model){
    const scenarios=source_model?.scenarios||[];
    if(!scenarios.length)return null;
    let scenario_id=scenarios[0].source_scenario_id,case_id='reference';
    const body=el('div',{});
    const case_input=el('select',{'aria-label':'Waterjet named assumption case'});
    case_input.addEventListener('change',()=>{case_id=case_input.value;draw();});
    const section=el('section',{class:'source-scenario-model'},title('WAZER source-qualified alternative workload','A separate hypothetical replacement of generic other-CNC task budgets. Select one profile and one complete assumption case; never add this world to the canonical configuration results.'),note('Manual-backed functions do not establish observed frequency or duration. The catalogue retains 17 WAZER documentary states, but this workload has not yet been projected onto them: screen scores remain unknown and all interactive attention in this workload remains unresolved.'),el('div',{class:'filters'},select('Waterjet alternative profile',scenarios.map(s=>[s.source_scenario_id,profile_labels.get(s.profile_id)||s.profile_id]),value=>{scenario_id=value;draw();}),el('label',{class:'field'},el('span',{},'Named assumption case'),case_input)),disclosure('Source, assumptions and replacement boundaries',{source:source_model.source,assumptions:source_model.assumptions,specification:source_model.assumption_specification}),body);
    function draw(){
      const scenario=scenarios.find(s=>s.source_scenario_id===scenario_id);
      const cases=Array.from(new Set((scenario.case_results||[]).map(r=>r.case_id)));
      if(!cases.includes(case_id))case_id=cases.includes('reference')?'reference':cases[0];
      case_input.replaceChildren(...cases.map(id=>el('option',{value:id},id)));
      case_input.value=case_id;
      const rows=(scenario.case_results||[]).filter(r=>r.case_id===case_id);
      const recurring=(scenario.steady_state||[]).find(r=>r.case_id===case_id);
      const budget_fields=[['Active human work','active_budget_minutes'],['Interactive attention','ui_budget_minutes'],['Physical work','physical_active_minutes'],['Unclassified remainder','unclassified_remainder_active_minutes'],['Unresolved interactive attention','unresolved_attention_minutes']];
      body.replaceChildren(note('Numbers below are already evaluated together in the selected case. Child components are included in their parent totals; do not sum them again. Shares compare parent task occurrences or minutes within one phase; they are not proportions of jobs or people. Setup is one commissioning episode and is excluded from the recurring 30-day total.'),recurring?el('section',{},el('h3',{},'Recurring total / 30 days'),table(['Budget','Minutes'],budget_fields.map(([label,key])=>[label,format_number(recurring.audit[key])])),disclosure('Recurring conservation receipt',recurring.audit)):null,...rows.map(row=>{const shares=relative_task_shares((row.owners||[]).map(owner=>({occurrences:owner.event_count,active_minutes:owner.active_budget_minutes,ui_minutes:owner.ui_budget_minutes})));return el('section',{class:'timeline-phase'},el('h3',{},`${row.phase} · ${row.horizon_length} ${row.horizon_unit}`),table(['Budget','Minutes'],budget_fields.map(([label,key])=>[label,format_number(row.audit[key])])),table(['Task owner / included components','Occurrences','Active minutes','Interactive minutes','Physical minutes','Unclassified minutes','Occurrence share in phase','Active-work share in phase','Interactive-attention share in phase'],(row.owners||[]).map((owner,index)=>[el('div',{},el('strong',{},(task_data.tasks||[]).find(t=>t.id===owner.task_id)?.title||owner.task_id),el('small',{},owner.semantic_boundary),...(owner.components||[]).map(component=>el('details',{},el('summary',{},`${component.title} — included component`),el('p',{},component.boundary),table(['Occurrences','Active minutes','Interactive minutes','Physical minutes'],[[format_number(component.occurrences),format_number(component.active_budget_minutes),format_number(component.ui_budget_minutes),format_number(component.physical_active_minutes)]]),disclosure('Component assumption receipt',component)))),format_number(owner.event_count),format_number(owner.active_budget_minutes),format_number(owner.ui_budget_minutes),format_number(owner.physical_active_minutes),format_number(owner.other_unclassified_active_minutes),share_label(shares[index].occurrences),share_label(shares[index].active_minutes),share_label(shares[index].ui_minutes)])),disclosure('Phase replacement and conservation receipt',{audit:row.audit,derived_workload:row.derived_workload,owners:row.owners}));}),disclosure('Source coverage and superseded baseline',{function_coverage:scenario.function_coverage,superseded_baseline:scenario.superseded_baseline,screen_status:scenario.screen_status}));
    }
    draw();
    return section;
  }
  function render_hypothetical(){
    const model=data.hypothetical;
    content.append(title('Hypothetical individual-state demand','Analyst-authored task and state participation assumptions. These estimates describe selected configurations and workflows; they are not observed popularity, safety priority or population averages.'));
    if(!model){content.append(note('Whole-catalogue hypothetical results have not been generated. The existing functional-type proxies remain a separate model.'));return;}
    content.append(note('Compare scores only inside the named comparator. Commissioning is separate from recurring 30-day use. Sensitivity ranges cover the named cases only. Aliases inherit a canonical state identity without adding attention; physical references have no screen score.'),disclosure('Model assumptions and coverage', {summary:model.summary,assumptions:model.assumptions}),el('p',{},el('a',{href:'panel-task-research/hypothetical-results.json',download:''},'Download complete assumptions, results and conservation audit'), ' · ',el('a',{href:'panel-task-research/hypothetical-method.md'},'Read the model specification')));
    content.append(render_source_scenarios(model.source_model)||'');
    const scope_metadata=model.scopes||[];
    const configurations=model.configurations||[];
    let configuration=configurations[0]?.configuration_id||'',phase='steady-state',profile='',query='',page=0,comparator='';
    const comparator_input=el('select',{'aria-label':'Comparable attention surface'});
    comparator_input.addEventListener('change',()=>{comparator=comparator_input.value;page=0;draw();});
    const body=el('div',{}),timeline_body=el('div',{}),size=30;
    content.append(el('div',{class:'filters'},select('Analytical configuration',configurations.map(c=>[c.configuration_id,c.label||c.configuration_id]),value=>{configuration=value;page=0;draw();}),select('Demand horizon',[['steady-state','Recurring total / 30 days'],['setup','Per commissioning episode'],['day-to-day','Day-to-day / 30 days'],['debugging','Debugging / 30 days'],['maintenance','Maintenance / 30 days']],value=>{phase=value;page=0;draw();}),el('label',{class:'field'},el('span',{},'Comparable attention surface'),comparator_input),select('Hypothetical user profile',[['','All profiles (separate results)'],...Array.from(new Set(scope_metadata.map(s=>s.scope.user_profile_id))).map(p=>[p,profile_labels.get(p)||p])],value=>{profile=value;page=0;draw();}),search('Search hypothetical states',value=>{query=value;page=0;draw();})),body);
    function draw(){
      const scopes=model.scope_files?window.PANEL_HYPOTHETICAL_SCOPES?.[configuration]:scope_metadata;
      if(!scopes){
        const requested=configuration;
        body.replaceChildren(el('p',{role:'status'},'Opening the selected configuration’s local state estimates…'));
        timeline_body.replaceChildren();
        load_hypothetical_configuration(model,requested).then(()=>{if(configuration===requested)draw();}).catch(error=>{if(configuration!==requested)return;body.replaceChildren(el('p',{role:'alert'},error.message),el('button',{type:'button',onclick:draw},'Retry opening local results'));});
        return;
      }
      const candidates=scopes.filter(s=>s.scope.configuration_id===configuration&&s.scope.phase===phase&&(!profile||s.scope.user_profile_id===profile));
      const comparators=new Map(candidates.map(s=>[s.scope.comparator_id,s.scope.attention_owner_id]));
      if(!comparators.has(comparator))comparator=comparators.keys().next().value||'';
      comparator_input.replaceChildren(...Array.from(comparators,([id,label])=>el('option',{value:id},label)));
      comparator_input.value=comparator;
      const selected=candidates.filter(s=>s.scope.comparator_id===comparator);
      const selected_configuration=configurations.find(c=>c.configuration_id===configuration);
      const timelines=select_hypothetical_timelines(model.timelines||[],selected_configuration,phase,profile);
      timeline_body.replaceChildren(...(selected_configuration?.conditional_world_id?[note('This is one selected hypothetical workload world. Missing owner participation remains unknown. An explicit phase-zero assumption must exclude every relevant owner from that state, even when an owner uses another state. These zeros describe only the declared route, not observed nonuse. Allocated contributions can be partial: complete demand and importance stay unknown until every relevant owner is accounted for. A recurring-total score also requires known participation in every recurring phase; select Day-to-day, Debugging or Maintenance to inspect the contributions and reasons.'),disclosure('Selected world conditions and assumptions',selected_configuration)]:[]),title(selected_configuration?.conditional_world_id?'Selected conditional-world task timelines':'Canonical task timelines','Exclusive task budgets used by this hypothetical model. Inventory order is an analytical task list, not a validated operating procedure. Ranges show low / reference / high assumptions; percentage shares use the coherent reference case only.'),note('Each percentage compares task owners within this phase and horizon. Occurrence share is not the proportion of jobs, sessions or people; several tasks can occur during one job. Active-work and interactive-attention shares have separate minute denominators. Setup is never mixed with monthly use. Missing or zero-total dimensions are not estimated.'),...timelines.map(t=>{
        const shares=relative_task_shares(t.actions.map(reference_task_metrics));
        return el('details',{},el('summary',{},`${profile_labels.get(t.profile_id)||t.profile_id} · ${t.phase} · ${t.horizon_length} ${t.horizon_unit}`),table(['Task / boundary','Occurrences / horizon','Active minutes / occurrence','Interactive attention fraction','Reference occurrence share','Reference active-work share','Reference interactive-attention share'],t.actions.map((a,index)=>[el('div',{},(task_data.tasks||[]).find(task=>task.id===a.task_id)?.title||a.task_label||a.task_id||a.owner_id,el('small',{},a.conditional_boundary_override?`Selected route boundary: ${a.conditional_boundary_override}`:a.semantic_boundary||''),a.conditional_boundary_override?disclosure('Original source task boundary',a.semantic_boundary||'Not supplied'):null,a.owner_part_receipts?disclosure('Owner-part allocation and unresolved attention',a.owner_part_receipts):null),range(a.frequency),range(a.active_minutes),range(a.panel_fraction),share_label(shares[index].occurrences),share_label(shares[index].active_minutes),share_label(shares[index].ui_minutes)])));
      }));
      const rows=selected.flatMap(s=>s.results.map(result=>({result,scope:s.scope})) ).filter(({result:r})=>!query||`${r.interface_id} ${r.screen_id} ${screen_by_key.get(r.record_key)?.title||''}`.toLowerCase().includes(query));
      rows.sort((a,b)=>(b.result.score??-1)-(a.result.score??-1)||a.result.record_key.localeCompare(b.result.record_key));
      const last=Math.max(0,Math.ceil(rows.length/size)-1);page=Math.min(page,last);
      body.replaceChildren(note(`${rows.length.toLocaleString()} state/profile/surface results. Scores from different comparator groups are separate estimates. Rendering acceptance remains unverified.`),table(['State / source image','Profile / attention owner','Hypothetical index / sensitivity','State-use episodes','Attention minutes','Disposition / assumptions'],rows.slice(page*size,(page+1)*size).map(({result:r,scope})=>{
        const screen=screen_by_key.get(r.record_key);
        return [el('div',{},el('strong',{},screen?.title||r.screen_id),el('small',{},r.interface_id),screen?el('button',{type:'button',onclick:()=>open_image(screen)},'Open retained image'):null),el('div',{},profile_labels.get(scope.user_profile_id)||scope.user_profile_id,el('small',{},scope.attention_owner_id),el('small',{},scope.comparator_id)),r.score==null?pretty(r.status):el('div',{},el('strong',{class:'score-value'},range(r.score)),el('small',{},`Named-case score range ${range(r.tested_score_range)}`),el('small',{},`Named-case rank range ${range(r.tested_rank_range)}`)),hypothetical_metric_text(r,'state_use_episodes'),hypothetical_metric_text(r,'attention_minutes'),el('div',{},r.status, r.alias_of?el('small',{},`Canonical identity: ${r.alias_of}`):null, r.explicit_nonuse_reason?note(r.explicit_nonuse_reason):null,disclosure('State assumptions and scope',{result:r,scope,record:(model.records||[]).find(record=>record.interface_id===r.interface_id&&record.screen_id===r.screen_id)}))];
      })),el('div',{class:'pagination'},el('button',{type:'button',disabled:page===0?'disabled':null,onclick:()=>{page--;draw();}},'Previous states'),el('span',{},`Page ${page+1} of ${last+1}`),el('button',{type:'button',disabled:page===last?'disabled':null,onclick:()=>{page++;draw();}},'Next states')));
    }
    content.append(timeline_body);
    draw();
  }
  const tabs=[['Catalogue',render_catalog],['Tasks',render_tasks],['Profiles & timelines',render_usage],['Functional-type proxies',render_importance],['Hypothetical state demand',render_hypothetical],['Method & limits',render_method]];
  function activate(index){navigation.querySelectorAll('button').forEach((b,i)=>b.setAttribute('aria-selected',String(i===index)));content.replaceChildren();content.setAttribute('aria-label',tabs[index][0]);tabs[index][1]();}
  tabs.forEach(([label],index)=>navigation.append(el('button',{type:'button',role:'tab','aria-controls':'research-panel','aria-selected':String(index===0),onclick:()=>activate(index)},label)));
  navigation.setAttribute('role','tablist');
  navigation.addEventListener('keydown',event=>{if(!['ArrowRight','ArrowLeft','Home','End'].includes(event.key))return;const buttons=Array.from(navigation.querySelectorAll('button'));const current=buttons.indexOf(document.activeElement);if(current<0)return;event.preventDefault();const next=event.key==='Home'?0:event.key==='End'?buttons.length-1:(current+(event.key==='ArrowRight'?1:-1)+buttons.length)%buttons.length;buttons[next].focus();activate(next);});
  activate(0);
})();
