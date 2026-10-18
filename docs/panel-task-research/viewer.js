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
  const machine_labels = new Map((usage.machines || []).map(m => [m.id,m.label]));
  const profile_labels = new Map((usage.user_profiles || []).map(p => [p.id,p.label]));
  const format_number = value => typeof value === 'number' && Number.isFinite(value) ? new Intl.NumberFormat('en', {maximumFractionDigits:2}).format(value) : value == null ? 'Not estimated' : String(value);
  const range = value => Array.isArray(value) ? value.map(format_number).join('–') : format_number(value);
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
  const open_image = screen => {
    const image=screen.image || {};
    dialog_body.replaceChildren(el('button',{type:'button',class:'dialog-close',onclick:()=>dialog.close()},'Close image'),el('h2',{},screen.title),el('p',{},image.caption_prefix || image.type || 'Source image'),el('img',{src:image.src,alt:image.alt || screen.title}),el('p',{},`${screen.interface_id} / ${screen.screen_id}`),el('p',{},image.locator || ''),image.note ? note(image.note) : null);
    dialog.showModal();
  };
  const screen_card = screen => {
    const image = screen.image || {};
    const available = image.src && image.status !== 'missing';
    const figure=el('figure',{class:'screen-figure'},available ? el('button',{type:'button',class:'image-open','aria-label':`Open full-size image: ${screen.title}`,onclick:()=>open_image(screen)},el('img',{src:image.src,alt:image.alt || screen.title,loading:'lazy',decoding:'async'})) : el('div',{class:'missing-image'},'No source image available'),el('figcaption',{},el('strong',{},screen.title),el('span',{class:image.type==='reconstruction'?'reconstruction':'image-kind'},image.caption_prefix || image.type || 'Image kind unspecified'),el('span',{},screen.interface_id),el('code',{},screen.screen_id)));
    return el('article',{class:'screen-card'},figure,disclosure('Evidence and classification',{image, evidence:screen.evidence, confidence:screen.confidence, rationale:screen.rationale, features:screen.features, conditions:screen.conditions}));
  };
  const navigation = el('nav',{class:'research-tabs','aria-label':'Research sections'});
  const content = el('section',{class:'research-content',id:'research-panel',role:'tabpanel',tabindex:'-1'});
  const intro=el('div',{class:'atlas-intro'},el('h1',{},'From machine screens to operator work'),el('p',{},'An evidence atlas and an explicit scenario model. Browse recorded panels, trace user tasks, then compare the attention those tasks ask of an interface.'),el('p',{class:'scope-line'},`${screens.length.toLocaleString()} recorded screens · ${catalog.categories.length} categories · ${types.size} screen types. Usage ranges are model assumptions, not observed behavior.`));
  app.append(intro,navigation,content);

  function render_catalog() {
    let query='', machine='';
    const body=el('div');
    const controls=el('div',{class:'filters'},search('Search screens, labels or controller',v=>{query=v;draw();}),select('Machine family',[['','All researched machines'],...Array.from(new Set(screens.map(s=>s.machine_type))).sort().map(x=>[x,x])],v=>{machine=v;draw();}));
    content.append(title('Screen catalogue','Every recorded node is retained, including dialogs, soft-key bars and LED panel states. Open a type to inspect its images and precise evidence.'),controls,body);
    function draw() {
      const filtered=screens.filter(s=>(!machine||s.machine_type===machine)&&(!query||`${s.title} ${s.screen_id} ${s.interface_id} ${(s.features||[]).join(' ')}`.toLowerCase().includes(query)));
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${filtered.length.toLocaleString()} of ${screens.length.toLocaleString()} recorded screens match.`));
      for(const category of catalog.categories){
        const in_category=filtered.filter(s=>s.category_id===category.id);if(!in_category.length)continue;
        const section=el('section',{class:'category-block'},el('h3',{},category.title,el('span',{class:'count'},in_category.length)));
        for(const type of category.types){
          const items=in_category.filter(s=>s.type_id===type.id);if(!items.length)continue;
          const gallery=el('div',{class:'screen-gallery'});let shown=0;
          const more=el('button',{class:'load-more',type:'button'});
          const render_more=()=>{const next=items.slice(shown,shown+24);gallery.append(...next.map(screen_card));shown+=next.length;more.textContent=`Show next ${Math.min(24,items.length-shown)} images (${shown} of ${items.length} shown)`;more.hidden=shown>=items.length;};
          more.addEventListener('click',render_more);
          const details=el('details',{class:'type-disclosure'},el('summary',{},el('span',{},type.title),el('span',{class:'count'},`${items.length} screens`)),el('p',{class:'type-definition'},type.definition),gallery,more);
          details.addEventListener('toggle',()=>{if(details.open&&!shown)render_more();});section.append(details);
        }
        body.append(section);
      }
      if(!filtered.length)body.append(note('No recorded screen matches these filters. Clear the search or select all machines.'));
    }draw();
  }

  function render_tasks(){
    let query='', machine='';const body=el('div');const tasks=task_data.tasks || [];
    const canonical_models=new Map((data.supplemental?.canonical_task_models||[]).map(model=>[model.task_id,model]));
    function canonical_model(task){
      const model=canonical_models.get(task.id);
      if(!model)return note('No supplemental task-unit frequency model is available for this task. No duration or frequency has been invented.');
      return el('section',{class:'canonical-task-model'},el('h4',{},'Task-unit frequency and time model'),note('Alternative decomposition: do not add this task-unit ledger to a composite timeline that already covers the same work. Replace/decompose that composite, or use this ledger exclusively. All ranges below are analyst assumptions, not observed behavior or recommended maintenance intervals.'),el('p',{},`Trigger: ${model.trigger || 'Unspecified'}. Phase: ${model.phase || 'Unspecified'}.`),el('p',{class:'model-machines'},`Applicable machine IDs: ${(model.machine_ids||[]).join(', ')}`),table(['User profile','Occurrences / 30 days','Active minutes / event','Panel fraction','Count / commissioning episode'],Object.entries(model.profiles||{}).map(([profile,values])=>[profile_labels.get(profile)||profile,range(values.frequency),range(values.minutes),range(values.panel_fraction),values.commissioning_episode_count==null?'Not a commissioning episode':range(values.commissioning_episode_count)])),el('p',{},model.rationale || ''),el('p',{class:'model-basis'},model.basis || 'Basis unspecified'),model.machine_profile_overrides?disclosure('Per-machine and profile overrides — replace baseline values',model.machine_profile_overrides):note('No machine-specific override is recorded; baseline estimates remain conditional on supported features.'),disclosure('Normalization and aggregation assumptions',{normalization:model.normalization,aggregation_rule:model.aggregation_rule}));
    }
    content.append(title('What operators need to do','A task is a user goal with a completion outcome. Physical handling and work away from the panel remain visible, even when no screen represents them.'),note('Each task includes an alternative task-unit ledger for three user profiles. These estimates must not be summed with the composite timelines on the Profiles & timelines tab; they are a different decomposition of the same work.'),el('div',{class:'filters'},search('Search tasks and outcomes',v=>{query=v;draw();}),select('Task machine family',[['','All machine families'],...Array.from(new Set(tasks.flatMap(t=>t.machine_types||[]))).sort().map(x=>[x,x])],v=>{machine=v;draw();})),body);
    function draw(){
      const matches=tasks.filter(t=>(!machine||(t.machine_types||[]).includes(machine))&&(!query||`${t.title} ${t.description} ${(t.outcomes||[]).join(' ')}`.toLowerCase().includes(query)));
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${matches.length} of ${tasks.length} tasks match.`));
      for(const category of task_data.categories||[]){const group=matches.filter(t=>t.category_id===category.id);if(!group.length)continue;
        body.append(el('section',{class:'category-block'},el('h3',{},category.title),...group.map(t=>el('details',{class:'task-row'},el('summary',{},el('span',{},t.title),el('span',{class:'basis'},t.basis || 'Basis unspecified')),el('p',{},t.description),el('dl',{class:'key-values'},el('dt',{},'Machines'),el('dd',{},(t.machine_types||[]).join(', ')),el('dt',{},'Phases'),el('dd',{},(t.phases||[]).join(', ')),el('dt',{},'Interaction'),el('dd',{},t.interaction_mode || 'Unspecified'),el('dt',{},'Safety significance'),el('dd',{},t.safety_critical?'Safety-critical task; assess with the machine manual':'No criticality claim recorded')),canonical_model(t),disclosure('Completion, prerequisites and evidence',t)))));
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
    content.append(title('Scenario interaction demand','Scores allocate modelled task visits and panel attention to functional screen types. Each recorded screen inherits its type’s conditional proxy score; visits are not measured or independently allocated to every controller variant.'),note('A screen score applies only if that machine, feature and user workflow are relevant. Type-level visits repeated across several catalogue variants must not be added together. Missing mapping stays unscored, never zero; safety consequence remains separate from frequency.'),note('Scores compare screens within a machine/user/phase scenario. “All scenarios” lists separate records; it does not estimate a population-weighted average. Setup is a commissioning episode and stays separate from 30-day steady-state use. Score and rank ranges cover nine tested cases only; they are not exhaustive bounds or statistical confidence intervals. Individual screen scores remain unresolved; the index shown is functional-type context.'),el('div',{class:'filters'},select('Usage phase',phase_options,v=>{phase=v;page=0;draw();}),select('Machine scenario',[['','All scenarios (separate records)'],...machines.map(m=>[m,machine_labels.get(m)||m])],v=>{machine=v;page=0;draw();}),select('User profile',[['','All user profiles'],...profiles.map(p=>[p,profile_labels.get(p)||p])],v=>{profile=v;page=0;draw();}),search('Search importance rows',v=>{query=v;page=0;draw();}),select('Sort rows',[['score','Functional-type demand index'],['visits','Interaction budget proxy'],['panel_minutes','Panel minutes'],['title','Screen title']],v=>{sort=v;page=0;draw();}),el('button',{type:'button',onclick:()=>{direction*=-1;draw();}},'Reverse sort')),body);
    function draw(){let rows=scores.filter(s=>(!phase||s.phase===phase)&&(!machine||s.machine_id===machine)&&(!profile||s.profile_id===profile)&&(!query||`${s.interface_id} ${s.screen_id} ${screen_by_key.get(`${s.interface_id}/${s.screen_id}`)?.title||''} ${s.type_id}`.toLowerCase().includes(query)));
      rows.sort((a,b)=>{const value=x=>sort==='title'?(screen_by_key.get(`${x.interface_id}/${x.screen_id}`)?.title||x.screen_id):Array.isArray(x[sort])?(x[sort][0]+x[sort][1])/2:x[sort];const av=value(a),bv=value(b);if(av==null&&bv==null)return 0;if(av==null)return 1;if(bv==null)return -1;return direction*(typeof av==='string'?av.localeCompare(bv):av-bv);});
      const max_page=Math.max(0,Math.ceil(rows.length/size)-1);page=Math.min(page,max_page);
      body.replaceChildren(el('p',{class:'result-count',role:'status'},`${rows.length.toLocaleString()} scenario-screen records. Showing ${rows.length?page*size+1:0}–${Math.min((page+1)*size,rows.length)}. Unscored records sort last.`),table(['Screen / controller','Inherited functional type','Machine / profile / phase','Type demand / tested sensitivity','Interaction budget / phase','Type panel minutes / phase','Criticality / derivation'],rows.slice(page*size,(page+1)*size).map(s=>{const screen=screen_by_key.get(`${s.interface_id}/${s.screen_id}`);return [el('div',{},el('strong',{},screen?.title||s.screen_id),el('small',{},s.interface_id),el('code',{},s.screen_id)),types.get(s.type_id)?.title||s.type_id,el('div',{},machine_labels.get(s.machine_id)||s.machine_id,el('small',{},profile_labels.get(s.profile_id)||s.profile_id),el('small',{},s.phase==='setup'?'Per commissioning episode':'Per 30 days')),s.score==null?el('div',{class:'unscored'},el('strong',{},'Unscored'),el('small',{},s.unscored_reason||'No scenario estimate is available.')):el('div',{},el('strong',{class:'score-value'},range(s.score)),s.score_low!=null&&s.score_high!=null?el('small',{},`Tested score range ${range([s.score_low,s.score_high])}`):null,s.rank_low!=null&&s.rank_high!=null?el('small',{},`Tested rank range ${range([s.rank_low,s.rank_high])}`):null),range(s.visits),range(s.panel_minutes),el('div',{},s.critical==null?'Not classified':`Consequence: ${pretty(s.critical)}`,disclosure('Task mappings and score basis',s))];})),el('div',{class:'pagination'},el('button',{type:'button',disabled:page===0?'disabled':null,onclick:()=>{page--;draw();}},'Previous rows'),el('span',{},`Page ${page+1} of ${max_page+1}`),el('button',{type:'button',disabled:page>=max_page?'disabled':null,onclick:()=>{page++;draw();}},'Next rows')));
      if(!scores.length)body.append(note('No importance records are available. The catalogue remains accessible; no scores have been invented.'));
    }draw();content.append(disclosure('Importance formula, criticality and sensitivity',usage.importance_model||{}));
  }

  function render_method(){
    const sensitivity=usage.importance_model?.sensitivity;
    content.append(title('Sensitivity coverage','The implemented model and proposed analyses are distinct.'),note(`Implemented: ${sensitivity?.implemented || 'See the scoring record for the exact implemented calculation.'}`),note(`Not implemented: ${sensitivity?.not_implemented || 'No additional sensitivity results are established beyond those explicitly present in the scoring record.'}`));
    content.append(el('h3',{},'How task models are combined'),note(data.summary?.task_model_integration?pretty(data.summary.task_model_integration):'Composite timelines supply the initial phase task list. Supplemental canonical tasks contribute only where that task is not already represented in the same phase. The canonical ledger is not added wholesale.'),note('Physical work with panel fraction zero remains part of user work but contributes no panel attention. Null scores retain missing-mapping or applicability reasons; they do not mean an observed zero-use screen.'));
    content.append(title('Method, evidence and limits','The screen inventory is recorded evidence. Task synthesis is interpretation. Numeric use patterns are scenario assumptions unless a source explicitly establishes an interval or duration.'),el('div',{class:'method-grid'},el('article',{},el('h3',{},'Recorded'),el('p',{},'Screen identities, documented controls, source images, page locators and manufacturer instructions. Reconstructions are explicitly marked.')),el('article',{},el('h3',{},'Inferred'),el('p',{},'Functional taxonomy, tasks and links between tasks and screens. A screen proves that a function exists in that controller, not that all users use it.')),el('article',{},el('h3',{},'Modelled'),el('p',{},'Profile workloads, task durations, occurrence ranges and screen attention. These ranges are not survey estimates or confidence intervals.'))),disclosure('Catalogue coverage and reconciliation',catalog.coverage),disclosure('Catalogue limitations',catalog.limitations),disclosure('Task methodology and gaps',{methodology:task_data.methodology,gaps:task_data.gaps}),disclosure('Population prevalence: unknown',usage.population_prevalence),disclosure('Scoring model and sensitivity',usage.importance_model),disclosure('Additional machine coverage limits',usage.additional_machine_limits),disclosure('Integrated research summary',data.summary||{}),el('h3',{},'Primary-source trail'),note('URLs below are inert citations. This document loads no internet resources. Exact source and image locators are also attached to every catalogue record.'),...(usage.sources||[]).map(s=>el('details',{class:'source-row'},el('summary',{},s.title||s.id),el('p',{},s.evidence||''),el('code',{class:'source-url'},s.url||''),disclosure('Complete source record',s))));
  }
  const tabs=[['Catalogue',render_catalog],['Tasks',render_tasks],['Profiles & timelines',render_usage],['Importance',render_importance],['Method & limits',render_method]];
  function activate(index){navigation.querySelectorAll('button').forEach((b,i)=>b.setAttribute('aria-selected',String(i===index)));content.replaceChildren();content.setAttribute('aria-label',tabs[index][0]);tabs[index][1]();}
  tabs.forEach(([label],index)=>navigation.append(el('button',{type:'button',role:'tab','aria-controls':'research-panel','aria-selected':String(index===0),onclick:()=>activate(index)},label)));
  navigation.setAttribute('role','tablist');
  navigation.addEventListener('keydown',event=>{if(!['ArrowRight','ArrowLeft','Home','End'].includes(event.key))return;const buttons=Array.from(navigation.querySelectorAll('button'));const current=buttons.indexOf(document.activeElement);if(current<0)return;event.preventDefault();const next=event.key==='Home'?0:event.key==='End'?buttons.length-1:(current+(event.key==='ArrowRight'?1:-1)+buttons.length)%buttons.length;buttons[next].focus();activate(next);});
  activate(0);
})();
