'use strict';
/* Casca de toque do editor de sprites. O motor é o LibreSprite 1.3 (GPL 2), compilado para rodar aqui dentro. */
const $=(s,p=document)=>p.querySelector(s), E=(t,c,h)=>{const e=document.createElement(t);if(c)e.className=c;if(h!=null)e.innerHTML=h;return e};
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const ICO={
volta:'<path d="M15 5l-7 7 7 7"/>',desf:'<path d="M8 5L4 9l4 4"/><path d="M4 9h10a6 6 0 010 12h-3"/>',refaz:'<path d="M16 5l4 4-4 4"/><path d="M20 9H10a6 6 0 000 12h3"/>',
menu:'<circle class="c" cx="12" cy="5" r="1.7"/><circle class="c" cx="12" cy="12" r="1.7"/><circle class="c" cx="12" cy="19" r="1.7"/>',cam:'<path d="M12 4l9 5-9 5-9-5z"/><path d="M3 14l9 5 9-5"/>',
selection_tools:'<path d="M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4M11 4h2M11 20h2M4 11v2M20 11v2"/>',rectangular_marquee:'<path d="M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4M11 4h2M11 20h2M4 11v2M20 11v2"/>',
elliptical_marquee:'<circle cx="12" cy="12" r="8.5" stroke-dasharray="3.4 3.3"/>',lasso:'<path d="M12 4c5 0 9 2.500 9 6s-4 6-9 6-9-2.500-9-6 4-6 9-6z"/><path d="M8 15c-2 1-1 4 1 5"/>',polygonal_lasso:'<path d="M4 6l9-2 7 6-4 8-9-1z"/><path d="M7 17l-2 4"/>',
magic_wand:'<path d="M4 20L14 10"/><path d="M17 3v4M15 5h4M20 11v2M9 4v2"/>',pencil:'<path d="M4 20l1-4L16 5l3 3L8 19z"/><path d="M14 7l3 3"/>',spray:'<path d="M9 9h7v12H9zM11 9V6h3v3"/><path d="M6 4h.1M3 6h.1M6 8h.1M3 10h.1"/>',
eraser:'<path d="M9 20l-5-5L14 5l6 6-9 9z"/><path d="M9 10l6 6M9 20h11"/>',eyedropper:'<path d="M4 20l1-4 8-8 3 3-8 8z"/><path d="M12 7l5 5M15 9l3-3a2.100 2.100 0 00-3-3l-3 3"/>',
zoom:'<circle cx="10.500" cy="10.500" r="6.500"/><path d="M15.500 15.500L21 21M8 10.500h5M10.500 8v5"/>',hand:'<path d="M7 12V6.500a1.500 1.500 0 013 0V11M10 10V4.500a1.500 1.500 0 013 0V11M13 10.500V6a1.500 1.500 0 013 0v6M16 9a1.500 1.500 0 013 0v5c0 4-2.500 7-6.500 7-3 0-4.500-1.500-6-4L4 13.500c-.8-1.500 1-2.500 2-1.500l1 1.500"/>',
move:'<path d="M12 3v18M3 12h18M9 6l3-3 3 3M9 18l3 3 3-3M6 9l-3 3 3 3M18 9l3 3-3 3"/>',slice:'<path d="M4 20c6-1 12-7 16-16L8 14z"/><path d="M8 14l3 3"/>',
paint_bucket:'<path d="M5 12l7-8 7 7-8 8z"/><path d="M5 12h13M20 15c1.200 1.800 1.600 2.600 1.600 3.400a1.600 1.600 0 01-3.200 0c0-.8.4-1.600 1.600-3.400"/>',gradient:'<rect x="4" y="4" width="16" height="16" rx="1"/><path d="M8 4v16M11.500 4v16M14 4v16"/>',
line:'<path d="M5 19L19 5"/>',curve:'<path d="M4 18C6 4 18 20 20 6"/>',rectangle:'<rect x="4" y="6" width="16" height="12"/>',filled_rectangle:'<rect class="c" x="4" y="6" width="16" height="12"/>',ellipse:'<ellipse cx="12" cy="12" rx="9" ry="7"/>',filled_ellipse:'<ellipse class="c" cx="12" cy="12" rx="9" ry="7"/>',
contour:'<path d="M5 17C3 9 9 4 14 5s7 6 4 11-11 6-13 1z"/>',polygon:'<path d="M4 9l8-5 8 6-3 9H7z"/>',blur:'<path d="M12 3c4 5 6 8 6 11a6 6 0 01-12 0c0-3 2-6 6-11z"/>',jumble:'<path d="M4 7c5 0 9 10 16 10M4 17c5 0 9-10 16-10M17 4l3 3-3 3M17 14l3 3-3 3"/>',
disco:'<path d="M4 4h13l3 3v13H4z"/><path d="M8 4v5h7V4M7 20v-6h10v6"/>',olho:'<path d="M3 12c3-5 6-7 9-7s6 2 9 7c-3 5-6 7-9 7s-6-2-9-7z"/><circle cx="12" cy="12" r="2.800"/>',menos:'<path d="M5 12h14"/>',soma:'<path d="M12 5v14M5 12h14"/>',redondo:'<circle class="c" cx="12" cy="12" r="6"/>',quadrado:'<rect class="c" x="6" y="6" width="12" height="12"/>',risco:'<path d="M6 18L18 6"/>',
fecha:'<path d="M6 6l12 12M18 6L6 18"/>',seta:'<path d="M9 5l7 7-7 7"/>',certo:'<path d="M5 12.500l4.500 4.500L19 7.500"/>',troca:'<path d="M7 7h11l-3-3M17 17H6l3 3"/>',cor:'<path d="M12 3a9 9 0 100 18c1.500 0 2-1 1.500-2-.7-1.500.3-3 2-3H18a3 3 0 003-3c0-5.500-4-10-9-10z"/><circle class="c" cx="8" cy="10" r="1.200"/><circle class="c" cx="12" cy="7.500" r="1.200"/><circle class="c" cx="16" cy="10" r="1.200"/>',
tela:'<path d="M4 9V4h5M20 9V4h-5M4 15v5h5M20 15v5h-5"/>',arq:'<path d="M6 3h8l4 4v14H6z"/><path d="M14 3v4h4"/>',simetria:'<path d="M12 3v18" stroke-dasharray="2.500 2.800"/><path d="M8 8l-5 4 5 4zM16 8l5 4-5 4z"/>',cebola:'<rect x="4" y="8" width="11" height="12" rx="1"/><path d="M9 8V4h11v12h-5"/>'};
const ic=n=>'<svg viewBox="0 0 24 24" aria-hidden="true">'+(ICO[n]||ICO.arq)+'</svg>';
/* o que o Kothyn oferece à casca; sem ele (página de teste), nada sai daqui */
const PAI=(()=>{try{return parent!==window&&parent.EDITOR||null}catch(e){return null}})()||window.EDITOR_TESTE||{nome:'',novo:true,fecha(){},ajustes:async()=>null,guardaAjustes(){},abre:async()=>null,salva:async()=>({}),escolhe:async()=>null,rascunho(){},vivo(){}};
let S={}, FER=[], PAL='', DOC='/projeto', ESC=1, PAINEIS=0, falhou='';
const L=innerWidth>=700||innerWidth>innerHeight;
/* ---------- o motor ---------- */
const dpr=()=>Math.min(devicePixelRatio||1,3);
const M=Module=>Module;
var Module={canvas:$('#canvas'),print(t){if(!/GL Driver|Tablet|Invalid default/.test(t))console.log(t)},printErr(t){console.warn(t)},
 locateFile:f=>f, telaL:0, telaA:0,
 preRun:[()=>{addRunDependency('dados');Promise.all([fetch('dados.bin').then(r=>r.arrayBuffer()),PAI.ajustes()]).then(([b,aj])=>{
  const n=new DataView(b).getUint32(0,true), x=JSON.parse(new TextDecoder().decode(new Uint8Array(b,4,n)));let o=4+n;
  for(const [f,t] of x){const p='/data/'+f;FS.mkdirTree(p.slice(0,p.lastIndexOf('/')));FS.writeFile(p,new Uint8Array(b,o,t));o+=t}
  ENV.HOME='/casa';['/projeto','/saida','/casa/.config/libresprite'].forEach(p=>FS.mkdirTree(p));
  let ini='[general]\nlanguage = pt\ndata_recovery = no\n[experimental]\nui_scale = '+escalaBase()+'\n[MiniEditor]\nEnabled = no\n';
  FS.writeFile(INI,ini);
  if(aj)try{for(const [p,t] of Object.entries(JSON.parse(aj))){if(!p.startsWith('/casa/')||p.includes('..'))continue;FS.mkdirTree(p.slice(0,p.lastIndexOf('/')));FS.writeFile(p,de64(t))}}catch(e){}
  removeRunDependency('dados')}).catch(e=>parou('Os arquivos do editor não carregaram.'))}],
 setStatus(){},monitorRunDependencies(){},
 onRuntimeInitialized(){anda(.7);setTimeout(()=>{try{Module._motor_main()}catch(e){if(e!=='unwind')parou(e)}espera()},30)},
 onAbort(x){parou(x)},
 escolheArquivo:(t,p,ex,salvar,tam)=>escolheArquivo(t,p,ex,salvar,tam),
 gravou(n,ok){const f=GRAVA[n];delete GRAVA[n];if(f)f(ok)}};
