/* Gossip Tracker frontend - only draws things; every answer comes from the C engine via POST /api */
const NS='http://www.w3.org/2000/svg',$=s=>document.querySelector(s),
E=(t,c,h)=>{const e=document.createElement(t);if(c)e.className=c;if(h!=null)e.innerHTML=h;return e},
esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])),
S=(t,a,p)=>{const e=document.createElementNS(NS,t);for(const k in a)e.setAttribute(k,a[k]);if(p)p.append(e);return e};
let people=[],byId={},fields=[];const pages={};
async function api(...a){const r=await fetch('/api',{method:'POST',body:a.map(x=>String(x??'').replace(/[|\r\n]/g,' ')).join('|')}),j=await r.json();if(!j.ok)throw Error(j.error);return j}
async function load(){const g=await api('GRAPH');people=g.people;fields=g.fields||[];byId={};people.forEach(p=>byId[p.id]=p);$('#names').innerHTML=people.map(p=>`<option value="${esc(p.name)}">`).join('');return g}
function toast(t,bad){const d=E('div','toast'+(bad?' bad':''),esc(t));document.body.append(d);setTimeout(()=>d.remove(),3200)}
const col=b=>b?`hsl(${[...b].reduce((h,c)=>(h*31+c.charCodeAt(0))%360,7)},65%,55%)`:'#8a97b0',
bar=w=>`<span class=bar><i style="width:${w}%;background:hsl(${w*1.2},75%,50%)"></i></span> ${w}`,
chip=id=>`<span class=chip style="border-color:${col(byId[id]?.branch)}">${byId[id]?.flag==1?'🚩 ':byId[id]?.flag==2?'✅ ':''}${esc(byId[id]?.name??id)}</span>`,
SO={manual:0,minw:0,susp:0},optStr=()=>`manual:${SO.manual};minw:${SO.minw};susp:${SO.susp}`,
chain=(p,w,ty)=>p.map((id,i)=>{const au=ty&&!ty[i];return chip(id)+(i<p.length-1?`<span class="arr${au?' auto':''}" title="${au?'auto edge (unconfirmed)':'manual edge'}">${w?(au?'┄':'─')+w[i]+(au?'┄':'─')+'→':'→'}</span>`:'')}).join(''),
ds=t=>`<span class=ds>Data structures: ${t}</span>`,
unc='<span class="tag unc">auto-path · unconfirmed</span>',
why=x=>{const L=x.path.slice(0,-1).map((id,i)=>x.why&&x.why[i]&&x.why[i].length?`<div class=why>${chip(id)} ┄ ${chip(x.path[i+1])} ${x.why[i].map(t=>`<span class=tag>${esc(t)}</span>`).join('')}</div>`:'').join('');return L?`<div class=info><b>What makes these edges auto (not confirmed):</b>${L}</div>`:''};

/* ---------- zoomable / pannable SVG ---------- */
function zoomSVG(box){box.innerHTML='';const svg=S('svg',{}),g=S('g',{},svg);box.append(svg);let k=1,x=0,y=0,d=null;
 const ap=()=>g.setAttribute('transform',`translate(${x},${y}) scale(${k})`),
 zoom=f=>{const px=box.clientWidth/2,py=box.clientHeight/2;x=px-(px-x)*f;y=py-(py-y)*f;k*=f;ap()},
 fit=()=>{const b=g.getBBox();if(!b.width)return;const W=box.clientWidth,H=box.clientHeight;k=Math.min(W/(b.width+90),H/(b.height+90),2);x=W/2-(b.x+b.width/2)*k;y=H/2-(b.y+b.height/2)*k;ap()};
 svg.onwheel=e=>{e.preventDefault();const r=svg.getBoundingClientRect(),px=e.clientX-r.left,py=e.clientY-r.top,f=e.deltaY<0?1.15:1/1.15;x=px-(px-x)*f;y=py-(py-y)*f;k*=f;ap()};
 svg.onpointerdown=e=>{if(e.target===svg){d=[e.clientX-x,e.clientY-y];svg.setPointerCapture(e.pointerId)}};
 svg.onpointermove=e=>{if(d){x=e.clientX-d[0];y=e.clientY-d[1];ap()}};svg.onpointerup=()=>d=null;
 const zc=E('div','zc','<button>+</button><button>−</button><button>⤢</button>');box.append(zc);
 const [a,b,c]=zc.children;a.onclick=()=>zoom(1.3);b.onclick=()=>zoom(1/1.3);c.onclick=fit;return{svg,g,fit}}

