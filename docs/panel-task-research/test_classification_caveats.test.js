import { expect, test } from 'bun:test';
const source = await Bun.file(new URL('./viewer.js', import.meta.url)).text();
const start = source.indexOf('function classification_caveat(');
if (start < 0) throw new Error('Missing classification_caveat implementation');
let end = source.indexOf('{', start), depth = 1;
while (depth && ++end < source.length) {
  if (source[end] === '{') depth++;
  if (source[end] === '}') depth--;
}
const caveat = new Function(`return (${source.slice(start, end + 1)});`)();
test('shows every uncertain reason while excluding settled decisions', () => {
  expect(caveat({individual_review_records:[{verdict:'retain',reason:'settled'},{verdict:'uncertain',reason:'mode unclear'},{verdict:'uncertain',reason:'version unclear'}]}))
    .toBe('Functional classification uncertain: mode unclear; version unclear');
  expect(caveat({individual_review_records:[{verdict:'correct',reason:'corrected'}]})).toBe(null);
  expect(caveat(undefined)).toBe(null);
});
test('retained corpus preserves source-qualified resolutions and remaining mixed-control uncertainty', async () => {
  const review = await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
  const historical=review.screens.filter(row=>row.individual_review_records.some(decision=>decision.verdict==='uncertain'));
  const resolved=historical.filter(row=>row.effective_purpose_review?.status==='resolved');
  expect(resolved.map(row=>`${row.interface_id}/${row.screen_id}`).sort()).toEqual(['cnc-fanuc-20ta-crt-mdi-1994/ofs-opr', 'cnc-fanuc-30i-lathe-2004/opr', 'cnc-fanuc-30i-lathe-2004/prog-program', 'cnc-fluidnc-or-grbl-pendant/about', 'cnc-haas-next-gen-control/alarms', 'cnc-haas-next-gen-control/settings', 'cnc-heidenhain-itnc530/mod_functions', 'cnc-heidenhain-tnc426-iso-1995/mod', 'cnc-heidenhain-tnc640/mod', 'cnc-masso-g3-touch/f3-jog', 'cnc-masso-g3-touch/f4-tools', 'cnc-okuma-osp-e100-macman-2003/param-out1', 'cnc-okuma-osp-e100-macman-2003/param-out2', 'cnc-okuma-osp-e100-macman-2003/param-out3', 'cnc-siemens-808d-milling-ppu/tsm-window', 'cnc-siemens-840d-hmi-embedded-2004/channel_switch', 'cnc-siemens-sinumerik-one-or-840d-sl/tsm', 'cnc-tormach-pathpilot-touch/settings', 'embroidery-brother-pr1000e/embroidery-settings', 'embroidery-brother-pr1000e/pattern-edit', 'fdm-bambu-a1-touch/home.control', 'fdm-bambu-x1c-touch/controls.nozzle-extruder', 'fdm-creality-ender3-v2-knob/main.info', 'fdm-duet-paneldue/setup', 'fdm-flashforge-adventurer-5m-pro-wiki/name', 'fdm-klipper-lcd-menu-cfg/edit-main.tune', 'fdm-klipper-lcd-menu-cfg/main.setup.restart', 'fdm-klipper-lcd-menu-cfg/main.tune', 'fdm-lulzbot-taz5-glcd-2016/configuration', 'fdm-makerbot-replicator2-lcd/settings', 'fdm-marlin-btt-tft35-touch/print_summary', 'fdm-marlin-reprapdiscount-fgsc-menu/configuration', 'fdm-marlin-reprapdiscount-fgsc-menu/tune', 'fdm-qidi-q1-pro-touch/calibration', 'fdm-qidi-q1-pro-touch/settings', 'fdm-qidi-q2-touch/control', 'fdm-qidi-q2-touch/settings-common', 'fdm-smoothieware-glcd-panel/configure_screen', 'fdm-smoothieware-glcd-panel/startup', 'fdm-ultimaker-s5-touch/main.preferences-overview.settings', 'fdm-ultimaker2-oled-knob/print_tune', 'laser-epilog-legend-36ext-2010/config_serial', 'laser-epilog-zing-keypad/machine-settings', 'laser-universal-vls-ucp-2008/diagnostics', 'laser-universal-vls-ucp-2008/printer-driver', 'laser-universal-vls-ucp-2008/system', 'plasma-hypertherm-powermax-sync-lcd/feature-config', 'plasma-hypertherm-powermax-sync-lcd/power-supply-data', 'plasma-hypertherm-powermax-sync-lcd/rf-data', 'plotter-hp-designjet-650c-lcd-quickref-1993/menu-demo-plots', 'pnp-ict-n6-neoden4-software/system', 'pnp-ict-n6-neoden4-software/vision-align', 'resin-anycubic-photon-touch/service', 'resin-anycubic-photon-touch/system', 'resin-elegoo-saturn3-ultra-touch/screen-exposure', 'resin-elegoo-saturn3-ultra-touch/system-settings']);
  expect(review.screens.filter(row=>caveat(row)!==null).length).toBe(historical.length-resolved.length);
  const loaded = review.screens.find(row => row.interface_id === 'fdm-prusa-mk4-lcd' && row.screen_id === 'home.filament.manage-filaments.loaded-filament');
  expect(loaded.current_type_id).toBe('machine-settings');
  expect(caveat(loaded)).toBe(null);
  expect(loaded.entity_review_status).toBe('legacy-unverified');
  const bambu = id => review.screens.find(row => row.interface_id === 'fdm-bambu-a1-touch' && row.screen_id === id);
  expect(caveat(bambu('home.control'))).toBe(null);
  expect(bambu('home.control').current_type_id).toBe('manual_operation');
  expect(caveat(bambu('home.setting.ams-options.reset-ams'))).toBe(null);
  expect(bambu('home.setting.ams-options.reset-ams').entity_review_status).toBe('legacy-unverified');
  expect(bambu('mini.printing.control').individual_review_records.some(row => row.reason.includes('A1 MINI EARLIER-UI-GENERATION'))).toBe(true);
});