const INI='/casa/.config/libresprite/libresprite.ini', GRAVA={};let nGrava=0;
const escalaBase=()=>Math.max(1,Math.round(dpr()*(Math.min(innerWidth,innerHeight)<600?1.45:1.2)));
const de64=t=>Uint8Array.from(atob(t),c=>c.charCodeAt(0)), em64=u=>{let s='';for(let i=0;i<u.length;i+=32768)s+=String.fromCharCode.apply(null,u.subarray(i,i+32768));return btoa(s)};
function P(f,...a){const u=[];const r=Module['_ponte_'+f](...a.map(x=>{if(typeof x!=='string')return x;const p=stringToNewUTF8(x);u.push(p);return p}));u.forEach(_free);return r}
const J=(f,...a)=>JSON.parse(UTF8ToString(P(f,...a)));
const manda=(c,p)=>{P('comando',c,p?Object.entries(p).map(x=>x.join('=')).join('\n'):'');olha()};
function parou(e){falhou=String(e&&e.message||e);console.warn('PAROU',falhou);capa('<h1>O editor parou</h1><p>O arquivo do projeto não foi alterado. '+(S.arquivo?'O último rascunho continua guardado.':'')+'</p><button class="bt p" data-a="fecha">Voltar para o Kothyn</button>')}
/* ---------- telas da casca ---------- */
function capa(h){const c=$('#capa');c.innerHTML=h;c.classList.remove('vai');$$a(c)}
const $$a=c=>c.querySelectorAll('[data-a]').forEach(b=>b.onclick=()=>ACT[b.dataset.a](b));
function anda(v){const i=$('.barra i');if(i)i.style.transform='scaleX('+v+')'}
let tDica;function dica(t,ms){const d=$('#dica');d.textContent=t;d.classList.add('on');clearTimeout(tDica);tDica=setTimeout(()=>d.classList.remove('on'),ms||2200)}
let FOLHA=null;
function folha(tit,monta,volta){fechaFolha(true);const f=$('#folha'),d=E('div','in');d.setAttribute('role','dialog');d.setAttribute('aria-label',tit);
 const h=E('header',volta?'v':'',(volta?'<button class="ib" aria-label="Voltar">'+ic('volta')+'</button>':'')+'<h2>'+esc(tit)+'</h2><button class="ib" aria-label="Fechar">'+ic('fecha')+'</button>');
 if(volta)h.firstChild.onclick=volta;h.lastChild.onclick=()=>fechaFolha();d.append(h);monta(d);f.replaceChildren(d);f.hidden=false;f.onclick=e=>{if(e.target===f)fechaFolha()};FOLHA={fim:null};return d}
function fechaFolha(mudo){const f=$('#folha');if(f.hidden)return;f.hidden=true;f.replaceChildren();const x=FOLHA;FOLHA=null;if(x&&x.fim)x.fim(null);if(!mudo)olha()}
const rol=(d,...x)=>{const r=E('div','rol');r.append(...x);d.append(r);return r};
function li(t,sub,fn,o={}){const b=E('button','li',(o.i?ic(o.i):'')+'<span class="x">'+esc(t)+(sub?'<small>'+esc(sub)+'</small>':'')+'</span>'+(o.ck?ic('certo'):o.sub?ic('seta'):''));if(o.off)b.disabled=true;if(o.ck)b.setAttribute('aria-checked','true');b.onclick=fn;return b}
/* ---------- início ---------- */
capa('<h1>Editor de sprites</h1><div class="barra"><i></i></div><p>Preparando as ferramentas</p>');anda(.2);
function espera(){if(falhou)return;if(!Module._ponte_pronto||!P('pronto'))return setTimeout(espera,60);anda(1);FER=J('ferramentas');monta();P('paineis',PAINEIS);abre()}
async function abre(){let a=null;try{a=await PAI.abre()}catch(e){return capa('<h1>Não abriu</h1><p>'+esc(e.message||e)+'</p><button class="bt p" data-a="fecha">Voltar</button>')}
 if(!a){inicio();return}
 poe(a)}