/* ---------- graph bubbles (force layout) ---------- */
function drawGraph(box,nodes,edges,o={}){
 const z=zoomSVG(box),W=box.clientWidth||800,H=box.clientHeight||520,idx={};nodes=nodes.map(p=>({...p}));
 nodes.forEach((p,i)=>{idx[p.id]=i;p.x=W/2+Math.cos(i*2.4)*(30+i*6);p.y=H/2+Math.sin(i*2.4)*(30+i*6)});
 const L=edges.filter(e=>idx[e.u]!=null&&idx[e.v]!=null);
 for(let t=0;t<250;t++){const c=1-t/250;
  for(let i=0;i<nodes.length;i++)for(let j=i+1;j<nodes.length;j++){const a=nodes[i],b=nodes[j],dx=a.x-b.x,dy=a.y-b.y,d=Math.hypot(dx,dy)||.1,f=Math.min(20,2500/(d*d))*c;a.x+=dx/d*f;a.y+=dy/d*f;b.x-=dx/d*f;b.y-=dy/d*f}
  L.forEach(e=>{const a=nodes[idx[e.u]],b=nodes[idx[e.v]],dx=b.x-a.x,dy=b.y-a.y,d=Math.hypot(dx,dy)||.1,f=(d-90)*.02*c;a.x+=dx/d*f;a.y+=dy/d*f;b.x-=dx/d*f;b.y-=dy/d*f});
  nodes.forEach(a=>{a.x+=(W/2-a.x)*.01;a.y+=(H/2-a.y)*.01})}
 const dim=id=>o.hl&&!o.hl.has(id)?.2:1,lines=L.map(e=>{const l=S('line',{stroke:e.manual?'#7e8cff':'#56627f','stroke-width':1+e.w/20,'stroke-dasharray':e.manual?'':'4 3',opacity:Math.min(dim(e.u),dim(e.v))*.8},z.g);S('title',{},l).textContent=`${byId[e.u]?.name} — ${byId[e.v]?.name}: ${e.w}`;return[l,e]}),
 pos=()=>lines.forEach(([l,e])=>{const a=nodes[idx[e.u]],b=nodes[idx[e.v]];l.setAttribute('x1',a.x);l.setAttribute('y1',a.y);l.setAttribute('x2',b.x);l.setAttribute('y2',b.y)});pos();
 nodes.forEach(p=>{const gr=S('g',{opacity:dim(p.id),style:'cursor:pointer'},z.g),r=8+Math.min(p.degree||0,10)*1.6,
  c=S('circle',{r,fill:col(p.branch),stroke:p.flag==1?'#ff4d4d':p.flag==2?'#4dd37a':'#fff','stroke-width':p.flag||o.hl&&o.hl.has(p.id)?3:1},gr),t=S('text',{'text-anchor':'middle',fill:'#dfe6ff','font-size':11,dy:r+12},gr);t.textContent=p.name;
  const mv=()=>{c.setAttribute('cx',p.x);c.setAttribute('cy',p.y);t.setAttribute('x',p.x);t.setAttribute('y',p.y)};mv();
  S('title',{},gr).textContent=`${p.name}\n${p.branch||'-'} · ${p.floor||'-'} · ${p.district||'-'} ${p.state||''}\nClubs: ${(p.clubs||[]).join(', ')||'-'}`;
  let drag=0;gr.onpointerdown=e=>{drag=1;gr.setPointerCapture(e.pointerId);e.stopPropagation()};
  gr.onpointermove=e=>{if(drag){const q=z.svg.createSVGPoint();q.x=e.clientX;q.y=e.clientY;const w=q.matrixTransform(z.g.getScreenCTM().inverse());p.x=w.x;p.y=w.y;mv();pos();drag=2}};
  gr.onpointerup=()=>{if(drag==1&&o.click)o.click(p);drag=0}});
 z.fit()}

/* ---------- rooted tree ---------- */
function drawTree(box,d){const z=zoomSVG(box),ch={},pos={};let leaf=0;d.nodes.forEach(n=>(ch[n.parent]=ch[n.parent]||[]).push(n));
 (function go(id,dep){const k=ch[id]||[];k.forEach(c=>go(c.id,dep+1));pos[id]={x:k.length?(pos[k[0].id].x+pos[k[k.length-1].id].x)/2:leaf++*110,y:dep*110}})(d.root,0);
 d.nodes.forEach(n=>{if(n.parent<0)return;const a=pos[n.parent],b=pos[n.id];S('path',{d:`M${a.x},${a.y} C${a.x},${(a.y+b.y)/2} ${b.x},${(a.y+b.y)/2} ${b.x},${b.y}`,fill:'none',stroke:`hsl(${n.w*1.2},75%,50%)`,'stroke-width':1+n.w/15,'stroke-dasharray':n.manual?'':'5 4'},z.g);
  const t=S('text',{x:(a.x+b.x)/2+6,y:(a.y+b.y)/2,fill:'#9fb0e0','font-size':10},z.g);t.textContent=n.w});
 d.nodes.forEach(n=>{const p=pos[n.id],r=n.id==d.root?26:20;S('circle',{cx:p.x,cy:p.y,r,fill:col(byId[n.id]?.branch),stroke:n.id==d.root?'#fff':n.confirmed?'#0b1020':'#e0a030','stroke-width':3,'stroke-dasharray':n.confirmed?'':'3 2'},z.g);
  const t=S('text',{x:p.x,y:p.y+r+13,'text-anchor':'middle',fill:'#dfe6ff','font-size':11},z.g);t.textContent=byId[n.id]?.name;
  const c=S('text',{x:p.x,y:p.y+4,'text-anchor':'middle',fill:'#000','font-size':10},z.g);c.textContent=n.id==d.root?'root':n.cost});z.fit()}

