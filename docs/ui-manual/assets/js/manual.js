/* Progressive enhancement: all article content and links work without JavaScript. */
(() => {
 const nav = document.querySelector('#sidebar');
 const toggle = document.querySelector('#menu-toggle');
 toggle?.addEventListener('click', () => {const open=nav.classList.toggle('open');toggle.setAttribute('aria-expanded',String(open));});
 document.addEventListener('keydown',event=>{if(event.key==='Escape'&&nav?.classList.contains('open')){nav.classList.remove('open');toggle?.setAttribute('aria-expanded','false');toggle?.focus();}});
 const search=document.querySelector('#nav-search');
 search?.addEventListener('input',()=>{const query=search.value.trim().toLowerCase();let count=0;for(const group of document.querySelectorAll('.nav-group')){let visible=0;for(const link of group.querySelectorAll('a')){const match=link.textContent.toLowerCase().includes(query);link.hidden=!match;if(match){visible++;count++;}}group.hidden=visible===0;if(query)group.open=true;}document.querySelector('#search-status').textContent=query?`${count} matching topics`:'';});
 const contents=document.querySelector('#page-contents');
 for(const heading of document.querySelectorAll('article h2, article h3')){if(!heading.id)heading.id=heading.textContent.toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'');const link=document.createElement('a');link.href=`#${heading.id}`;link.textContent=heading.textContent;if(heading.tagName==='H3')link.className='sub';contents?.append(link);}
 for(const pre of document.querySelectorAll('pre')){const button=document.createElement('button');button.className='copy';button.textContent='Copy';button.setAttribute('aria-label','Copy code example');button.addEventListener('click',async()=>{try{await navigator.clipboard.writeText(pre.querySelector('code')?.textContent??pre.textContent);button.textContent='Copied';}catch{button.textContent='Select code to copy';}});pre.prepend(button);}
 for(const table of document.querySelectorAll('article table')){const wrapper=document.createElement('div');wrapper.className='table-scroll';table.before(wrapper);wrapper.append(table);}
 const viewer=document.querySelector('#image-viewer');const full=viewer?.querySelector('img');
 const close=()=>viewer?.close();viewer?.querySelector('button')?.addEventListener('click',close);full?.addEventListener('click',close);viewer?.addEventListener('click',event=>{if(event.target===viewer)close();});
 for(const image of document.querySelectorAll('article img')){image.tabIndex=0;image.setAttribute('role','button');image.setAttribute('aria-label',`Enlarge: ${image.alt}`);const show=()=>{if(!viewer||!full)return;full.src=image.src;full.alt=image.alt;viewer.querySelector('p').textContent=image.alt;viewer.showModal();};image.addEventListener('click',show);image.addEventListener('keydown',event=>{if(event.key==='Enter'||event.key===' '){event.preventDefault();show();}});}
 const lab=document.querySelector('[data-flex-lab]');if(lab){const update=()=>{const width=Number(lab.querySelector('[name=width]').value);const gap=Number(lab.querySelector('[name=gap]').value);const output=lab.querySelector('.lab-output');output.style.width=`${width}%`;output.style.gap=`${gap}px`;lab.querySelector('output').textContent=`Width ${width}%, gap ${gap}px; grow weights 2 : 1 : 1.`;};lab.addEventListener('input',update);update();}
})();