let ORIG=null; /* {nome, ext, conv} do arquivo que veio do Kothyn */
async function poe(a){try{let nome=a.nome.replace(/[\/\\]/g,'_'),b=new Uint8Array(a.bytes),ext=nome.split('.').pop().toLowerCase(),conv='';
  if(ext==='pixil'){b=await dePixil(b);conv=nome.replace(/\.pixil$/i,'.aseprite');nome=conv}
  let novo='';if(ext==='ase'||ext==='aseprite'){novo=asePerde(b);if(novo){conv=nome.replace(/\.[^.]+$/,'')+'-editado.aseprite';nome=conv}}
  ORIG={nome,ext:conv?'aseprite':ext,conv};DOC='/projeto/'+nome;FS.writeFile(DOC,b);P('abre',DOC);
  for(let i=0;i<200;i++){await dorme(50);S=J('estado');if(S.docs)break;if(S.janela&&i>10)break}
  if(!S.docs&&!S.janela)throw Error('Este arquivo não pôde ser lido. Ele pode estar incompleto ou em um formato diferente do nome.');
  chega();if(novo)setTimeout(()=>folha('Aberto como cópia',d=>{const k=E('button','bt p','Entendi');k.onclick=()=>fechaFolha();rol(d,E('p','','Este arquivo usa '+esc(novo)+', que o editor ainda não entende por completo. Para o original não perder nada, as mudanças vão para '+esc(conv)+'.'),k)}),500);else if(conv)setTimeout(()=>dica('Aberto a partir do .pixil. Ao guardar, vira '+conv+'.',5000),700);if(a.rascunho)dica('Rascunho recuperado',3000)
 }catch(e){capa('<h1>Não abriu</h1><p>'+esc(e.message||e)+'</p><button class="bt p" data-a="fecha">Voltar</button>')}}
const dorme=ms=>new Promise(r=>setTimeout(r,ms));
function chega(){$('#capa').classList.add('vai');olha();setTimeout(()=>{P('encaixa');olha()},120)}
function inicio(){capa('<h1>Editor de sprites</h1><p>Comece um desenho novo ou abra um que já existe.</p><button class="bt p" data-a="novo">Desenho novo</button><button class="bt" data-a="abrir">Abrir arquivo</button><button class="bt" data-a="fecha">Voltar para o Kothyn</button>')}
const ACT={fecha(){sair()},async novo(){$('#capa').classList.add('vai');ORIG=null;manda('NewFile');await dorme(400);for(;;){await dorme(150);S=J('estado');if(S.docs){chega();return}if(!S.janela&&!FOLHA){inicio();return}}},
 async abrir(){const r=await PAI.escolhe('Abrir desenho',LE);if(r)poe(r)}};
const LE='ase,aseprite,pixil,png,gif,bmp,jpg,jpeg,webp,tga,pcx,ico,fli,flc,qoi,anim';
/* ---------- barras ---------- */
function monta(){
 $('#topo').innerHTML='<button class="ib" id="bv" aria-label="Voltar">'+ic('volta')+'</button><button class="nome" id="bn"></button><button class="ib" id="bd" aria-label="Desfazer">'+ic('desf')+'</button><button class="ib" id="br" aria-label="Refazer">'+ic('refaz')+'</button><button class="ib" id="bc" aria-label="Camadas e quadros">'+ic('cam')+'</button><button class="ib" id="bm" aria-label="Todos os comandos">'+ic('menu')+'</button><button class="ib guarda" id="bg" aria-label="Guardar no projeto">'+ic('disco')+'</button>';
 $('#bv').onclick=sair;$('#bd').onclick=()=>manda('Undo');$('#br').onclick=()=>manda('Redo');$('#bm').onclick=()=>menu();$('#bg').onclick=()=>guarda();$('#bn').onclick=()=>arquivo();
 $('#bc').onclick=()=>painel(64);
 const f=$('#ferr');f.replaceChildren(...FER.map((g,i)=>{const b=E('button',g.f.length>1?'mais':'');b.onclick=()=>{if(b.getAttribute('aria-pressed')==='true'&&g.f.length>1)grupo(g);else{P('ferramenta',USO[g.g]||g.f[0].id);olha()}};let t;b.oncontextmenu=e=>{e.preventDefault();if(g.f.length>1)grupo(g)};b.dataset.g=g.g;return b}));
 $('#cores').innerHTML='<div class="duas"><button class="f" aria-label="Cor principal"></button><button class="b" aria-label="Cor de fundo"></button></div><button class="ib" id="tc" aria-label="Trocar as duas cores">'+ic('troca')+'</button><div id="pal"></div>';
 $('.duas .f').onclick=()=>cor(0);$('.duas .b').onclick=()=>cor(1);$('#tc').onclick=()=>manda('SwitchColors');olha()}
const USO={};
const LIMPA=t=>t.replace(/^Ferramenta (de |do |da )?/i,'').replace(/ Tool$/,'').replace(/^./,c=>c.toUpperCase());
function grupo(g){folha(TXT(g.t),d=>rol(d,(()=>{const x=E('div','gr');g.f.forEach(t=>{const b=E('button','',ic(t.id)+'<span>'+esc(LIMPA(TXT(t.t)))+'</span>');b.setAttribute('aria-pressed',S.ferramenta===t.id);b.onclick=()=>{P('ferramenta',t.id);fechaFolha()};x.append(b)});return x})()))}
const PT={'Selection Tools':'Seleção','Pencil Tool':'Lápis','Spray Tool':'Spray','Eraser Tool':'Borracha','Eyedropper Tool':'Conta-gotas','Zoom Tool':'Lupa','Hand Tool':'Mão','Move Tool':'Mover','Slice Tool':'Fatia','Paint Bucket Tool':'Balde','Gradient Tool':'Degradê','Line Tool':'Linha','Curve Tool':'Curva','Rectangle Tool':'Retângulo','Filled Rectangle Tool':'Retângulo cheio','Ellipse Tool':'Elipse','Filled Ellipse Tool':'Elipse cheia','Contour Tool':'Contorno','Polygon Tool':'Polígono','Blur Tool':'Desfoque','Jumble Tool':'Embaralhar','Rectangular Marquee Tool':'Seleção em retângulo','Elliptical Marquee Tool':'Seleção em elipse','Lasso Tool':'Laço','Polygonal Lasso Tool':'Laço de pontos','Magic Wand Tool':'Varinha mágica'};
const TXT=t=>PT[t]||t;
let ult='';
function olha(){if(falhou||!Module._ponte_pronto)return;let e;try{e=J('estado')}catch(x){return}S=e;const k=JSON.stringify(e);tecladoVe();if(k===ult)return;ult=k;
 if(!e.docs&&$('#capa').classList.contains('vai')&&!e.janela&&!FOLHA&&ORIG!==null){ORIG=null;inicio()}
 const nome=(e.arquivo||'').split('/').pop()||'Sem nome';
 const n=$('#bn');if(!n)return;n.innerHTML='<b>'+esc(nome)+'</b><span>'+(e.l?e.l+' x '+e.a+(e.quadros>1?', quadro '+e.quadro+' de '+e.quadros:'')+', '+(e.zoom/10)+'%':'')+'</span>';
 $('#bd').disabled=!e.desfaz;$('#br').disabled=!e.refaz;$('#bg').disabled=!e.docs||!e.mod&&!!ORIG&&!ORIG.conv;$('#bc').disabled=$('#bm').disabled=!e.docs;$('#bc').setAttribute('aria-pressed',!!(PAINEIS&64));
 document.querySelectorAll('#ferr button').forEach((b,i)=>{const g=FER[i],t=g.f.find(x=>x.id===e.ferramenta);if(t)USO[g.g]=t.id;const x=t||g.f.find(x=>x.id===USO[g.g])||g.f[0];if(b.dataset.t!==x.id){b.dataset.t=x.id;b.innerHTML=ic(x.id);b.setAttribute('aria-label',TXT(x.t))}b.setAttribute('aria-pressed',!!t);if(t&&b.dataset.v!=='1'){b.dataset.v='1';b.scrollIntoView({block:'nearest',inline:'nearest'})}if(!t)b.dataset.v=''});
 const f=$('.duas .f'),b=$('.duas .b');f.style.background=e.cor;f.classList.toggle('vazia',!e.cor);b.style.background=e.corFundo;b.classList.toggle('vazia',!e.corFundo);
 const pk=e.paleta+'|';if(PAL!==pk){PAL=pk;const p=$('#pal');p.replaceChildren(...J('paleta').map((c,i)=>{const b=E('button');b.style.background=c;b.dataset.c=c;b.setAttribute('aria-label','Cor '+c);b.onclick=()=>{P('cor',0,c);olha()};b.oncontextmenu=x=>{x.preventDefault();P('cor',1,c);dica('Cor de fundo: '+c);olha()};return b}))}
 document.querySelectorAll('#pal button').forEach(b=>b.classList.toggle('on',b.dataset.c===e.cor));opcoes(e)}