/* ---------- person form (used by Add Vertex / Add Edge / edit) ---------- */
function pform(title){const el=E('div','card pf',`<h3>${title}</h3><label>Name *<input class=n list=names></label><label>Branch<select class=b></select></label><label>Floor<select class=f></select></label><label>State / UT<select class=s></select></label><label>District<select class=d></select></label><label>Clubs (comma separated, max 5)<input class=c></label><label>Flag (optional)<select class=fl><option value="">—<option value=1>🚩 Suspect<option value=2>✅ Safe</select></label>`+fields.map(f=>`<label>${esc(f.name)} <small>(auto edge ${f.weight||'off'})</small><input class=x></label>`).join('')),q=c=>el.querySelector('.'+c);let id='';
 const fill=(s,o)=>s.innerHTML='<option value="">—</option>'+o.map(x=>`<option value="${esc(x[0])}">${esc(x[1])}</option>`).join(''),dup=a=>a.map(x=>[x,x]);
 fill(q('b'),BRANCHES);fill(q('f'),dup(FLOORS));fill(q('s'),dup([...Object.keys(STATES),...Object.keys(UNION_TERRITORIES)]));
 const dist=()=>fill(q('d'),dup(DISTRICTS[q('s').value]||[]));dist();q('s').onchange=dist;
 const set=o=>{id=o.id??'';q('n').value=o.name||'';q('b').value=o.branch||'';q('f').value=o.floor||'';q('s').value=o.state||'';dist();q('d').value=o.district||'';q('c').value=(o.clubs||[]).join(', ');q('fl').value=o.flag||'';el.querySelectorAll('.x').forEach((x,k)=>x.value=(o.extra||[])[k]||'')};
 q('n').onchange=()=>{if(id==='' ){const o=people.find(x=>x.name.toLowerCase()==q('n').value.trim().toLowerCase());if(o){set(o);id=''}}};
 return{el,set,name:()=>q('n').value.trim(),id:()=>id,get:()=>[id,q('n').value.trim(),q('b').value,q('f').value,q('s').value,q('d').value,q('c').value.split(',').map(s=>s.trim()).filter(Boolean).slice(0,5).join(','),...[...el.querySelectorAll('.x')].map(x=>x.value.trim()),q('fl').value]}}
function picker(label){const el=E('label','',label+'<input list=names placeholder="type a name">'),i=el.querySelector('input');
 return{el,set:id=>i.value=byId[id].name,id:()=>{const p=people.find(x=>x.name.toLowerCase()==i.value.trim().toLowerCase());if(!p)throw Error('Choose '+label.toLowerCase()+' from the list');return p.id}}}
function optBar(cb,noSusp){const ob=E('div','card bar-row','<label>Min edge strength<input type=number min=0 max=100 style="width:90px"></label><label><input type=checkbox class=mo> Ignore auto edges</label>'+(noSusp?'':'<label><input type=checkbox class=su> Suspects only (🚩 + the two people)</label>')),mi=ob.querySelector('input'),mo=ob.querySelector('.mo'),su=ob.querySelector('.su');
 mi.value=SO.minw||'';mo.checked=!!SO.manual;if(su)su.checked=!!SO.susp;
 const ch=()=>{SO.minw=+mi.value||0;SO.manual=mo.checked?1:0;if(su)SO.susp=su.checked?1:0;cb()};mi.onchange=mo.onchange=ch;if(su)su.onchange=ch;return ob}
function ask(m,title,labels,run,pre,oc){m.append(E('h2','',title));const bx=E('div','card bar-row'),ps=labels.map(l=>{const p=picker(l);bx.append(p.el);return p}),b=E('button','btn','Show'),out=E('div');bx.append(b);m.append(bx);
 const go2=async()=>{out.innerHTML='';try{await run(ps.map(p=>p.id()),out)}catch(e){toast(e.message,1)}};b.onclick=go2;
 if(oc)m.append(optBar(()=>{if(out.innerHTML)go2()}));
 m.append(out);if(pre!=null){ps[0].set(pre);go2()}return go2}