test('X1 Carbon mixed controls remain uncertain after seven functional resolutions', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-bambu-x1c-touch'&&x.screen_id===id);
 for(const id of ['controls','filament.spool.edit']) expect(caveat(row(id))).toContain('Functional classification uncertain');
 expect(row('controls.nozzle-extruder').current_type_id).toBe('manual_operation');
 expect(caveat(row('controls.nozzle-extruder'))).toBe(null);
 expect(row('controls.nozzle-extruder').visual_acceptance).toBe('unverified');
 expect(row('settings.toolbox.dry-filament').current_type_id).toBe('heating');
 expect(row('settings.settings').current_type_id).toBe('navigation');
});

test('KlipperScreen source-supported types resolve with dedicated light, video and inventory types', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-klipperscreen-touch'&&x.screen_id===id);
 for(const [id,type] of [['splash','status'],['notifications','message'],['pressure-advance','machine-settings'],['move-homing','homing'],['fine-tune','process-settings'],['job-restart','job-control'],['led','lighting-output'],['camera','live-video'],['spool-editor','consumable-inventory'],['spoolman','consumable-inventory']]) {
  expect(row(id).current_type_id).toBe(type);
  expect(caveat(row(id))).toBe(null);
  expect(row(id).visual_acceptance).toBe('unverified');
 }
});


test('Epilog documented settings resolve function without proving native identity or edit cancellation', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [id,type] of [['cal_bed','machine-settings'],['cal_airr','process-settings'],['cal_airv','process-settings'],['cal_autodel','machine-settings'],['cal_mcx','machine-settings'],['cal_mcy','machine-settings']]) {
  const row=data.screens.find(x=>x.interface_id==='laser-epilog-mini-helix-2009'&&x.screen_id===id);
  expect(row.current_type_id).toBe(type);
  expect(caveat(row)).toBe(null);
  expect(row.visual_acceptance).toBe('unverified');
  const reasons=row.individual_review_records.map(x=>x.reason).join(' ');
  expect(reasons).toContain('cancellation of an already edited value is not established');
  expect(reasons).toContain('return to job_ready are unverified');
 }
});