/* opções da ferramenta em uso */
const PINTA=new Set('pencil,spray,eraser,line,curve,rectangle,ellipse,contour,polygon,blur,jumble,filled_rectangle,filled_ellipse'.split(','));
let opK='';
function opcoes(e){const k=[e.ferramenta,e.tamanho,e.forma,e.tolerancia,e.contiguo,e.pixel,e.opacidade,e.simetria,e.cebola,e.quadros>1,e.mascara,e.mexendo,e.previa,PAINEIS].join();if(k===opK)return;opK=k;const o=$('#opcoes'),x=[];const sc=o.scrollLeft;
 const passo=(r,v,un,fn,max,min)=>{const d=E('div','pas');const a=E('button','',ic('menos')),c=E('button','',ic('soma')),b=E('b','','<small>'+r+'</small>'+v+un);a.setAttribute('aria-label',r+': diminuir');c.setAttribute('aria-label',r+': aumentar');const vai=s=>()=>{const z=v<16?1:v<40?4:8;fn(Math.max(min,Math.min(max,v+s*(un==='%'?10:un===''&&max===255?5:z))));olha()};a.onclick=vai(-1);c.onclick=vai(1);d.append(a,b,c);return d};
 const liga=(t,i,on,fn)=>{const b=E('button','op',ic(i)+t);b.setAttribute('aria-pressed',!!on);b.onclick=()=>{fn();olha()};return b};
 const bt=(t,i,fn)=>{const b=E('button','op',ic(i)+t);b.onclick=fn;return b};
 if(e.mexendo)x.push(bt('Pronto','certo',()=>{P('tecla',P('codigo',1),13,0);olha()}));
 if(PINTA.has(e.ferramenta)){x.push(passo('Tamanho',e.tamanho,'',v=>P('ajuste','tamanho',v),64,1));
  const F=[['Redondo','redondo'],['Quadrado','quadrado'],['Risco','risco']];x.push(bt(F[e.forma]?F[e.forma][0]:'Pincel próprio',F[e.forma]?F[e.forma][1]:'pencil',()=>{P('ajuste','forma',((e.forma||0)+1)%3);olha()}));
  x.push(passo('Força',Math.round(e.opacidade/2.55),'%',v=>P('ajuste','opacidade',Math.round(v*2.55)),100,10));
  if(e.ferramenta==='pencil'||e.ferramenta==='eraser')x.push(liga('Traço limpo','curve',e.pixel,()=>P('ajuste','pixel',e.pixel?0:1)))}
 if(e.ferramenta==='paint_bucket'||e.ferramenta==='magic_wand'){x.push(passo('Tolerância',e.tolerancia,'',v=>P('ajuste','tolerancia',v),255,0));x.push(liga('Só área ligada','paint_bucket',e.contiguo,()=>P('ajuste','contiguo',e.contiguo?0:1)))}
 if(e.mascara)x.push(bt('Tirar seleção','fecha',()=>manda('DeselectMask')));
 x.push(bt('Encaixar','tela',()=>{P('encaixa');olha()}));
 x.push(liga('Simetria','simetria',e.simetria,()=>simetria()));
 if(e.quadros>1)x.push(liga('Casca de cebola','cebola',e.cebola,()=>manda('ShowOnionSkin')));
 x.push(liga('Prévia','olho',e.previa,()=>{manda('TogglePreview');setTimeout(olha,120)}));
 x.push(liga('Mais opções','menu',PAINEIS&32,()=>painel(32)));
 o.replaceChildren(...x);o.scrollLeft=sc}
function simetria(){manda('SymmetryMode')}
function painel(b){PAINEIS^=b;P('paineis',PAINEIS);opK='';ult='';olha();if(b!==32)setTimeout(()=>{P('encaixa');olha()},140)}
/* ---------- todos os comandos ---------- */
const FORA=new Set(['Exit','ToggleFullScreen','ToggleTouchbar','AlternateTouchbar','AlternateToolbar','Launch','Share','OpenScriptsFolder','Home','Timeline']);
const TROCA={SaveFile:()=>guarda(),OpenFile:()=>ACT.abrir(),CloseFile:()=>sair()};
const TITULO=['Arquivo','Editar','Sprite','Camada','Quadro','Seleção','Ver','Scripts','Ajuda'];
function podar(m,cam=''){const o=[];m.forEach((x,i)=>{const c=cam?cam+'.'+i:''+i;if(!x){if(o.length&&o[o.length-1].sep!==1)o.push({sep:1});return}if(x.c&&FORA.has(x.c))return;if(x.s){const s=podar(x.s,c);if(s.length)o.push({t:x.t,s});return}o.push({t:x.t,c:x.c,on:x.on,ck:x.ck,cam:c})});while(o.length&&o[o.length-1].sep)o.pop();return o}
const semAc=s=>s.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase();
const plano=(m,t='')=>m.flatMap(x=>x.sep?[]:x.s?plano(x.s,t?t+', '+x.t:x.t):[{...x,de:t}]);
function acao(x){fechaFolha(true);if(TROCA[x.c])TROCA[x.c]();else{P('menu_aciona','main_menu',x.cam);setTimeout(olha,150)}}
function menu(lista,tit,volta){const tudo=lista||podar(J('menu','main_menu'));
 const linha=(x,de)=>x.sep?E('div','sep'):x.s?li(x.t,'',()=>menu(x.s,x.t,()=>menu(lista,tit,volta)),{sub:1}):li(x.t,de||'',()=>acao(x),{off:!x.on,ck:x.ck});
 folha(tit||'Todos os comandos',d=>{if(!lista){const w=E('div','busca'),q=E('input','bus');q.type='search';q.placeholder='Procurar comando, filtro ou ajuste';q.setAttribute('aria-label','Procurar comando');w.append(q);d.append(w);
   const extra=[li('Painel completo de cores','Paleta, roda de cores e índice',()=>{fechaFolha(true);painel(4)},{i:'cor',ck:PAINEIS&4}),li('Tamanho dos painéis','Letra e botões das janelas do editor',()=>tamanho(),{i:'tela',sub:1}),li('Sobre o editor','LibreSprite 1.3, licença GPL 2',()=>sobre(),{i:'arq',sub:1})];
   const r=rol(d);const faz=()=>{const v=semAc(q.value.trim());r.replaceChildren(...(v?(()=>{const a=plano(tudo).filter(x=>semAc(x.t+' '+x.de).includes(v)).map(x=>linha(x,x.de));return a.length?a:[E('p','','Nenhum comando com esse nome.')]})():[...tudo.map(x=>linha(x)),E('div','sep'),...extra]))};q.oninput=faz;faz()}
  else rol(d,...tudo.map(x=>linha(x)))},volta)}