/* ---------- pages ---------- */
pages.graph=async m=>{const g=await load();m.append(E('h2','',`Graph <small>${g.people.length} people · ${g.edges.length} edges · dashed = auto edge</small>${ds('dynamic array of people + array of linked adjacency lists · force-directed layout in the browser')}`));
 if(!g.people.length){const b=E('button','btn','Load sample data');b.onclick=async()=>{await api('SAMPLE');go('graph')};m.append(E('p','','Nothing here yet — add people or '),b);return}
 const s=E('input','search'),info=E('div','info','Click a bubble for actions · scroll to zoom · drag the background to pan · drag a bubble to move it'),box=E('div','vis tall');s.placeholder='Highlight people…';m.append(s,box,info);
 const draw=()=>{const q=s.value.toLowerCase();drawGraph(box,g.people,g.edges,{hl:q?new Set(g.people.filter(p=>[p.name,p.branch,p.floor,p.state,p.district,...p.clubs,...p.extra].join(' ').toLowerCase().includes(q)).map(p=>p.id)):null,
  click:p=>{info.innerHTML=`<b>${esc(p.name)}</b> ${esc(p.branch)} ${esc(p.floor)} — `+[['connections','Connections'],['tree','Tree'],['top','Top 10'],['edit','Edit']].map(([k,l])=>`<button data-k=${k}>${l}</button>`).join('');
   info.querySelectorAll('button').forEach(b=>b.onclick=()=>b.dataset.k=='edit'?go('addEdge',{a:p}):go(b.dataset.k,p.id))}})};s.oninput=draw;draw()};
pages.vertices=async m=>{m.append(E('h2','','Vertices <small>(listed in BFS order)</small>'+ds('BFS over every component with queue[] / visited[] arrays · adjacency lists')));const s=E('input','search'),out=E('div','card');s.placeholder='Search name, branch, floor, state, district, club…';m.append(s,out);
 const run=async()=>{const r=await api('VERTICES',s.value);out.innerHTML='<table><tr><th>Name<th>Branch<th>Floor<th>Place<th>Clubs<th>Other<th>Links<th></tr>'+r.people.map(p=>`<tr><td>${p.flag==1?'🚩 ':p.flag==2?'✅ ':''}<b>${esc(p.name)}</b><td>${esc(p.branch)}<td>${esc(p.floor)}<td>${esc(p.district)}${p.state?', '+esc(p.state):''}<td>${p.clubs.map(c=>`<span class=tag>${esc(c)}</span>`).join('')}<td>${p.extra.map((v,k)=>v?`<span class=tag>${esc(fields[k].name)}: ${esc(v)}</span>`:'').join('')}<td>${p.degree}<td><button data-f=${p.id}:1 title="Flag suspect (click again to clear)" style="${p.flag==1?'background:#7a2a2a':''}">🚩</button><button data-f=${p.id}:2 title="Flag safe (click again to clear)" style="${p.flag==2?'background:#1f5a3a':''}">✅</button><button data-e=${p.id}>Edit</button><button data-d=${p.id}>Delete</button>`).join('')+'</table>';
  out.querySelectorAll('[data-f]').forEach(b=>b.onclick=async()=>{const[id,f]=b.dataset.f.split(':');await api('SET_FLAG',id,byId[id].flag==f?'':f);await load();run()});
  out.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>go('addEdge',{a:byId[b.dataset.e]}));
  out.querySelectorAll('[data-d]').forEach(b=>b.onclick=async()=>{if(confirm('Delete '+byId[b.dataset.d].name+' and all their edges?')){await api('DELETE_PERSON',b.dataset.d);await load();run()}})};s.oninput=run;run()};
pages.edges=async m=>{m.append(E('h2','','Edges <small>(adjacency lists parsed)</small>'+ds('array of singly linked adjacency lists, each undirected edge stored in both lists')));const s=E('input','search'),out=E('div','card');s.placeholder='Search by name or exact strength…';m.append(s,out);
 const run=async()=>{const es=(await api('EDGES',s.value)).edges;out.innerHTML='<table><tr><th>Person<th>Person<th>Strength<th>Type<th></tr>'+es.map((e,i)=>`<tr><td>${chip(e.u)}<td>${chip(e.v)}<td>${bar(e.w)}<td>${e.manual?'manual':'auto'}<td><button data-e=${i}>Edit</button><button data-d=${i}>Delete</button>`).join('')+'</table>';
  out.querySelectorAll('[data-e]').forEach(b=>{const e=es[b.dataset.e];b.onclick=()=>go('addEdge',{a:byId[e.u],b:byId[e.v],w:e.w})});
  out.querySelectorAll('[data-d]').forEach(b=>{const e=es[b.dataset.d];b.onclick=async()=>{if(confirm('Delete this edge?')){await api('DELETE_EDGE',e.u,e.v);run()}}})};s.oninput=run;run()};
pages.addVertex=m=>{m.append(E('h2','','Add vertex'+ds('dynamic array of people (realloc) · adjacency lists updated by auto-linking · stacked auto weights')));const F=pform('Person'),b=E('button','btn','Save');m.append(F.el,b);
 b.onclick=async()=>{try{if(!F.name())throw Error('Name is required');const r=await api('SAVE_PERSON',...F.get());toast(`${F.name()} saved · ${r.auto} auto link(s)`);await load();F.set({})}catch(e){toast(e.message,1)}}};