test('FANUC selectors and Prusa SL1 menu functions resolve without clearing mixed-state holds', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [interface_id,settled,held] of [
  ['cnc-fanuc-20ta-crt-mdi-1994',[['fk-prog-mdi','navigation'],['fk-prog-jog','navigation'],['fk-prog-tjog','navigation'],['fk-ofs','navigation'],['ofs-opr','manual_operation']],['sys-pmc','custom']],
  ['resin-prusa-sl1-touch',[['print','navigation'],['calibration','navigation'],['settings-sensors','machine-settings'],['control','navigation']],['area-fill','platform-tank']]
 ]) {
  const row=id=>data.screens.find(x=>x.interface_id===interface_id&&x.screen_id===id);
  for(const [id,type] of settled) {
   expect(row(id).current_type_id).toBe(type);
   expect(caveat(row(id))).toBe(null);
   expect(row(id).visual_acceptance).toBe('unverified');
  }
  for(const id of held) expect(caveat(row(id))).toContain('Functional classification uncertain');
 }
});


test('QIDI utility selectors and source-bound operating surface resolve without runtime acceptance', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-qidi-q2-touch'&&x.screen_id===id);
 for(const id of ['tools','settings-system','settings-system-2']) {
  expect(row(id).current_type_id).toBe('navigation');
  expect(caveat(row(id))).toBe(null);
  expect(row(id).visual_acceptance).toBe('unverified');
 }
 expect(caveat(row('control'))).toBe(null);
 expect(row('control').current_type_id).toBe('manual_operation');
 expect(row('control').entity_review_status).toBe('legacy-unverified');
});


test('Brother source-bound purpose corrections preserve historical uncertainty and mixed preparation features', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='embroidery-brother-pr1000e'&&x.screen_id===id);
 for(const id of ['pattern-type','pattern-category','pattern-list']) {
  expect(row(id).current_type_id).toBe('file-management');
  expect(caveat(row(id))).toBe(null);
 }
 for(const [id,type] of [['pattern-edit','pattern-composition-editing'],['embroidery-settings','job-control']]) {
  expect(row(id).current_type_id).toBe(type);
  expect(caveat(row(id))).toBe(null);
  expect(row(id).effective_purpose_review.status).toBe('resolved');
  expect(row(id).individual_review_records.some(decision=>decision.verdict==='uncertain')).toBe(true);
  expect(row(id).visual_acceptance).toBe('unverified');
 }
 expect(row('embroidering').current_type_id).toBe('job-control');
 expect(row('finished-message').current_type_id).toBe('completion');
});


test('Marlin emulated surface remains uncertain while source-defined summary, hubs and busy popup resolve', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-marlin-btt-tft35-touch'&&x.screen_id===id);
 for(const [id,type] of [['load_busy','message'],['unified_move','navigation'],['connection','navigation']]) {expect(row(id).current_type_id).toBe(type);expect(caveat(row(id))).toBe(null);}
 expect(caveat(row('marlin_mode'))).toContain('printer');
 expect(caveat(row('print_summary'))).toBe(null);
 expect(row('print_summary').current_type_id).toBe('statistics');
 expect(row('print_summary').effective_purpose_review.validated_resolutions).toContain('btt-print-summary-organizing-purpose-20261022');
 expect(row('print_summary').effective_purpose_review.historical_uncertainty_reasons.join(' ')).toContain('aborted');
 expect(row('print_summary').visual_acceptance).toBe('unverified');
});
test('Dimension sample build, chamber lighting and explicit extrusion diagnosis stay distinct', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-stratasys-dimension-bst-sst-1200-2006'&&x.screen_id===id);
 for(const [id,type] of [['test_parts','job-control'],['setup_maint','lighting-output'],['head_maint','diagnostics'],['head_support','diagnostics']]) {expect(row(id).current_type_id).toBe(type);expect(caveat(row(id))).toBe(null);}
});


test('Siemens exact states and Klipper printing family resolve while filament editor stays uncertain', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=(iface,id)=>data.screens.find(x=>x.interface_id===iface&&x.screen_id===id);
 const siemens='lathe-siemens-802dsl-manual-machine-plus-2009';
 for(const [id,type] of [['limits_all','machine-settings'],['spindle_type','process-settings'],['gear_stage','process-settings'],['thread','process-settings'],['thread_infeed','job-control'],['thread_final_infeed','process-settings']]) {expect(row(siemens,id).current_type_id).toBe(type);expect(caveat(row(siemens,id))).toBe(null);}
 expect(caveat(row('fdm-klipper-lcd-menu-cfg','main.tune'))).toBe(null);
 expect(row('fdm-klipper-lcd-menu-cfg','main.tune').current_type_id).toBe('process-settings');
 expect(caveat(row('fdm-klipper-lcd-menu-cfg','edit-main.filament'))).toContain('selected');
 const tune=row('fdm-klipper-lcd-menu-cfg','edit-main.tune');
 expect(caveat(tune)).toBe(null);expect(tune.current_type_id).toBe('process-settings');
 expect(tune.entity_review_status).toBe('legacy-unverified');expect(tune.visual_acceptance).toBe('unverified');
 expect(tune.effective_purpose_review.historical_uncertainty_reasons.length).toBeGreaterThan(0);
 for(const [iface,id,type] of [['fdm-klipper-lcd-menu-cfg','main.setup.restart','controller_restart'],['fdm-smoothieware-glcd-panel','startup','startup_presentation']]) {const state=row(iface,id);expect(state.current_type_id).toBe(type);expect(caveat(state)).toBe(null);expect(state.entity_review_status).toBe('legacy-unverified');expect(state.effective_purpose_review.historical_uncertainty_reasons.length).toBeGreaterThan(0);}
});


