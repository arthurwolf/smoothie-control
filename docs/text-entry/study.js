function mount(root,direct){
const modes=root.id==="modes"
const profiles=[
 ['Round',360,360,'Four columns keep letters away from the narrow rim. Choose a group, then a character.'],
 ['Tall bar',172,640,'Three columns replace ten narrow keys. The cursor controls sit below the path so the draft gets the full width.'],
 ['Compact',600,450,'Direct letters and digits share the screen with a separate row for path punctuation. Files opens a full-width list.'],
 ['Wide',800,480,'A live folder list beside the keys keeps similar filenames visible while you edit.'],
 ['Rotated bar',640,172,'The bar keeps four rows of letters and digits. Editing actions sit beside the field to save height.']
]
const drafts=['/sd/plate_03.nc','','/sd/fixtures/aluminium_mounting_plate_revision_03.nc']
const tree={'/sd/':['fixtures/','archive/','plate_01.nc','plate_02.nc','plate_03.nc','plate_12.nc','panel.svg','bracket.nc','cover.nc','spacer.nc','test.gcode','wheel.nc'],'/sd/fixtures/':['aluminium_mounting_plate_revision_02.nc','aluminium_mounting_plate_revision_03.nc'],'/sd/archive/':[]}
const $=s=>root.querySelector(direct?s.replace('#','#'+root.id+'-'):s)
if(direct){
 profiles[0][3]='The widest part of the circle holds the ten-key QWERTY row. The shorter rows follow the rim.'
 profiles[1][3]='Four alphabetical columns give each letter more than twice the width of a ten-column row.'
}
if(modes){
 const notes=[
 'Four alphabetical rows follow the circle. Eight letters span the widest row. Shift sits beside F and Space beside Z. This gives up familiar QWERTY positions for wider keys.',
 'Three columns replace four. Nine rows hold A through Z with Shift beside Z. Numbers and punctuation move off the letter layout.',
 'QWERTY stays familiar. The selector shares the toolbar with editing controls, leaving three deep rows for letters.',
 'Keep digits above the letters for mixed filenames. The file suggestions stay alongside the keys. Use 123 for a larger number pad.',
 'Moving the selector to the left gives the three QWERTY rows the full remaining height. Space and Shift sit beside the bottom letters.'
 ]
 profiles.forEach((p,i)=>p[3]=notes[i])
}
let index=modes?1:0,actual=false
function append(host,tag,cls='',text=''){
 const e=document.createElement(tag);e.className=cls;e.textContent=text;host.append(e);return e
}
function button(host,text,action,cls=''){
 const b=append(host,'button',cls,text);b.onclick=action;return b
}
function row(host,height,cls=''){
 const r=append(host,'div','line '+cls)
 if(height)r.style.flex='0 0 '+height+'px'
 return r
}
function fit(){
 for(const p of root.querySelectorAll('.panel')){
 const outer=p.parentElement,scale=actual?1:Math.min(1,outer.parentElement.clientWidth/p.offsetWidth)
 outer.style.width=p.offsetWidth*scale+'px';outer.style.height=p.offsetHeight*scale+'px';p.style.transform='scale('+scale+')'
 }
}
function compare(){
 const [name,w,h,note]=profiles[index],circle=index===0,tall=index===1,short=index===4,wide=index===3,grouped=circle||tall
 const task=$('#task').selectedIndex,sample=drafts[task]||''
 $('#guide').textContent=[
 'Change plate_03.nc to plate_02.nc. Tap before the dot or use the arrows in the proposal. Try Files to skip typing.',
 'Enter /sd/plate_02.nc. Compare how often you switch keyboards to type a slash, underscore or digit.',
 'Correct revision_03 to revision_02 without changing the extension. Tap the proposed field to move within the path.',
 'Open fixtures/ and inspect revision 02. Return to the root and try finding plate_02.nc by typing only 02 in Filter.'
 ][task]
 if(modes&&task===0)$('#guide').textContent='Change plate_03.nc to plate_02.nc. Move left three places, delete 3, then use 123 to enter 2.'
 $('#why').textContent=note
 Array.from($('#sizes').children).forEach((b,i)=>b.setAttribute('aria-pressed',i===index))
 $('article').replaceChildren()
 function panel(label){
 const card=append($('article'),'div','card'),head=append(card,'header','',label),counter=append(head,'span','','0 taps')
 const p=append(append(append(card,'div','well'),'div','size'),'div','panel '+(circle?'round':tall?'tall':short?'short':''))
 p.style.width=w+'px';p.style.height=h+'px'
 let count=0;p.addEventListener('click',e=>{if(e.target.closest('button,input'))counter.textContent=++count+' taps'},true)
 return p
 }
 const scan=direct&&!modes&&$('#source').selectedIndex===1
 const left=panel(modes?'Previous · One tap':direct?(scan?'Browser · Button groups':'Browser · Touch grid'):'Now · Browser editor'),right=panel(modes?'Larger keys · Try it':'Proposal · Try it')
 const viewport={width:w,height:h,shape:circle?'round':'rect'}
 function screen(host,title){
 host.replaceChildren()
 const s=append(host,'div','stack');s.style.fontSize=(tall?16:short?15:circle?17:21)+'px'
 if(title)append(s,'div','title',title)
 return s
 }
 function current(initial){
 left.replaceChildren()
 const m=new EntryModel(default_entry_config({initial,mode:scan?'scan':'grid',title:'Controller file path',max_length:128}))
 const controller={view:()=>m.layout(w,h,circle,0),pick:i=>{
 m.apply({op:'pick',index:m.pick_index_for_cell(i)})
 if(m.outcome==='editing')return overlay.render()
 const value=m.outcome==='cancelled'?initial:m.draft
 const s=screen(left,'Exact path')
 append(s,'div','text',value||'Empty path')
 const r=row(s,40,'actions')
 button(r,'Edit',()=>current(value))
 button(r,'Files',()=>browse('/sd/'))
 }}
 const overlay=new EntryOverlay(left,controller,()=>({viewport}))
 overlay.render()
 if(direct){
 $('#measure').textContent=(scan?'In this browser example, click a group to inspect its characters. On the panel, touching the grouped view switches modes.':'The left side uses the current browser touch layout. The proposal keeps the letters in place while you change symbols.')+' Tap counts exclude physical keystrokes.'
 return
 }
 const key=controller.view().cells[0].box
 $('#measure').textContent='Current first digit key at '+w+' × '+h+' pixels measures '+key.w+' × '+key.h+' pixels. '+(grouped?'The proposal trades one-tap letters for larger targets.':'The proposal keeps direct letter keys.')+' Tap counts include field taps and exclude physical keystrokes.'
 }
 function browse(dir,find=false){
 const s=screen(left,'Files')
 const top=row(s,short?31:38)
 button(top,'Refresh',()=>browse(dir,find))
 button(top,'Find',()=>browse(dir,!find))
 const l=append(s,'div','list old')
 if(find){
 append(l,'div','','Filename starts with')
 const field=append(l,'input');field.placeholder='Prefix';field.setAttribute('aria-label','Prefix')
 button(l,'Find in folder',()=>populate(field.value))
 button(l,'Exact path',()=>current(dir))
 }
 const table=append(l,'div','table')
 function populate(prefix){
 table.replaceChildren()
 const hdr=row(table,30);for(const h of ['File','Size','Review','More'])append(hdr,'span','',h)
 if(dir!='/sd/')button(table,'..',()=>browse('/sd/'))
 for(const [i,file] of tree[dir].entries()){
 if(!file.startsWith(prefix))continue
 if(file.endsWith('/')){button(table,file,()=>browse(dir+file));continue}
 const r=row(table,44)
 function inspect(){
 const view=screen(left,'Review')
 append(view,'div','text',dir+file)
 button(row(view,40,'actions'),'Back to files',()=>browse(dir))
 }
 button(r,file,inspect);append(r,'span','',(12+i)+' kB');button(r,'View',inspect);button(r,'…',()=>{const v=screen(left,'More');append(v,'div','text',dir+file);button(row(v,40,'actions'),'Back',()=>browse(dir))})
 }
 }
 populate('')
 }
 if(modes){
 editor(left,false)
 editor(right,true)
 const measure=()=>{
 const description=panel=>{
 const letters=[...panel.querySelectorAll('.letter')]
 if(!letters.length)return ''
 return ['offsetWidth','offsetHeight'].map(dim=>Math.min(...letters.map(k=>k[dim]))).join(' × ')
 }
 const before=description(left),after=description(right)
 $('#measure').textContent=before&&after?'Letter keys in ABC mode　 '+before+' px  →  '+after+' px':'Browse the same sample folders on both panels.'
 }
 measure()
 }else{
 if(task===3){browse('/sd/');$('#measure').textContent='The current table separates File, Size, Review and More. This reconstruction condenses those actions and uses a browser field for the prefix. The proposal gives the full row to the name and moves details into review.'}
 else current(sample)
 editor(right,false)
 }
 function editor(right,large){
 let value=sample,saved=sample,pos=value.length,folder=value.slice(0,value.lastIndexOf('/')+1)||'/sd/',query='',mode=task===3?'files':'path',bank='',caps=false,symbols=false
 const scroll={}
 function move(next){
 mode=next;bank='';symbols=false;caps=false;pos=mode==='filter'?query.length:value.length;draw()
 }
 function choose(file){
 if(file.endsWith('/')){folder+=file;query='';move('files');return}
 value=saved=folder+file;move('review')
 }
 function list(host,filter){
 const l=append(host,'div','list'),id=folder+':'+filter
 const entries=tree[folder]||[]
 const found=entries.filter(x=>x.toLowerCase().includes(filter.toLowerCase()))
 if(!found.length)append(l,'div','text',entries.length?'No matches':'Empty folder')
 for(const file of found)button(l,file,()=>choose(file))
 l.scrollTop=scroll[id]||0;l.onscroll=()=>scroll[id]=l.scrollTop
 }
 function draw(){
 const filtering=mode==='filter',editing=filtering||mode==='path',height=short?32:grouped?37:48
 const s=screen(right,editing?(short?'':filtering?'Filter '+folder:'File path'):mode==='files'?folder:'Review path')
 if(mode==='files'){
 const top=row(s,height)
 button(top,'Up',()=>{folder='/sd/';query='';draw()}).disabled=folder==='/sd/'
 button(top,'Filter',()=>move('filter'))
 if(query)button(top,'Clear',()=>{query='';draw()})
 list(s,query)
 const bottom=row(s,height,'actions')
 button(bottom,'Edit path',()=>move('path'))
 return
 }
 if(mode==='review'){
 append(s,'div','text',value||'Empty path')
 const r=row(s,height,'actions')
 button(r,'Files',()=>move('files'));button(r,'Edit',()=>move('path'))
 return
 }
 if(large)s.classList.add('large',wide?'roomy':'standard')
 else if(direct)s.classList.add('single')
 const line=row(s,large&&circle?34:large&&short?39:height)
 if(short)append(line,'label','',filtering?'Filter':'Path')
 const input=append(line,'input');input.value=filtering?query:value;input.maxLength=filtering?120:128
 input.setAttribute('aria-label',filtering?'Filter files':'File path');input.inputMode='none';input.spellcheck=false;input.autocapitalize='off'
 const controls=large?(grouped?row(s,circle?32:38):line):grouped?row(s,height):line
 const update=()=>{
 pos=input.selectionStart
 if(filtering)query=input.value;else value=input.value
 if(wide){side.replaceChildren();append(side,'div','title',folder);list(side,filtering?query:value.split('/').pop().split('_')[0])}
 if(!filtering)commit.disabled=!value.trim()
 }
 function caret(n){pos=Math.min(input.value.length,Math.max(0,n));input.focus({preventScroll:true});input.setSelectionRange(pos,pos)}
 function insert(key){
 let a=input.selectionStart,b=input.selectionEnd
 if(key==='Del'){if(a===b)a=Math.max(0,a-1);key=''}
 if(input.value.length-b+a+key.length>input.maxLength)return
 input.setRangeText(key,a,b,'end');caret(a+key.length);update()
 }
 input.oninput=update;input.onselect=input.onclick=()=>pos=input.selectionStart
 button(controls,'←',()=>caret(input.selectionStart-1),'arrow')
 button(controls,'→',()=>caret(input.selectionEnd+1),'arrow')
 button(controls,'Del',()=>insert('Del'))
 const work=append(s,'div','workspace'),keys=append(work,'div','keys'),side=wide?append(work,'div','side'):null
 const actions=short?line:row(s,height,'actions')
 button(actions,'Cancel',()=>{if(filtering){query=previous;move('files')}else{value=saved;move('review')}})
 if(!filtering)button(actions,'Files',()=>{query='';move('files')})
 const commit=button(actions,filtering?'Show':'Review',()=>{if(filtering)move('files');else{saved=value;move('review')}},'primary')
 let page=0
 function directKeys(){
 const sets=["1234567890", "!@#$%&*+()", "[]{}:;=,~?", "<>|^\\`\"'./"]
 const digits=sets[page]
 const rows=tall?[digits.slice(0,5),digits.slice(5),'abcd','efgh','ijkl','mnop','qrst','uvwx','yz._',['Shift','/','-','Space']]:
 short?[digits,'qwertyuiop','asdfghjkl/.',[...'zxcvbnm','Shift','_','-','Space']]:
 [digits,'qwertyuiop','asdfghjkl','zxcvbnm',['Shift','/','_','-','.','Space']]
 for(const [i,items] of rows.entries()){
 const r=row(keys)
 for(const k of items){
 const letter=/^[a-z]$/.test(k),label=caps&&letter?k.toUpperCase():k
 const b=button(r,label,()=>{
 if(k==='Shift')caps=!caps
 else{insert(k==='Space'?' ':label);if(!letter||!caps)return;caps=false}
 keyrows()
 },letter?'letter':k==='Shift'&&caps?'primary':'special')
 if(k==='Shift')b.setAttribute('aria-pressed',caps)
 }
 }
 }
 if(large){
 buildModes({s,keys,controls,work,tall,circle,short,wide,button,row,insert})
 }else if(direct){
 const flip=button(controls,'#+',()=>{
 page=(page+1)%4;flip.textContent=['#+','[]','<>','123'][page];keyrows()
 },'flip')
 flip.title='Cycle symbols and numbers'
 }
 function keyrows(){
 keys.replaceChildren()
 if(direct)return directKeys()
 const groups=['abc','def','ghi','jkl','mno','pqr','stu','vwx','yz','123','456','789']
 const rows=grouped?(bank?[[...bank,'Back']]:[groups.slice(0,4),groups.slice(4,8),groups.slice(8)]):['1234567890','qwertyuiop','asdfghjkl','zxcvbnm']
 if(grouped){
 if(tall&&!bank)rows.splice(0,3,...[0,3,6,9].map(n=>groups.slice(n,n+3)))
 if(tall)rows.push(['0','/','.'],['_','-','#+'],['Shift','Space']);else rows.push(['0','/','.','_'],['Shift','-','Space','#+'])
 }else if(short){
 rows[2]=[...rows[2],'/','.'];rows[3]=[...rows[3],'Shift','_','-','Space','#+']
 }else rows.push(['Shift','/','_','-','.','Space','#+'])
 if(symbols)rows.splice(0,rows.length,...(grouped?['!@#$','%&+','=','(),~',['abc','Del']]:['!@#$%^&*()','[]{}+=~',';:,?<>|','"\'\\\u0060',['abc','Space','Del']]))
 for(const items of rows){
 const r=row(keys)
 for(const k of items){
 const group=grouped&&!symbols&&!bank&&groups.includes(k)
 const label=caps&&(group||k.length===1)?k.toUpperCase():k
 button(r,label,()=>{
 if(symbols&&k==='abc'){symbols=false;keyrows();return}
 if(group){bank=k;keyrows();return}
 if(k==='Back')bank=''
 else if(k==='Shift')caps=!caps
 else if(k==='#+'){symbols=true;bank=''}
 else{insert(k==='Space'?' ':label);bank='';caps=false}
 keyrows()
 },(k.length>1&&!group?'special ':'')+(caps&&k==='Shift'?'primary':''))
 }
 }
 }
 if(!large)keyrows();input.setSelectionRange(pos,pos);update()
 if(pos)input.scrollLeft=input.scrollWidth
 }
 let previous=''
 right.addEventListener('click',e=>{if(e.target.textContent==='Filter')previous=query},true)
 draw();fit()
 }
}
profiles.forEach(([name,w,h],i)=>button($('#sizes'),name+' · '+w+' × '+h,()=>{index=i;compare()}))
$('#reset').onclick=$('#task').onchange=compare
$('#zoom').onclick=()=>{actual=!actual;$('#zoom').textContent=actual?'Fit panels':'Actual pixels';fit()}
if(direct&&!modes)$('#source').onchange=compare
 window.addEventListener('resize',fit)
 root.addEventListener('toggle',()=>{if(root.open)fit()})
 compare()
}
mount(document.querySelector('#original'),false)
mount(document.querySelector('#direct'),true)