pages.addEdge=(m,o={})=>{m.append(E('h2','',o.b?'Edit edge':o.a?'Edit person <small>(fill Person 2 to also add an edge)</small>':'Add edge <small>(stays open — keep adding)</small>'+ds('singly linked adjacency list insert in both directions (manual edge)')));
 const A=pform('Person 1'),B=pform('Person 2'),row=E('div','two'),w=E('input'),b=E('button','btn','Save'),wl=E('label','','Friendship strength 1-100 (blank = 50)');
 if(o.a)A.set(o.a);if(o.b)B.set(o.b);row.append(A.el,B.el);w.type='number';w.min=1;w.max=100;w.value=o.w||'';w.style.maxWidth='200px';wl.append(w);m.append(row,E('div','card','').appendChild(wl).parentNode,b);
 b.onclick=async()=>{try{const only=!B.name()&&A.id()!=='';if(!A.name()||(!only&&!B.name()))throw Error('Both names are required');
  const ra=await api('SAVE_PERSON',...A.get());let t=`${A.name()} saved`,au=ra.auto;
  if(!only){const rb=await api('SAVE_PERSON',...B.get()),re=await api('ADD_EDGE',ra.id,rb.id,w.value);au+=rb.auto;t=`${re.created?'Edge added':'Edge updated'}: ${A.name()} — ${B.name()} (${re.w})`}
  toast(`${t} · ${au} auto link(s)`);await load();if(o.a)go(o.b?'edges':'vertices');else{A.set({});B.set({});w.value=''}}catch(e){toast(e.message,1)}}};
pages.gangs=async m=>{const r=await api('GANGS');m.append(E('h2','','Gangs <small>(everyone in a gang is connected to everyone)</small>'+ds('array of gangs, each an array of member ids · all-pairs edge insert into adjacency lists (manual edges)')));
 const nb=E('button','btn','➕ New gang');nb.onclick=()=>go('gang');m.append(nb);
 if(!r.gangs.length)m.append(E('div','card info','No gangs yet.'));
 r.gangs.forEach(g=>{const c=E('div','card',`<h3>${esc(g.name)} <small>${g.members.length} members · strength ${g.weight}</small></h3>`+g.members.map(chip).join('')+'<p></p>'),
  ab=E('button','btn','Add members'),db=E('button','','Delete gang');ab.onclick=()=>go('gang',g);
  db.onclick=async()=>{if(confirm(`Forget gang "${g.name}"? (the edges stay)`)){await api('GANG_DELETE',g.name);go('gangs')}};c.append(ab,db);m.append(c)})};
pages.gang=(m,g)=>{m.append(E('h2','',g?`Add to gang: ${esc(g.name)} <small>(new members get connected to everyone in the gang)</small>${ds('gang = array of member ids · each new member gets an edge to every old member in the adjacency lists')}`:'New gang <small>(keep adding members, press Finish to connect everyone to everyone)</small>'+ds('gang = array of member ids · all-pairs edge insert into adjacency lists (manual edges)')));
 const F=pform('Gang member'),ids=g?[...g.members]:[],nw=E('input'),nl=E('label','','Gang name *'),sw=E('input'),sl=E('label','',g?'Gang strength 1-100 (change it to update every edge in the gang)':'Gang friendship strength 1-100 (blank = 50)'),add=E('button','btn','Add to gang'),fin=E('button','btn','Finish'),list=E('div','card','');
 nw.value=g?g.name:'';nw.disabled=!!g;nl.append(nw);sw.type='number';sw.min=1;sw.max=100;sw.style.maxWidth='200px';sl.append(sw);if(g)sw.value=g.weight;
 const show=()=>list.innerHTML=`<h3>Gang so far (${ids.length})</h3>`+(ids.length?ids.map(chip).join(''):'<small>No members yet</small>');show();
 const addMember=async()=>{if(!F.name())throw Error('Name is required');const r=await api('SAVE_PERSON',...F.get());await load();if(!ids.includes(r.id))ids.push(r.id);F.set({});show()};
 add.onclick=async()=>{try{await addMember();toast('Added to gang')}catch(e){toast(e.message,1)}};
 fin.onclick=async()=>{try{if(F.name())await addMember();const r=await api('GANG_SAVE',nw.value,sw.value,ids.join(','));
  toast(`Gang saved · ${r.created} edge(s) added, ${r.updated} updated`);go('gangs')}catch(e){toast(e.message,1)}};
 m.append(E('div','card','').appendChild(nl).parentNode,E('div','card','').appendChild(sl).parentNode,list,F.el,add,fin)};
pages.connections=(m,pre)=>ask(m,'Connections of a person'+ds('graph = array of linked adjacency lists · BFS with queue[] / visited[] / parent[] arrays for indirect paths · probable list by comparing person fields'),['Person'],async([id],out)=>{const r=await api('CONNECTIONS',id);
 out.append(E('div','card',`<h3>Direct (${r.direct.length})</h3>`+r.direct.map(d=>`<div class=row>${chip(d.id)} ${bar(d.w)} <small>${d.manual?'manual':'auto'}</small></div>`).join('')),
  E('div','card',`<h3>Indirect (${r.indirect.length})</h3>`+r.indirect.map(d=>`<div class=row>${chain(d.path)} <small>${d.hops} hops</small></div>`).join('')),
  E('div','card',`<h3>Probable — same branch / floor / district / club (${r.probable.length})</h3>`+r.probable.map(d=>`<div class=row>${chip(d.id)} ${d.reasons.map(x=>`<span class=tag>${esc(x)}</span>`).join('')}</div>`).join('')))},pre);