test('NeoDen global settings and MillPlus parameter entry resolve while six source-specific holds remain', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=(iface,id)=>data.screens.find(x=>x.interface_id===iface&&x.screen_id===id);
 const neo='pnp-neoden-neoden7',mill='cnc-heidenhain-millplus-v33x-1998';
 expect(row(neo,'system').current_type_id).toBe('machine-settings');expect(caveat(row(neo,'system'))).toBe(null);
 expect(row(mill,'fst-entry').current_type_id).toBe('process-settings');expect(caveat(row(mill,'fst-entry'))).toBe(null);
 for(const [id,reason] of [['vision-align','callers'],['mount-config','mix'],['manual-test','not documented']]) expect(caveat(row(neo,id))).toContain(reason);
 for(const [id,reason] of [['rcu','hardware'],['control-panel','physical'],['pc-keyboard','physical']]) expect(caveat(row(mill,id))).toContain(reason);
});


test('validated purpose resolution retires historical caveat without erasing history', () => {
 const historical=[{verdict:'uncertain',reason:'old taxonomy fit'}];
 expect(caveat({individual_review_records:historical,effective_purpose_review:{status:'resolved',active_uncertainty_reasons:[],validated_resolutions:['bound-review'],errors:[]}})).toBe(null);
 expect(historical[0].verdict).toBe('uncertain');
 expect(caveat({individual_review_records:historical,effective_purpose_review:{status:'uncertain',active_uncertainty_reasons:['source drift'],validated_resolutions:[],errors:['source hash mismatch']}})).toContain('source drift');
 expect(caveat({individual_review_records:historical,effective_purpose_review:{status:'resolved',active_uncertainty_reasons:[],validated_resolutions:['bound-review'],errors:['invalid edge']}})).toContain('invalid edge');
});

test('Marlin Tune and Configuration resolve purpose while history, entity and visual limits remain', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=id=>data.screens.find(x=>x.interface_id==='fdm-marlin-reprapdiscount-fgsc-menu'&&x.screen_id===id);
 expect(row('tune').current_type_id).toBe('process-settings');
 expect(row('tune').effective_purpose_review.status).toBe('resolved');
 expect(row('tune').individual_review_records.some(x=>x.verdict==='uncertain')).toBe(true);
 expect(caveat(row('tune'))).toBe(null);
 expect(row('tune').visual_acceptance).toBe('unverified');
 expect(row('configuration').current_type_id).toBe('machine-settings');
 expect(row('configuration').effective_purpose_review.status).toBe('resolved');
 expect(caveat(row('configuration'))).toBe(null);
 expect(row('configuration').individual_review_records.some(x=>x.verdict==='uncertain')).toBe(true);
 expect(row('configuration').entity_review_status).toBe('legacy-unverified');
 expect(row('configuration').visual_acceptance).toBe('unverified');
});

 test('MASSO F3 purpose resolves while entity and visual acceptance remain open', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=data.screens.find(x=>x.interface_id==='cnc-masso-g3-touch'&&x.screen_id==='f3-jog');
 expect(row.current_type_id).toBe('jog');
 expect(caveat(row)).toBe(null);
 expect(row.effective_purpose_review.status).toBe('resolved');
 expect(row.individual_review_records.some(x=>x.verdict==='uncertain')).toBe(true);
 expect(row.entity_review_status).toBe('legacy-unverified');
 expect(row.visual_acceptance).toBe('unverified');
 });

