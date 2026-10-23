/* Chapter 11 settings skin and metadata-driven editing. Local drafts only. */
(() => {
'use strict';
const {Demo,element}=window.AdvancedInput;
const data=window.RefinementSettingsData,P=Demo.prototype;
const active=demo=>demo.root.dataset.refinement==='true'&&demo.kind==='config';
const old_settings=P.settings;
P.settings=function(){const records=old_settings.call(this);return active(this)?records.map(data.enrich):records;};
const old_row=P.setting_row;
P.setting_row=function(original){
 if(!active(this))return old_row.call(this,original);
 const item=data.enrich(original),s=this.state,key=item.section+'.'+item.name;
 const changed=Object.hasOwn(s.config,key),value=s.config[key]??item.default??'',boolean=/^(boolean|bool)$/.test(item.type);
 const row=element('div','av-setting-row rf-setting-row'+(changed?' av-dirty':''));this.body.append(row);
 const button=this.button(item.name+' = '+String(value),()=>this.edit_setting(item),row,'av-setting-main rf-setting-button');
 button.replaceChildren(element('code','rf-setting-name',item.name),element('span','rf-setting-equals','='),element('code','rf-setting-value',String(value)===''?'""':String(value)));
 button.dataset.help=String(item.description||'').replace(/[`*_]/g,'');button.title=button.dataset.help;
 button.dataset.settingKey=key;button.setAttribute('aria-label',item.name+', '+String(value)+(changed?', modified':'')+', edit');
 if(boolean){button.setAttribute('role','switch');button.setAttribute('aria-checked',String(value===true||value==='true'));}
 if(changed){const reset=this.button('Reset '+item.name,()=>{delete s.config[key];this.render();},row,'rf-setting-reset');reset.title='Restore configuration value: '+String(item.default??'');}
 if(item.type==='unknown')button.append(element('small','rf-setting-readonly','Read only'));
};
function commit(demo,value){
 const context=demo.state.refinement_setting;if(!context)return;
 const error=data.validate(value,context.meta);
 if(error){demo.state.notice=error;demo.render();return;}
 demo.state.config[context.key]=value;demo.state.number_return=null;demo.state.refinement_setting=null;
 demo.go(context.origin);
}
const old_edit=P.edit_setting;
P.edit_setting=function(original){
 if(!active(this))return old_edit.call(this,original);
 const item=data.enrich(original),s=this.state,type=String(item.type).toLowerCase();
 if(/\$\{|[<>]/.test(item.name)||type==='unknown')return old_edit.call(this,item);
 if(/^(number|integer|float|decimal)$/.test(type)){
  const key=item.section+'.'+item.name,meta=data.constraints(item),current=s.config[key]??item.default??'';
  s.refinement_setting={item,key,origin:s.screen,meta,current};s.editor_description=String(item.description||'');
  this.numeric(current,value=>commit(this,value),item.name);return;
 }
 if(/^(enum|enumeration|choice)$/.test(type)){
  const choices=data.choices(item);
  if(!choices.length){s.notice='No explicit source-defined choices; value retained';this.render();return;}
  return old_edit.call(this,{...item,valid_values:choices});
 }
 return old_edit.call(this,item);
};
const old_presets=P.presets;
P.presets=function(){
 const context=this.state.refinement_setting;
 if(!active(this)||!context)return old_presets.call(this);
 const {item,meta,current}=context;
 this.title.textContent=item.name;
 this.output.textContent=(meta.units?meta.units+' · ':'')+(meta.note||'Source/current values; custom finite number');
 this.body.classList.add('av-presets','av-grid','rf-setting-presets');
 for(const entry of data.presets(item,current,meta)){
  const value=entry.value,label=String(value)+(value===Number(current)?' · current':'');
  const b=this.button(label,()=>commit(this,value),this.body,'rf-setting-preset');
  b.title=entry.reason+(item.units?' · '+item.units:'');
 }
 // A small finite domain is a picker: it cannot produce impossible values.
 if(!meta.options.length)this.button('Custom value',()=>this.go('keypad'),this.body,'rf-setting-custom');
 this.button('Cancel',()=>{this.state.refinement_setting=null;this.state.number_return=null;this.go(context.origin);},this.actions);
 this.help.textContent=this.state.notice||String(item.description||'');
};
const old_keypad=P.keypad;
P.keypad=function(){
 const context=this.state.refinement_setting;
 if(!active(this)||!context)return old_keypad.call(this);
 const s=this.state;this.title.textContent=context.item.name;this.body.classList.add('av-keypad','av-grid');
 for(const value of ['7','8','9','4','5','6','1','2','3','±','0','.']){
  if(value==='.'&&context.meta.integer)continue;
  if(value==='±'&&context.meta.min!==null&&context.meta.min>=0)continue;
  this.button(value,()=>{if(value==='±')s.draft=s.draft.startsWith('-')?s.draft.slice(1):'-'+s.draft;else if(value==='.'&&s.draft.includes('.'))return;else s.draft+=value;this.render();});
 }
 this.button('Delete',()=>{s.draft=s.draft.slice(0,-1);this.render();},this.actions);
 this.button('Clear',()=>{s.draft='';this.render();},this.actions);
 this.button('Apply value',()=>{if(!/^[-+]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(s.draft)){s.notice='Enter a finite number';this.render();return;}commit(this,Number(s.draft));},this.actions);
 this.button('Cancel',()=>{s.refinement_setting=null;s.number_return=null;this.go(context.origin);},this.actions);
 this.help.textContent=s.notice||context.meta.note||String(context.item.description||'');
};
const old_cancel=P.cancel;
P.cancel=function(){const context=this.state.refinement_setting;if(active(this)&&context){this.state.refinement_setting=null;this.state.number_return=null;this.go(context.origin);return;}return old_cancel.call(this);};
const old_config=P.config;
P.config=function(){
 if(!active(this))return old_config.call(this);
 const s=this.state;
 if(s.screen==='config-search'){
  const query=String(s.settings_query||'').toLowerCase();this.title.textContent='Find settings';
  const matches=this.settings().filter(item=>(item.section+'.'+item.name+' '+String(item.description||'')).toLowerCase().includes(query));
  this.output.textContent='“'+query+'” · '+matches.length+' results';this.body.classList.add('av-list','av-setting-list');
  for(const item of matches){const qualified={...item,name:item.name};this.setting_row(qualified);const row=this.body.lastElementChild;row.querySelector('.rf-setting-name').textContent=item.section+'.'+item.name;}
  this.button('New search',()=>this.search_settings(),this.actions);this.button('Back',()=>this.go('config'),this.actions);return;
 }
 old_config.call(this);
 if(s.screen==='config'||s.screen==='config-section')this.button('Find setting',()=>this.search_settings(),this.nav,'rf-settings-find');
};
P.search_settings=function(){const s=this.state;s.draft=s.settings_query||'';this.text('text',value=>{s.settings_query=value.trim();this.go('config-search');});};
window.RefinementSettings=Object.freeze({commit,is_active:active});
})();