pages.tree=(m,pre)=>ask(m,'Shortest-path tree'+ds('Dijkstra with dist[] / parent[] / visited[] arrays (manual edges first) · parent[] array forms the rooted tree (dashed = auto edge, amber outline = unconfirmed)'),['Root person'],async([id],out)=>{const d=await api('TREE',id,optStr()),box=E('div','vis');out.append(box);drawTree(box,d);
 if(d.unreachable.length)out.append(E('p','info','Not reachable: '+d.unreachable.map(chip).join('')))},pre,1);
pages.top=(m,pre)=>ask(m,'Top 10 probable sources'+ds('graph = array of linked adjacency lists · Dijkstra with dist[] / parent[] / visited[] arrays (manual edges first) · repeated selection over dist[] for the top 10 · path rebuilt into an array'),['Person'],async([id],out)=>{const r=await api('TOP',id,optStr());
 out.append(E('div','card',r.sources.length?r.sources.map((s,i)=>`<div class=row><b>#${i+1}</b> ${chip(s.id)} <span class=pbar><i style="width:${s.prob}%"></i></span> <b>${s.prob}%</b> <small>cost ${s.route.cost} · ${s.route.hops} hop(s) · strength ${s.route.strength}</small> ${s.confirmed?'':unc}<br>${chain(s.route.path,s.route.weights,s.route.manual)}${why(s.route)}${s.alt?`<br><small>Shorter auto-path (unconfirmed): cost ${s.alt.cost} · ${s.alt.hops} hop(s)</small><br>${chain(s.alt.path,s.alt.weights,s.alt.manual)}${why(s.alt)}`:''}</div>`).join('')+'<p class=info>Solid arrow = manual (confirmed) edge · dashed ┄ = auto edge (unconfirmed). Manual routes are always preferred.</p>':'No one is connected to this person yet.'))},pre,1);
pages.review=async m=>{m.append(E('h2','','Review edges <small>(confirm or weigh edges one by one — loops until you press Stop)</small>'+ds('edge list split into auto / manual, each shuffled (Fisher–Yates) into one array used as a queue (auto edges popped first) · skipped edges re-queued · confirm / weigh = adjacency-list edge update (manual) · delete = unlink from both lists')));
 const st={c:0,d:0,s:0},sel=E('select','','<option value=seq>Auto edges first, then manual edges<option value=auto>Auto edges only (unconfirmed)<option value=any>Random edges (auto + manual mixed)'),top=E('div','card bar-row'),stage=E('div'),start=E('button','btn','▶ Start reviewing');
 top.append(E('label','','Review').appendChild(sel).parentNode,start);m.append(top,stage);
 let pool=[],skipped=[],run=false;
 const shuf=a=>{for(let i=a.length-1;i>0;i--){const j=Math.random()*(i+1)|0;[a[i],a[j]]=[a[j],a[i]]}return a},
 order=es=>sel.value=='seq'?[...shuf(es.filter(e=>e.manual)),...shuf(es.filter(e=>!e.manual))]:shuf(es),
 fill=async()=>{await load();const es=(await api('EDGES','')).edges;pool=order(sel.value=='auto'?es.filter(e=>!e.manual):es)},
 det=p=>`<div class=info><b>${esc(p.name)}</b> ${p.flag==1?'🚩':p.flag==2?'✅':''}<br>${esc(p.branch||'-')} · ${esc(p.floor||'-')} · ${esc(p.district||'-')} ${esc(p.state||'')}<br>Clubs: ${esc((p.clubs||[]).join(', ')||'-')}${fields.map((f,i)=>p.extra[i]?`<br>${esc(f.name)}: ${esc(p.extra[i])}`:'').join('')}</div>`,
 end=msg=>{run=false;stage.innerHTML='';stage.append(E('div','card',`<h3>${msg}</h3>Confirmed / weighed: <b>${st.c}</b> · Deleted: <b>${st.d}</b> · Skipped: <b>${st.s}</b>`))},
 show=async()=>{if(!run)return;stage.innerHTML='';
  if(!pool.length&&skipped.length){pool=order(skipped);skipped=[]}
  if(!pool.length&&sel.value!='auto')await fill();
  if(!pool.length)return end(sel.value=='auto'?'🎉 No unconfirmed auto edges left':'No edges to review');
  const e=pool.pop(),r=await api('EDGE_WHY',e.u,e.v),a=byId[e.u],b=byId[e.v],w=E('input');w.type='number';w.min=1;w.max=100;w.value=r.w;w.style.maxWidth='110px';
  const c=E('div','card',`<h3>${r.manual?'Manual edge':'Auto edge <small>(unconfirmed)</small>'} · strength ${r.w} <small>· ${pool.length+1} left in this round</small></h3>`),two=E('div','two');two.innerHTML=det(a)+det(b);c.append(two);
  if(!r.manual)c.append(E('div','info','<b>Auto because:</b> '+(r.why.map(t=>`<span class=tag>${esc(t)}</span>`).join('')||'(no reason found)')));
  const wl=E('label','','Strength 1-100 (change to weigh it)'),ok=E('button','btn',r.manual?'✅ Save':'✅ Confirm'),sk=E('button','','⏭ Skip'),del=E('button','','🗑 Delete edge'),stp=E('button','','⏹ Stop');wl.append(w);
  const act=f=>async()=>{try{await f();show()}catch(x){toast(x.message,1)}};
  ok.onclick=act(async()=>{await api('ADD_EDGE',e.u,e.v,w.value);st.c++});
  sk.onclick=act(async()=>{skipped.push(e);st.s++});
  del.onclick=act(async()=>{if(!confirm('Delete this edge?'))throw Error('Cancelled');await api('DELETE_EDGE',e.u,e.v);st.d++});
  stp.onclick=()=>end('Stopped');
  c.append(wl,E('p'),ok,sk,del,stp);stage.append(c)};
 start.onclick=async()=>{st.c=st.d=st.s=0;skipped=[];await fill();run=true;show()}};