test('TNC640 MOD navigation purpose preserves entity and image acceptance boundaries', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 const row=data.screens.find(x=>x.interface_id==='cnc-heidenhain-tnc640'&&x.screen_id==='mod');
 expect(row.current_type_id).toBe('navigation');
 expect(caveat(row)).toBe(null);
 expect(row.effective_purpose_review.status).toBe('resolved');
 expect(row.individual_review_records.some(x=>x.verdict==='uncertain')).toBe(true);
 expect(row.entity_review_status).toBe('legacy-unverified');
 expect(row.visual_acceptance).toBe('unverified');
});

test('Ultimaker source-family purposes resolve while Prusa support and image acceptance stay open', async () => {
 const data=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [iface,id,type] of [['fdm-ultimaker2-oled-knob','print_tune','process-settings'],['fdm-ultimaker-s5-touch','main.preferences-overview.settings','machine-settings']]) {
  const row=data.screens.find(x=>x.interface_id===iface&&x.screen_id===id);
  expect(row.current_type_id).toBe(type);expect(caveat(row)).toBe(null);
  expect(row.effective_purpose_review.status).toBe('resolved');
  expect(row.individual_review_records.some(x=>x.verdict==='uncertain')).toBe(true);
  expect(row.entity_review_status).toBe('legacy-unverified');expect(row.visual_acceptance).toBe('unverified');
 }
 const prusa=data.screens.find(x=>x.interface_id==='fdm-prusa-mk3s-lcd-fw3-x'&&x.screen_id==='support');
 expect(caveat(prusa)).toContain('3.10.0');expect(prusa.effective_purpose_review.status).toBe('uncertain');
});

 test('source-bound QIDI and Flashforge purposes preserve composite holds',async()=>{
 const d=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [i,s,t] of [['fdm-qidi-q1-pro-touch','settings','navigation'],['fdm-flashforge-adventurer-5m-pro-wiki','name','machine-settings'],['fdm-qidi-q2-touch','settings-common','machine-settings']]){const r=d.screens.find(x=>x.interface_id===i&&x.screen_id===s);expect(r.current_type_id).toBe(t);expect(caveat(r)).toBe(null);expect(r.entity_review_status).toBe('legacy-unverified');}
 const calibration=d.screens.find(x=>x.interface_id==='fdm-qidi-q1-pro-touch'&&x.screen_id==='calibration');
 expect(calibration.current_type_id).toBe('calibration-procedure-selection');
 expect(caveat(calibration)).toBe(null);
 expect(calibration.effective_purpose_review.validated_resolutions).toContain('qidi-q1-calibration-procedure-selection-20261022');
 expect(calibration.entity_review_status).toBe('legacy-unverified');
 expect(calibration.visual_acceptance).toBe('unverified');
 });

 test('resin source-supported purposes resolve while Prusa destination gaps stay held',async()=>{
 const d=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [i,s,t] of [['resin-anycubic-photon-touch','system','navigation'],['resin-anycubic-photon-touch','service','help'],['resin-elegoo-saturn3-ultra-touch','screen-exposure','diagnostics'],['resin-elegoo-saturn3-ultra-touch','system-settings','navigation']]){const r=d.screens.find(x=>x.interface_id===i&&x.screen_id===s);expect(r.current_type_id).toBe(t);expect(caveat(r)).toBe(null);expect(r.entity_review_status).toBe('legacy-unverified');}
 for(const s of ['area-fill','platform-tank'])expect(caveat(d.screens.find(x=>x.interface_id==='resin-prusa-sl1-touch'&&x.screen_id===s))).toContain('Functional classification uncertain');
 });

 test('Epilog source-bound purposes resolve without accepting independent shortcut aggregate',async()=>{
 const d=await Bun.file(new URL('./classification-review-coverage.json',import.meta.url)).json();
 for(const [i,s,t] of [['laser-epilog-legend-36ext-2010','config_serial','machine-settings'],['laser-epilog-zing-keypad','machine-settings','service-calibration']]){const r=d.screens.find(x=>x.interface_id===i&&x.screen_id===s);expect(r.current_type_id).toBe(t);expect(caveat(r)).toBe(null);expect(r.entity_review_status).toBe('legacy-unverified');}
 expect(caveat(d.screens.find(x=>x.interface_id==='laser-epilog-zing-keypad'&&x.screen_id==='twokey'))).toContain('Functional classification uncertain');
 });