function sobre(){folha('Sobre o editor',d=>rol(d,E('p','','O motor deste editor é o LibreSprite 1.3, software livre sob a licença GPL versão 2, adaptado para o toque e para o Kothyn.'),E('p','','Feito por David Capello (2001 a 2016) e pelos colaboradores do LibreSprite (2016 a 2026). Vem sem garantia.'),E('p','','Quem recebe o app também pode receber o código deste editor, com as mudanças feitas aqui, sob a mesma licença.')),()=>menu())}
function tamanho(){const at=+(/ui_scale = (\d+)/.exec((P('config'),lerTxt(INI)))||[0,escalaBase()])[1];folha('Tamanho dos painéis',d=>{const b=escalaBase();rol(d,E('p','','Vale para camadas, quadros e janelas do editor. A mudança aparece na próxima vez que ele abrir.'),...[-1,0,1,2].map(v=>b+v).filter(v=>v>0).map((v,i)=>li(['Pequeno','Médio','Grande','Muito grande'][b>1?i:i+1],'',()=>{P('escala',v);guardaAjustes();fechaFolha();dica('Vale a partir da próxima abertura')},{ck:v===at})))},()=>menu())}
const lerTxt=p=>{try{return FS.readFile(p,{encoding:'utf8'})}catch(e){return ''}};
function arquivo(){folha((S.arquivo||'').split('/').pop()||'Desenho',d=>rol(d,li('Guardar','No mesmo arquivo do projeto',()=>{fechaFolha(true);guarda()},{i:'certo'}),li('Guardar como','Outro nome ou formato',()=>{fechaFolha(true);manda('SaveFileAs')},{i:'arq'}),li('Exportar','PNG, GIF, WebP e outros, com tamanho maior se quiser',()=>{fechaFolha(true);manda('SaveFileCopyAs')},{i:'seta'}),li('Folha de sprites','Todos os quadros numa imagem só',()=>{fechaFolha(true);manda('ExportSpriteSheet')},{i:'rectangle'}),li('Propriedades','Tamanho, cores e quadros',()=>{fechaFolha(true);manda('SpriteProperties')},{i:'menu'})))}
/* ---------- cor ---------- */
const hsv=(h,s,v)=>{const f=n=>{const k=(n+h/60)%6;return Math.round(255*(v-v*s*Math.max(0,Math.min(k,4-k,1))))};return '#'+[f(5),f(3),f(1)].map(x=>x.toString(16).padStart(2,'0')).join('')};
const paraHsv=c=>{const [r,g,b]=[1,3,5].map(i=>parseInt(c.slice(i,i+2),16)/255),m=Math.max(r,g,b),d=m-Math.min(r,g,b);let h=0;if(d)h=m===r?((g-b)/d+6)%6:m===g?(b-r)/d+2:(r-g)/d+4;return [h*60,m?d/m:0,m]};
function cor(fundo){let [h,s,v]=paraHsv((fundo?S.corFundo:S.cor)||'#ffffff');folha(fundo?'Cor de fundo':'Cor principal',d=>{const q=E('div','sv','<i></i>'),u=E('div','hue','<i></i>'),x=E('div','hx','<span></span>'),i=E('input','bus');i.maxLength=7;i.setAttribute('aria-label','Código da cor');x.append(i);
  const pinta=(dig)=>{const c=hsv(h,s,v);q.style.background='linear-gradient(0deg,#000,transparent),linear-gradient(90deg,#fff,transparent),'+hsv(h,1,1);q.firstChild.style.cssText='left:'+s*100+'%;top:'+(1-v)*100+'%;background:'+c;u.firstChild.style.left=h/3.6+'%';u.firstChild.style.background=hsv(h,1,1);x.firstChild.style.background=c;if(!dig)i.value=c;P('cor',fundo,c)};
  const arr=(el,fn)=>{const m=e=>{const r=el.getBoundingClientRect();fn(Math.max(0,Math.min(1,(e.clientX-r.left)/r.width)),Math.max(0,Math.min(1,(e.clientY-r.top)/r.height)));pinta()};el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);m(e);el.onpointermove=m};el.onpointerup=el.onpointercancel=()=>el.onpointermove=null};
  arr(q,(a,b)=>{s=a;v=1-b});arr(u,a=>{h=Math.min(359.9,a*360)});i.oninput=()=>{let c=i.value.trim();if(c[0]!=='#')c='#'+c;if(/^#[0-9a-f]{6}$/i.test(c)){[h,s,v]=paraHsv(c);pinta(1)}};
  const b1=E('button','bt','Transparente');b1.onclick=()=>{P('cor',fundo,'');fechaFolha()};const b2=E('button','bt p','Pronto');b2.onclick=()=>fechaFolha();rol(d,q,u,x,b1,b2);pinta()})}