pages.suspects=async m=>{m.append(E('h2','','Primary suspects <small>(flagged by you first, then most flagged connections · top 10)</small>'+ds('array of linked adjacency lists scanned once, counting flagged neighbours into count[] / strength[] arrays · repeated max-selection over count[] for the top 10')));
 const out=E('div'),run=async()=>{out.innerHTML='';const r=await api('SUSPECTS',optStr());
  out.append(E('div','card',r.suspects.length?r.suspects.map((s,i)=>`<div class=row><b>#${i+1}</b> ${chip(s.id)} ${s.self?'<span class=tag>flagged by you</span>':''} <b>${s.flagged}</b> flagged of ${s.degree} connection(s) <small>(${s.manual} manual · ${s.auto} auto)</small> · strength ${s.strength}<br>${s.with.map(w=>chip(w.id)+`<small>${w.manual?'':'┄'}${w.w}</small> `).join('')}</div>`).join('')+'<p class=info>Order: people you flagged 🚩 first → most flagged connections over manual edges → most over auto edges (least priority) → stronger connections. ✅ Safe people are left out. Dashed ┄ = auto edge.</p>':'No suspects yet — flag some people 🚩 in the Vertices list first.'))};
 m.append(optBar(run,1),out);await run()};
pages.path=m=>{const bv=new Set(),be=[];let go2;
 const ex=()=>optStr()+(bv.size?';banv:'+[...bv].join(','):'')+(be.length?';bane:'+be.map(e=>e.join('-')).join(','):''),
 xr=x=>'<div class=row>'+x.path.map((id,i)=>{const last=i==x.path.length-1,au=!last&&!x.manual[i];return chip(id)+(i>0&&!last?`<button class=x data-v=${id} title="Avoid this person and find another path">✕</button>`:'')+(last?'':`<span class="arr${au?' auto':''}">${au?'┄':'─'}${x.weights[i]}${au?'┄':'─'}→</span><button class=x data-e="${id}-${x.path[i+1]}" title="Avoid this connection and find another path">✂</button>`)}).join('')+`</div><p>${x.hops} hop(s) · total strength ${x.strength}</p>`+why(x);
 go2=ask(m,'Strongest path between two people'+ds('graph = array of linked adjacency lists · Dijkstra with dist[] / parent[] / visited[] arrays, run on manual edges only and on all edges · removed people/edges kept as ban arrays · path rebuilt from parent[] into an array'),['From','To'],async([a,b],out)=>{const r=await api('PATH',a,b,ex());
  const main=r.found?(r.manual||r.auto):null;
  if(!r.found)out.append(E('div','card','No path left — these two are not connected'+(bv.size||be.length?' without the removed people/connections.':'.')));
  else{if(r.manual)out.append(E('div','card','<h3>Confirmed path <small>(manual edges only)</small></h3>'+xr(r.manual)));
   if(r.auto)out.append(E('div','card',`<h3>${r.manual?'Shorter auto-path':'Only an auto-path exists'} ${unc}</h3>`+xr(r.auto)+'<p class=info>Dashed ┄ edges are auto edges (same branch / club / field…), not confirmed friendships.</p>'))}
  const pn=E('div','card',`<h3>Retry <small>(temporary — your data is not changed)</small></h3><p class=info>✕ next to a person = avoid them · ✂ next to an arrow = avoid that connection.</p>`);
  [...bv].forEach(id=>{const c=E('button','',`↩ ${esc(byId[id]?.name)}`);c.title='Allow this person again';c.onclick=()=>{bv.delete(id);go2()};pn.append(c)});
  be.forEach((e,i)=>{const c=E('button','',`↩ ${esc(byId[e[0]]?.name)} — ${esc(byId[e[1]]?.name)}`);c.title='Allow this connection again';c.onclick=()=>{be.splice(i,1);go2()};pn.append(c)});
  const nx=E('button','btn','Suggest another path'),rs=E('button','','Reset removals');nx.title='Removes the weakest connection of the path shown, then searches again';
  nx.onclick=()=>{if(!main)return;let k=0;main.weights.forEach((w,i)=>{if(w<main.weights[k])k=i});be.push([main.path[k],main.path[k+1]]);go2()};
  rs.onclick=()=>{bv.clear();be.length=0;go2()};pn.append(E('p'),nx,rs);if(!main)nx.disabled=true;out.append(pn);
  out.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>{bv.add(+b.dataset.v);go2()});
  out.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>{be.push(b.dataset.e.split('-').map(Number));go2()})},null,1)};