mount(document.querySelector('#modes'),true)

/** One shared draft, with independent character layouts for the five display shapes. */
function buildModes({s,keys,controls,work,tall,circle,short,wide,button,row,insert}){
 const selector=document.createElement('div')
 selector.className='segments'
 selector.setAttribute('role','group')
 selector.setAttribute('aria-label','Keyboard mode')
 if(short)work.prepend(selector)
 else if(tall)s.insertBefore(selector,work)
 else controls.append(selector)
 let active=0,shift=false
 const alphabet=tall?['abc','def','ghi','jkl','mno','pqr','stu','vwx',['y','z','Shift']]:
 circle?[[...'abcdef','Shift'],'ghijklmn','opqrstu',[...'vwxyz','Space']]:
 ['qwertyuiop','asdfghjkl',['Shift',...'zxcvbnm','Space']]
 if(wide)alphabet.unshift('1234567890')
 if(tall)button(controls,'Space',()=>insert(' '),'space')
 const numberRows=tall?['123','456','789','/0.','_-+','(),','=:~']:
 circle?['12345','67890','/._-+','(),=:']:
 ['12345','67890','/._-+(),=:']
 const marks=['!@#$%','^&*()','[]{}','<>?~',';:|,','"\'\\`','+-=/','._']
 const flat=marks.join('')
 const symbols=tall?flat.match(/.{1,3}/g):circle?flat.match(/.{1,7}/g):flat.match(/.{1,11}/g)
 const pages=[alphabet,numberRows,symbols]
 function toggleShift(){
 shift=!shift
 paint()
 }
 function paint(){
 for(const [i,b] of [...selector.children].entries())b.setAttribute('aria-pressed',String(i===active))
 keys.replaceChildren()
 keys.dataset.face=['letters','numbers','symbols'][active]
 for(const items of pages[active]){
 const line=row(keys)
 for(const key of items){
 const letter=/^[a-z]$/.test(key)
 const label=shift&&letter?key.toUpperCase():key
 const b=button(line,label,()=>{
 if(key==='Shift')return toggleShift()
 insert(key==='Space'?' ':label)
 if(letter&&shift){shift=false;paint()}
 },letter?'letter':key.length>1?'special':'glyph')
 if(key==='Shift')b.setAttribute('aria-pressed',String(shift))
 }
 }

 }
 for(const [i,label] of ['ABC','123','#+='].entries()){
 button(selector,label,()=>{active=i;shift=false;paint()})
 }
 paint()
}