/* ---------- toque ---------- */
const palco=$('#palco'),cv=$('#canvas');let zoomTela=1;
const pos=e=>{const r=cv.getBoundingClientRect();return [Math.round((e.clientX-r.left)*Module.telaL/r.width),Math.round((e.clientY-r.top)*Module.telaA/r.height)]};
const vibra=()=>{try{navigator.vibrate&&navigator.vibrate(12)}catch(e){}};
const DEDOS=new Map();let G=null,ultT={t:0,x:0,y:0};
const ptr=(t,p,b,pr,cn)=>P('ponteiro',t,p[0],p[1],b,pr||1,cn?1:0,0);
cv.addEventListener('pointerdown',e=>{e.preventDefault();e.stopImmediatePropagation();if(falhou||!S)return;try{cv.setPointerCapture(e.pointerId)}catch(x){}const p=pos(e);DEDOS.set(e.pointerId,{p,x:e.clientX,y:e.clientY});
 if(DEDOS.size===1){const onde=P('onde',p[0],p[1]),caneta=e.pointerType==='pen',rato=e.pointerType==='mouse';ptr(0,p,0,e.pressure,caneta);
  G={id:e.pointerId,p,x:e.clientX,y:e.clientY,t0:performance.now(),onde,caneta,b:e.button===2?2:1,baixo:false,dedos:1,ini:p};
  if(caneta||rato){ptr(1,p,G.b,e.pressure,caneta);G.baixo=true}
  else G.lg=setTimeout(()=>{if(!G||G.baixo||G.dedos>1)return;G.longo=true;vibra();if(onde===1){pegaCor(G.p)}else{ptr(1,G.p,2);ptr(2,G.p,2);setTimeout(olha,120)}},onde===1?520:480)}
 else if(G&&!G.caneta){clearTimeout(G.lg);G.dedos=Math.max(G.dedos,DEDOS.size);if(G.baixo&&!G.solto){G.solto=true;ptr(2,G.p,G.b);if(G.onde===1&&performance.now()-G.tb<260)manda('Undo')}const [a,b]=[...DEDOS.values()];G.base={d:Math.hypot(a.x-b.x,a.y-b.y),z:(S.zoom||1000)/1000,mx:(a.p[0]+b.p[0])/2,my:(a.p[1]+b.p[1])/2};G.andou=0}},true);
cv.addEventListener('pointermove',e=>{e.preventDefault();e.stopImmediatePropagation();const D=DEDOS.get(e.pointerId);if(!D||!G)return;const p=pos(e);D.p=p;D.x=e.clientX;D.y=e.clientY;
 if(DEDOS.size===1&&G.dedos===1&&e.pointerId===G.id){if(G.longo)return;
  if(G.onde===4&&!G.baixo){if(!G.anda&&Math.abs(e.clientX-G.x)<7)return;clearTimeout(G.lg);G.anda=true;P('desliza',p[0]-G.p[0]);G.p=p;return}
  if(!G.baixo){if(Math.hypot(e.clientX-G.x,e.clientY-G.y)<7)return;clearTimeout(G.lg);ptr(1,G.p,G.b);G.baixo=true;G.tb=performance.now()}
  const ev=e.getCoalescedEvents?e.getCoalescedEvents():[];(ev.length?ev:[e]).forEach(x=>ptr(0,pos(x),0,x.pressure,G.caneta));G.p=p}
 else if(DEDOS.size>=2&&G.base){const [a,b]=[...DEDOS.values()],mx=(a.p[0]+b.p[0])/2,my=(a.p[1]+b.p[1])/2,d=Math.hypot(a.x-b.x,a.y-b.y);const dx=Math.round(mx-G.base.mx),dy=Math.round(my-G.base.my);G.andou+=Math.abs(dx)+Math.abs(dy);if(Math.abs(d-G.base.d)>14)G.andou+=99;
  if(G.andou<10*dpr())return;
  if(G.onde===1){let z=0;const f=G.base.z*d/G.base.d;if(Math.abs(d/G.base.d-1)>.08||G.zz){z=nivel(f);G.zz=1;if(z===G.uz)z=0;else G.uz=z}P('vista',Math.round(mx),Math.round(my),dx,dy,z);G.base.mx+=dx;G.base.my+=dy}
  else{G.ry=(G.ry||0)+dy;const q=26*dpr();if(Math.abs(G.ry)>q){P('roda',Math.round(mx),Math.round(my),0,G.ry>0?-1:1);G.ry=0}G.base.mx=mx;G.base.my=my}}},true);
const nivel=f=>{const N=[.0625,.125,.25,1/3,.5,1,2,3,4,5,6,7,8,10,12,14,16,20,24,28,32,40,48,64];return N.reduce((a,b)=>Math.abs(Math.log(b/f))<Math.abs(Math.log(a/f))?b:a)};
function solta(e){e.preventDefault();e.stopImmediatePropagation();const D=DEDOS.get(e.pointerId);if(!D)return;DEDOS.delete(e.pointerId);if(!G)return;const g=G;
 if(DEDOS.size)return;clearTimeout(g.lg);G=null;const dt=performance.now()-g.t0;
 if(g.dedos>1){if(e.type!=='pointercancel'&&g.andou<10*dpr()&&dt<420){if(g.dedos===2){if(S.desfaz){manda('Undo');dica('Desfeito',900)}}else if(S.refaz){manda('Redo');dica('Refeito',900)}}setTimeout(olha,60);return}
 if(g.longo||g.anda){setTimeout(olha,60);return}
 if(e.type==='pointercancel'){if(g.baixo){ptr(2,g.p,g.b);if(g.onde===1)manda('Undo')}return}
 if(!g.baixo)ptr(1,g.p,g.b,0,g.caneta);
 const dup=g.onde!==1&&performance.now()-ultT.t<330&&Math.hypot(e.clientX-ultT.x,e.clientY-ultT.y)<22;ptr(2,g.p,g.b,0,g.caneta);if(dup)ptr(3,g.p,1);ultT={t:dup?0:performance.now(),x:e.clientX,y:e.clientY};
 if(g.onde!==1)ptr(0,g.p,0);[50,160,400].forEach(t=>setTimeout(olha,t))}