pages.filter=async m=>{m.append(E('h2','','Filter by parameter'+ds('linear scan of the people array · induced subgraph taken from the adjacency lists')));const bx=E('div','card bar-row'),k=E('select','','<option>branch<option>floor<option>state<option>district<option>club'+fields.map(f=>`<option>${esc(f.name)}`).join('')),v=E('select'),b=E('button','btn','Show'),out=E('div');
 const vals={branch:BRANCHES.map(x=>x[0]),floor:FLOORS,state:[...Object.keys(STATES),...Object.keys(UNION_TERRITORIES)],district:[...new Set(Object.values(DISTRICTS).flat())].sort(),club:[...new Set(people.flatMap(p=>p.clubs))],...Object.fromEntries(fields.map((f,i)=>[f.name,[...new Set(people.map(p=>p.extra[i]).filter(Boolean))]]))};
 const fv=()=>v.innerHTML=vals[k.value].map(x=>`<option>${esc(x)}`).join('');fv();k.onchange=fv;
 [['Parameter',k],['Value',v]].forEach(([l,e])=>bx.append(E('label','',l).appendChild(e).parentNode));bx.append(b);m.append(bx,out);
 b.onclick=async()=>{out.innerHTML='';try{const r=await api('FILTER',k.value,v.value);if(!r.people.length){out.append(E('p','info','Nobody matches.'));return}
  const box=E('div','vis');out.append(E('p','info',`${r.people.length} people match`),box,E('div','card',r.people.map(p=>chip(p.id)).join('')));drawGraph(box,r.people,r.edges,{})}catch(e){toast(e.message,1)}}};

pages.fields=async m=>{m.append(E('h2','','Extra fields <small>(each shared value adds its weight to the auto edge, max 100)</small>'+ds('array of fields + per-person value array · auto edges rebuilt over all adjacency lists')));
 const add=E('div','card bar-row','<label>New field name<input class=fn placeholder="e.g. Hostel"></label><label>Auto edge weight 0-100 (0 = no edge)<input class=fw type=number min=0 max=100 value=10></label>'),b=E('button','btn','Add field'),list=E('div','card','<h3>Your fields</h3>');add.append(b);
 const run=(fn,msg)=>async()=>{try{await fn();toast(msg);go('fields')}catch(e){toast(e.message,1)}};
 b.onclick=run(()=>api('ADD_FIELD',add.querySelector('.fn').value,add.querySelector('.fw').value),'Field added');
 fields.forEach((f,i)=>{const r=E('div','row',`<b>${esc(f.name)}</b> &nbsp; auto weight <input type=number min=0 max=100 value=${f.weight} style="width:80px;display:inline"> <button data-s>Set weight</button><button data-d>Delete</button>`);
  r.querySelector('[data-s]').onclick=run(()=>api('SET_WEIGHT',i,r.querySelector('input').value),'Weight set — auto edges recalculated');
  r.querySelector('[data-d]').onclick=()=>confirm(`Delete field "${f.name}"? Its values and the auto edges it created are removed.`)&&run(()=>api('DELETE_FIELD',i),'Field deleted')();list.append(r)});
 if(!fields.length)list.append(E('p','info','No extra fields yet.'));
 m.append(add,list,E('div','card info','Built-in fields (fixed in the C engine): Branch / Floor → 10 · District → 1 · Club → 20 · State → no edge'))};
const NAV=[['graph','🕸️','Graph'],['vertices','👥','Vertices'],['edges','🔗','Edges'],['addVertex','➕','Add Vertex'],['addEdge','🤝','Add Edge'],['gangs','👯','Gangs'],['fields','🏷️','Fields'],['connections','🔍','Connections'],['tree','🌳','Shortest-Path Tree'],['top','🎯','Top 10 Sources'],['suspects','🕵️','Primary Suspects'],['review','🧐','Review Edges'],['path','🛣️','Path Between Two'],['filter','🧩','Filter']];
$('nav').innerHTML=NAV.map(([p,i,l])=>`<a data-p=${p}>${i} ${l}</a>`).join('');$('nav').onclick=e=>e.target.dataset.p&&go(e.target.dataset.p);
async function go(n,arg){document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('on',a.dataset.p==n));const m=$('#main');m.innerHTML='';try{await load();await pages[n](m,arg)}catch(e){toast(e.message,1)}}
go('graph');