cv.addEventListener('pointerup',solta,true);cv.addEventListener('pointercancel',solta,true);
['mousedown','mousemove','mouseup','touchstart','touchmove','touchend','touchcancel','contextmenu'].forEach(t=>palco.addEventListener(t,e=>{e.stopPropagation();e.stopImmediatePropagation();if(e.cancelable&&t!=='mousemove')e.preventDefault()},{capture:true,passive:false}));
cv.addEventListener('wheel',e=>{e.preventDefault();e.stopImmediatePropagation();const p=pos(e);P('roda',p[0],p[1],0,Math.sign(e.deltaY));setTimeout(olha,60)},{capture:true,passive:false});
function pegaCor(p){const f=S.ferramenta;P('ferramenta','eyedropper');ptr(0,p,0);ptr(1,p,1);ptr(2,p,1);setTimeout(()=>{P('ferramenta',f);setTimeout(()=>{olha();if(S.cor)dica('Cor pega: '+S.cor,1200)},60)},90)}
/* ---------- teclado do celular ---------- */
const tec=$('#teclado');let tecOn=false;
function tecladoVe(){if(S.escreve&&!tecOn){tecOn=true;tec.value='\u200b\u200b';tec.focus({preventScroll:true})}else if(!S.escreve&&tecOn){tecOn=false;tec.blur()}}
tec.addEventListener('beforeinput',e=>{if(e.inputType==='deleteContentBackward'){P('tecla',P('codigo',0),0,0);e.preventDefault()}else if(e.inputType==='insertLineBreak'){P('tecla',P('codigo',1),13,0);e.preventDefault();setTimeout(olha,120)}});
let compos='';tec.addEventListener('input',e=>{if(e.inputType==='deleteContentBackward'){return}const v=tec.value.replace(/\u200b/g,'');let i=0;while(i<compos.length&&compos[i]===v[i])i++;for(let k=compos.length;k>i;k--)P('tecla',P('codigo',0),0,0);for(const c of v.slice(i))P('tecla',0,c.codePointAt(0),0);compos=v;if(!e.isComposing&&v.length>40){tec.value='\u200b\u200b';compos=''}});
tec.addEventListener('focus',()=>{compos=''});
tec.addEventListener('keydown',e=>{const k={Backspace:0,Enter:1,Escape:2,ArrowLeft:3,ArrowRight:4,Tab:5}[e.key];if(k!=null){e.preventDefault();P('tecla',P('codigo',k),k===1?13:k===0?8:0,0);setTimeout(olha,120)}e.stopPropagation()});
/* ---------- arquivos ---------- */
const tipoDe=n=>n.split('.').pop().toLowerCase();
async function guarda(){if(!S.docs)return;if(!ORIG){manda('SaveFileAs');return}const b=$('#bg');b.disabled=true;try{await grava(DOC,ORIG.nome,false);ORIG.conv='';dica('Guardado')}catch(e){if(e)dica(e.message||String(e),4200)}ult='';olha()}
/* o motor escreve no disco da memória; daqui os bytes vão para o Kothyn, que guarda a versão anterior antes */
function pede(p,copia){return new Promise((ok,no)=>{const n=++nGrava;GRAVA[n]=r=>r?ok():no(Error('O editor não conseguiu escrever o arquivo.'));P('grava',p,copia?1:0,n)})}
const quando=p=>{try{return +FS.stat(p).mtime}catch(e){return 0}};
async function grava(p,nome,copia){try{FS.unlink(p)}catch(e){}await pede(p,copia);if(!quando(p))throw Error('Nada foi guardado.');const r=await PAI.salva(nome,FS.readFile(p),copia);if(r&&r.nome&&!copia){ORIG.nome=r.nome}P('limpo');guardaAjustes();LIMPO=Date.now()}
const QUER=new Map(); /* caminhos que o próprio motor vai escrever */
async function vigia(){for(const [p,q] of QUER){const m=quando(p);if(!m||S.janela&&Date.now()-q.t<600)continue;QUER.delete(p);try{const r=await PAI.salva(q.nome,FS.readFile(p),q.copia,true);if(!q.copia){DOC=p;ORIG={nome:r&&r.nome||q.nome,ext:tipoDe(p),conv:''};P('limpo')}dica('Guardado: '+(r&&r.nome||q.nome),3000)}catch(e){if(e)dica(e.message||String(e),4200)}ult='';olha()}for(const [p,q] of QUER)if(Date.now()-q.t>90000)QUER.delete(p)}
const TEMPL={Palette:1};
const TIT={'Save Copy As':'Exportar','Save As':'Guardar como','Save File':'Guardar','Open Sprite':'Abrir desenho','Open':'Abrir','Load Palette':'Abrir paleta','Save Palette':'Guardar paleta','Load .msk File':'Abrir seleção','Save .msk File':'Guardar seleção','Select JSON File':'Dados em JSON','Select Texture File':'Imagem da folha de sprites'};
async function escolheArquivo(tit,ini,exts,salvar,tam){const orig=tit;tit=TIT[tit]||tit;const lista=exts.split(/[,;]/).filter(Boolean);
 if(!salvar){const r=await PAI.escolhe(tit,exts);if(!r)return '';const p='/projeto/'+r.nome.replace(/[\/\\]/g,'_');let b=new Uint8Array(r.bytes);if(tipoDe(p)==='pixil'){b=await dePixil(b);const q=p.replace(/\.pixil$/i,'.aseprite');FS.writeFile(q,b);return '1|'+q}FS.writeFile(p,b);return '1|'+p}
 const base=(ini.split('/').pop()||'desenho').replace(/\.[^.]*$/,'')||'desenho',jaE=tipoDe(ini);
 return new Promise(ok=>{let ext=lista.includes(jaE)?jaE:lista.includes('aseprite')?'aseprite':lista[0],esc_=1;folha(tit,d=>{const i=E('input','bus');i.value=base;i.setAttribute('aria-label','Nome do arquivo');const lab=E('p','','Formato'),g=E('div','gr'),r=rol(d);
   const NOMES={aseprite:'Aseprite, com camadas',ase:'Aseprite antigo',png:'PNG, imagem',gif:'GIF, animado',webp:'WebP',jpg:'JPG, sem transparência',bmp:'BMP',ico:'Ícone',tga:'TGA',pcx:'PCX',gpl:'Paleta GPL',pal:'Paleta PAL',json:'JSON'};
   const ord=['aseprite','png','gif','webp','ase','bmp','jpg','ico','tga','pcx'];const ls=[...ord.filter(x=>lista.includes(x)),...lista.filter(x=>!ord.includes(x)&&x!=='jpeg')];
   const bot=ls.map(x=>{const b=E('button','','<span>'+esc(NOMES[x]||x.toUpperCase())+'</span>');b.onclick=()=>{ext=x;ve()};b.dataset.x=x;return b});const ve=()=>bot.forEach(b=>b.setAttribute('aria-pressed',b.dataset.x===ext));g.append(...bot);ve();
   const nada=E('p','','');nada.style.margin='14px 0 8px';r.append(E('p','','Nome'),i,Object.assign(lab,{style:'margin:14px 0 8px'}),g);
   if(tam){nada.textContent='Tamanho';const t=E('div','gr');const v=[1,2,4,8].map(n=>{const b=E('button','',n+'x, '+S.l*n+' por '+S.a*n);b.onclick=()=>{esc_=n;w()};b.dataset.n=n;return b});const w=()=>v.forEach(b=>b.setAttribute('aria-pressed',+b.dataset.n===esc_));t.append(...v);w();r.append(nada,t)}
   const b=E('button','bt p','Continuar');b.onclick=()=>{const n=(i.value.trim().replace(/[\/\\:*?"<>|]/g,'_')||'desenho')+'.'+ext;const p='/saida/'+n;try{FS.unlink(p)}catch(e){}QUER.set(p,{nome:n,copia:!!tam||!/ase|png|gif|bmp|jpg|webp|tga|pcx|ico/.test(ext)||!/^Save (As|File)$/.test(orig),t:Date.now()});FOLHA.fim=null;fechaFolha(true);ok(esc_+'|'+p)};r.append(b)});
  FOLHA.fim=()=>ok('')})}
/* ajustes e pincéis próprios */
function guardaAjustes(){try{P('config');const o={};const anda=(d,n)=>{if(n>5)return;for(const f of FS.readdir(d)){if(f[0]==='.'&&f!=='.config')continue;const p=d+'/'+f,s=FS.stat(p);if(FS.isDir(s.mode))anda(p,n+1);else if(s.size<200000&&!/\.log$/.test(f))o[p]=em64(FS.readFile(p))}};anda('/casa',0);PAI.guardaAjustes(JSON.stringify(o))}catch(e){}}
/* rascunho: uma cópia fora do projeto, a cada minuto com mudança */
let LIMPO=0,ultR='';
async function rascunho(){if(falhou||!S.docs||!S.mod||S.janela||FOLHA||G)return;const k=[S.desfaz,S.refaz].join();const p='/saida/rascunho.aseprite';try{await pede(p,true);const b=FS.readFile(p);const h=b.length+':'+b.slice(-64).join();if(h!==ultR){ultR=h;PAI.rascunho(b,ORIG?ORIG.nome:'')}}catch(e){}}
setInterval(rascunho,60000);
setInterval(()=>{if(document.hidden||falhou||!FER.length)return;if(!G)olha();vigia();cabe();PAI.vivo&&PAI.vivo(!!S.docs)},450);
/* janela do editor maior que a tela: abre espaço até caber, sem cortar */
function cabe(){let f=1;if(S.janela){const l=P('janela',0),a=P('janela',1);const w=palco.clientWidth*dpr(),h=palco.clientHeight*dpr();f=Math.min(2.6,Math.max(1,(l+4)/w,(a+4)/h));if(f<1.02)f=1}if(Math.abs(f-zoomTela)>.02&&(f>zoomTela||!S.janela)){zoomTela=f;mede()}}
function mede(){const w=palco.clientWidth,h=palco.clientHeight;if(!w||!h)return;Module.telaL=Math.round(w*dpr()*zoomTela);Module.telaA=Math.round(h*dpr()*zoomTela);if(Module.acorda)Module.acorda()}
new ResizeObserver(mede).observe(palco);mede();
function sair(){if(!S.docs||!S.mod||falhou){guardaSai();return}folha('Sair do editor?',d=>{const a=E('button','bt p','Guardar e sair'),b=E('button','bt','Sair sem guardar'),c=E('button','bt','Continuar desenhando');a.onclick=async()=>{fechaFolha(true);if(!ORIG){manda('SaveFileAs');return}try{await grava(DOC,ORIG.nome,false);guardaSai()}catch(e){dica(e.message||String(e),4000)}};b.onclick=()=>{fechaFolha(true);PAI.rascunho(null);guardaSai()};c.onclick=()=>fechaFolha();rol(d,E('p','','Há mudanças que ainda não foram para o arquivo.'),a,b,c)})}
function guardaSai(){if(!falhou&&Module._ponte_pronto)guardaAjustes();PAI.fecha()}
window.VOLTA=()=>{if(FOLHA){fechaFolha();return}if(S.janela){P('tecla',P('codigo',2),27,0);setTimeout(olha,120);return}sair()};
/* ---------- .pixil (pixilart) vira .aseprite, com camadas e quadros ---------- */
/* o que um .aseprite mais novo tem e este motor não guardaria */
function asePerde(b){try{const v=new DataView(b.buffer,b.byteOffset,b.length),q=new Set;let o=128;const n=v.getUint16(6,true);for(let i=0;i<n;i++){const t=v.getUint32(o,true),c=v.getUint32(o+12,true)||v.getUint16(o+6,true);let p=o+16;for(let k=0;k<c;k++){const z=v.getUint32(p,true),y=v.getUint16(p+4,true);if(z<6)return '';if(y===0x2023||y===0x2005&&v.getUint16(p+13,true)===3)q.add('tilemap');if(y===0x2004){const l=v.getUint16(p+8,true);if(l===1)q.add('grupos de camadas');if(l===2)q.add('tilemap')}if(y===0x2022)q.add('fatias');if(y===0x2006)q.add('ajuste fino de posição');p+=z}o+=t}return [...q].join(' e ')}catch(e){return ''}}
async function dePixil(b){let j;try{j=JSON.parse(new TextDecoder().decode(b))}catch(e){throw Error('Este .pixil não pôde ser lido.')}
 const W=+j.width,H=+j.height,F=j.frames||[];if(!(W>0&&H>0&&W<=8192&&H<=8192)||!F.length)throw Error('Este .pixil está vazio ou incompleto.');
 const c=E('canvas');c.width=W;c.height=H;const g=c.getContext('2d',{willReadFrequently:true});
 const px=src=>new Promise(ok=>{if(!/^data:image\//.test(src||''))return ok(null);const i=new Image;i.onload=()=>{g.clearRect(0,0,W,H);g.drawImage(i,0,0,W,H);ok(new Uint8Array(g.getImageData(0,0,W,H).data.buffer.slice(0)))};i.onerror=()=>ok(null);i.src=src});
 const nomes=[];F.forEach(f=>(f.layers||[]).forEach((l,i)=>{if(!nomes[i])nomes[i]={n:l.name||'Camada '+(i+1),o:l.opacity==null?1:+l.opacity,v:l.active!==false&&l.visible!==false}}));
 const Q=[];for(const f of F){const cel=[];for(let i=0;i<(f.layers||[]).length;i++){const d=await px(f.layers[i].src||(f.layers[i].options&&f.layers[i].options.src));if(d&&d.some((v,k)=>(k&3)===3&&v))cel.push([i,d])}Q.push({ms:Math.max(10,Math.min(65535,+f.speed||100)),cel})}
 return fazAse(W,H,nomes,Q)}
function fazAse(W,H,cam,Q){const te=new TextEncoder,U=(n,v)=>{const a=new Uint8Array(n);for(let i=0;i<n;i++)a[i]=v/2**(8*i)&255;return a};
 const cola=x=>{let n=0;x.forEach(a=>n+=a.length);const o=new Uint8Array(n);n=0;x.forEach(a=>{o.set(a,n);n+=a.length});return o};const ck=(t,...x)=>{const d=cola(x);return cola([U(4,d.length+6),U(2,t),d])};
 const fr=Q.map((q,i)=>{const cs=[];if(!i)cam.forEach(l=>{const n=te.encode(l.n);cs.push(ck(0x2004,U(2,(l.v?1:0)|2),U(2,0),U(2,0),U(2,0),U(2,0),U(2,0),U(1,Math.round(Math.max(0,Math.min(1,l.o))*255)),U(3,0),U(2,n.length),n))});
  q.cel.forEach(([l,d])=>cs.push(ck(0x2005,U(2,l),U(2,0),U(2,0),U(1,255),U(2,0),U(7,0),U(2,W),U(2,H),d)));const c=cola(cs);return cola([U(4,c.length+16),U(2,0xF1FA),U(2,cs.length),U(2,q.ms),U(6,0),c])});
 const corpo=cola(fr);return cola([U(4,corpo.length+128),U(2,0xA5E0),U(2,Q.length),U(2,W),U(2,H),U(2,32),U(4,1),U(2,100),U(8,0),U(1,0),U(3,0),U(2,0),U(1,1),U(1,1),new Uint8Array(92),corpo])}
