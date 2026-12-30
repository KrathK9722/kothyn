'use strict';
/* Korite, o editor de sprites do Kothyn: a tela de toque. O motor é o LibreSprite 1.3 (GPL 2), compilado para rodar aqui dentro. */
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
Object.assign(ICO,{trava:'<rect x="5" y="11" width="14" height="9" rx="1.5"/><path d="M8 11V8a4 4 0 018 0v3"/>',solta:'<rect x="5" y="11" width="14" height="9" rx="1.5"/><path d="M8 11V8a4 4 0 017.5-2"/>',cego:'<path d="M3 12c3-5 6-7 9-7s6 2 9 7c-3 5-6 7-9 7s-6-2-9-7z"/><path d="M4 20L20 4"/>',toca:'<path d="M7 5l12 7-12 7z"/>',para:'<path d="M8 5v14M16 5v14"/>',dupl:'<rect x="8" y="8" width="12" height="12" rx="1.5"/><path d="M16 8V4H4v12h4"/>',lixo:'<path d="M5 7h14M10 7V4h4v3M7 7l1 13h8l1-13"/>',tempo:'<circle cx="12" cy="12" r="8"/><path d="M12 7v5l3 2"/>',etiq:'<path d="M4 4h8l8 8-8 8-8-8z"/><circle class="c" cx="8" cy="8" r="1.3"/>',arruma:'<rect x="3" y="4" width="18" height="16" rx="1.5"/><path d="M3 9h18M9 9v11"/>',lupa:'<circle cx="10.5" cy="10.5" r="6"/><path d="M15 15l5 5"/>',alvo:'<circle cx="12" cy="12" r="5"/><path d="M12 2v6M12 16v6M2 12h6M16 12h6"/>',grade:'<path d="M4 4h16v16H4zM4 12h16M12 4v16"/>'});
const ic=n=>'<svg viewBox="0 0 24 24" aria-hidden="true">'+(ICO[n]||ICO.arq)+'</svg>';
/* o que o Kothyn oferece ao Korite; sem ele (página de teste), nada sai daqui */
const PAI=(()=>{try{return parent!==window&&parent.EDITOR||null}catch(e){return null}})()||window.EDITOR_TESTE||{inicial:async()=>null,fecha(){},ajustes:async()=>null,guardaAjustes(){},salva:async()=>({}),escolhe:async()=>null,rascunho(){},vivo(){},abertas(){}};
let S={}, FER=[], PAL='', PAINEIS=0, falhou='', LAY={}, D={}, TEMPO=null, MIRA=null, FOCO=false;
/* D: o que se sabe de cada desenho aberto, pelo número dele no motor: {ref, nome, p, conv, novo} */
const TELA='/casa/.config/libresprite/tela.json';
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
  try{LAY=Object.assign({},JSON.parse(FS.readFile(TELA,{encoding:'utf8'})))}catch(e){}
  arrumaIni();removeRunDependency('dados')}).catch(e=>parou('Os arquivos do editor não carregaram.'))}],
 setStatus(){},monitorRunDependencies(){},
 onRuntimeInitialized(){anda(.7);setTimeout(()=>{try{Module._motor_main()}catch(e){if(e!=='unwind')parou(e)}espera()},30)},
 onAbort(x){parou(x)},
 escolheArquivo:(t,p,ex,salvar,tam)=>escolheArquivo(t,p,ex,salvar,tam),
 gravou(n,ok){const f=GRAVA[n];delete GRAVA[n];if(f)f(ok)}};
const INI='/casa/.config/libresprite/libresprite.ini', GRAVA={};let nGrava=0;
const HUD={p:1.05,m:1.4,g:1.75}, escalaBase=()=>Math.max(1,Math.round(dpr()*HUD[LAY.hud||'p']));
/* a escala das janelas do motor segue o tamanho dos botões */
function arrumaIni(){let t='';try{t=FS.readFile(INI,{encoding:'utf8'})}catch(e){}const poe=(s,k,x)=>{const r=new RegExp('(\\['+s+'\\][^\\[]*?\\n)'+k+' *=[^\\n]*');if(r.test(t))t=t.replace(r,'$1'+k+' = '+x);else if(t.includes('['+s+']'))t=t.replace('['+s+']\n','['+s+']\n'+k+' = '+x+'\n');else t+='\n['+s+']\n'+k+' = '+x+'\n'};poe('experimental','ui_scale',escalaBase());poe('general','show_scrollbars','false');poe('editor','show_scrollbars','false');poe('general','autoshow_timeline','false');FS.writeFile(INI,t)}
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
/* ---------- começo e desenhos abertos ---------- */
capa('<h1>Korite</h1><div class="barra"><i></i></div><p>Preparando as ferramentas</p>');document.body.classList.add('vazio');anda(.2);
function espera(){if(falhou)return;if(!Module._ponte_pronto||!P('pronto'))return setTimeout(espera,60);anda(1);FER=J('ferramentas');monta();P('paineis',PAINEIS);comeca()}
const LE='ase,aseprite,pixil,png,gif,bmp,jpg,jpeg,webp,tga,pcx,ico,fli,flc,qoi,anim', dorme=ms=>new Promise(r=>setTimeout(r,ms));
async function comeca(){let a=null;try{a=await PAI.inicial()}catch(e){return naoAbriu(e)}ABRE(a)}
const naoAbriu=e=>{ESPERA_=false;if(S.docs)return dica(e.message||String(e),4500);capa('<h1>Não abriu</h1><p>'+esc(e.message||e)+'</p><button class="bt p" data-a="fecha">Voltar</button>')};
function inicio(){document.body.classList.add('vazio');capa('<h1>Korite</h1><p>Comece um desenho novo ou abra um que já existe.</p><button class="bt p" data-a="novo">Desenho novo</button><button class="bt" data-a="abrir">Abrir arquivo</button><button class="bt" data-a="fecha">Voltar para o Kothyn</button>')}
const ACT={fecha(){sair()},novo(){novoD()},async abrir(){try{const r=await PAI.escolhe('Abrir desenho',LE);if(r&&!TEM(r.ref))await poe(r)}catch(e){naoAbriu(e)}},importa(){manda('ImportSpriteSheet')}};
/* chamadas do Kothyn */
window.MORTO=()=>!!falhou;
window.TEM=ref=>{const i=Object.keys(D).find(k=>D[k].ref===ref);if(!i)return false;vai(+i);return true};
window.ABRE=a=>{if(falhou||!FER.length)return;if(a&&a.bytes)poe(a);else if(a&&ACT[a.faz])ACT[a.faz]();else if(!S.docs)inicio()};
window.DORME=async v=>{if(v){fechaFolha(true);fechaSolto();await rascunho();guardaAjustes();Module.dorme=true}else{Module.dorme=false;if(Module.acorda)Module.acorda();mede();ult='';olha()}};
let nDoc=0;
async function espDoc(antes,ms){ESPERA_=true;for(let i=0;i<ms/50;i++){await dorme(50);S=J('estado');if(S.docs>antes||S.id&&!D[S.id])return true}return false}
async function poe(a){try{let nome=a.nome.replace(/[\/\\]/g,'_'),b=new Uint8Array(a.bytes),ext=tipoDe(nome),conv='',novo='';
  if(ext==='pixil'){b=await dePixil(b);conv=nome.replace(/\.pixil$/i,'.aseprite');nome=conv}
  if(ext==='ase'||ext==='aseprite'){novo=asePerde(b);if(novo){conv=nome.replace(/\.[^.]+$/,'')+'-editado.aseprite';nome=conv}}
  const p='/projeto/'+(++nDoc)+'/'+nome, antes=S.docs||0;FS.mkdirTree('/projeto/'+nDoc);FS.writeFile(p,b);P('abre',p);
  if(!await espDoc(antes,12000)){if(S.janela)await espDoc(antes,1e6);else throw Error('Este arquivo não pôde ser lido. Ele pode estar incompleto ou em um formato diferente do nome.')}
  D[S.id]={ref:a.ref||novaRef(),nome,p,conv,novo:!a.ref||!!a.novo};chega();
  if(novo)setTimeout(()=>folha('Aberto como cópia',d=>{const k=E('button','bt p','Entendi');k.onclick=()=>fechaFolha();rol(d,E('p','','Este arquivo usa '+esc(novo)+', que o Korite ainda não entende por completo. Para o original não perder nada, as mudanças vão para '+esc(conv)+'.'),k)}),500);
  else if(conv)setTimeout(()=>dica('Aberto a partir do .pixil. Ao guardar, vira '+conv+'.',5000),700);if(a.rascunho)dica('Rascunho recuperado',3000)
 }catch(e){naoAbriu(e)}}
const novaRef=()=>'Korite-rascunho-'+Date.now()+'.aseprite';
function chega(){ESPERA_=false;document.body.classList.remove('vazio');$('#capa').classList.add('vai');ult='';olha();if((S.quadros>1||S.camadas>1)&&TEMPO===null)TEMPO=true;tela();setTimeout(()=>{P('encaixa');olha()},180)}
function vai(id){if(S.id===id)return;P('vai',id);setTimeout(()=>{ult='';olha();P('encaixa')},140)}
function fechaAba(id){const x=J('docs').find(x=>x.id===id);if(!x)return;const o=D[id]||{};
 const tira=()=>{PAI.rascunho(o.ref,null);delete D[id];P('fecha',id);setTimeout(()=>{ult='';olha();if(!S.docs){inicio();PAI.fecha()}},220)};
 if(!x.mod)return tira();if(S.id!==id)vai(id);
 folha('Fechar '+(o.nome||'este desenho')+'?',d=>{const a=E('button','bt p','Guardar e fechar'),b=E('button','bt','Fechar sem guardar'),c=E('button','bt','Continuar aberto');a.onclick=async()=>{fechaFolha(true);if(await guarda())tira()};b.onclick=()=>{fechaFolha(true);tira()};c.onclick=()=>fechaFolha();rol(d,E('p','','Há mudanças que ainda não foram para o arquivo.'),a,b,c)})}
function novoD(){let w=32,h=32,bg=0,md=0;folha('Desenho novo',d=>{const t=E('div','gr t4'),l=E('div','dup'),iw=E('input','bus'),ih=E('input','bus');[iw,ih].forEach(i=>{i.inputMode='numeric';i.maxLength=4});
  const ve=()=>{iw.value=w;ih.value=h;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};
  t.append(...[8,16,32,48,64,96,128,256].map(n=>{const b=E('button','',n+' x '+n);b.dataset.n=n;b.onclick=()=>{w=h=n;ve()};return b}));
  iw.oninput=()=>{w=+iw.value||0;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};ih.oninput=()=>{h=+ih.value||0;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};
  const lw=E('label','','Largura'),lh=E('label','','Altura');lw.append(iw);lh.append(ih);l.append(lw,lh);
  const esc1=(ops,at,fn)=>{const g=E('div','gr t3');g.append(...ops.map((o,i)=>{const b=E('button','',o);b.setAttribute('aria-pressed',i===at);b.onclick=()=>{fn(i);[...g.children].forEach(x=>x.setAttribute('aria-pressed',x===b))};return b}));return g};
  const ok=E('button','bt p','Criar');ok.onclick=async()=>{if(!(w>0&&h>0&&w<=4096&&h<=4096))return dica('Use de 1 a 4096 pixels');fechaFolha(true);const antes=S.docs||0;manda('NewFile',{width:w,height:h,mode:md,bg});if(await espDoc(antes,6000)){D[S.id]={ref:novaRef(),nome:'Sem nome '+(++nDoc),p:'',novo:true};chega()}};
  rol(d,t,E('h3','','Outro tamanho'),l,E('h3','','Fundo'),esc1(['Transparente','Branco','Preto'],0,i=>bg=i),E('h3','','Cores'),esc1(['RGB','Cinza','Paleta'],0,i=>md=i),ok);ve()})}
function sair(){PAI.fecha()}
window.VOLTA=()=>{if(!$('#arr').hidden)return arruma(false);if(!$('#solto').hidden)return fechaSolto();if(FOLHA){fechaFolha();return}if(FOCO)return foco(false);if(S.janela){P('tecla',P('codigo',2),27,0);setTimeout(olha,120);return}sair()};
/* ---------- a tela: lugar e tamanho de cada painel ---------- */
const NOMES={ferr:'Ferramentas',cores:'Cores',op:'Opções',tempo:'Camadas e quadros'}, IDP={ferr:'#ferr',cores:'#cores',op:'#opcoes',tempo:'#tempo'}, AREA={ferr:'fer',cores:'cor',op:'op',tempo:'tem'};
const PADRAO={alto:{ferr:{l:'b',n:1},cores:{l:'b',n:2},op:{l:'b',n:1},tempo:{l:'b',n:32}},largo:{ferr:{l:'e',n:2},cores:{l:'d',n:3},op:{l:'b',n:1},tempo:{l:'d',n:34}},tab:{ferr:{l:'e',n:1},cores:{l:'d',n:4},op:{l:'c',n:1},tempo:{l:'b',n:26}}};
const PODE={ferr:'bed',cores:'bed',op:'bc',tempo:'bedc'}, MAX={ferr:3,cores:6,op:2,tempo:65};
const qual=()=>innerWidth>=700&&innerHeight>=561?'tab':innerWidth>innerHeight?'largo':'alto';
function lay(){const k=qual(),b=PADRAO[k],s=LAY[k]||{},o={};for(const p in b){const x=s[p]||{};o[p]={l:PODE[p].includes(x.l)||x.l==='x'&&p!=='ferr'?x.l:b[p].l,n:x.n>0?Math.min(MAX[p],x.n):b[p].n}}return o}
function poeLay(p,o){const k=qual();LAY[k]=LAY[k]||{};LAY[k][p]=Object.assign({},lay()[p],o);tela();guardaLay()}
let tLay;function guardaLay(){clearTimeout(tLay);tLay=setTimeout(()=>{try{FS.writeFile(TELA,JSON.stringify(LAY));guardaAjustes()}catch(e){}},700)}
let telaK='';
function tela(){const T=lay(),k=qual(),vz=document.body.classList.contains('vazio')||FOCO, tem=p=>!vz&&T[p].l!=='x'&&(p!=='tempo'||TEMPO);
 document.documentElement.dataset.hud=LAY.hud||'p';document.body.classList.toggle('largo',k!=='alto');
 const rem=parseFloat(getComputedStyle(document.documentElement).fontSize), ord=['ferr','cores','op','tempo'].filter(tem), L=l=>ord.filter(p=>T[p].l===l);
 const e=L('e'),d=L('d').reverse(),c=L('c'),b=L('b').reverse(), ar=(p,x)=>p==='tempo'&&x!=='palco'?x:AREA[p], lin=x=>'"'+[...e.map(p=>ar(p,x)),x,...d.map(p=>ar(p,x))].join(' ')+'"';
 const cols=e.length+d.length+1, rows=[...c.map(p=>AREA[p]),'palco',...b.map(p=>AREA[p])];
 document.body.style.gridTemplateAreas=['"'+Array(cols).fill('topo').join(' ')+'"',...rows.map(lin)].join(' ');
 document.body.style.gridTemplateColumns=[...e.map(()=>'auto'),'minmax(0,1fr)',...d.map(()=>'auto')].join(' ');
 document.body.style.gridTemplateRows=['auto',...rows.map(r=>r==='palco'?'minmax(0,1fr)':'auto')].join(' ');
 for(const p in IDP){const q=$(IDP[p]),{l,n}=T[p],v=l==='e'||l==='d';q.hidden=!tem(p);q.classList.toggle('v',v);q.classList.toggle('esq',l==='e');q.classList.toggle('dir',l==='d');q.style.width=q.style.height='';
  if(p==='ferr'){const N=FER.length||11;if(v){q.style.width=(3.1*n+.5)*rem+'px';q.style.gridTemplateColumns='repeat('+n+',1fr)';q.style.gridTemplateRows='repeat('+Math.ceil(N/n)+',minmax(30px,'+3.2*rem+'px))'}else{q.style.gridTemplateRows='';q.style.gridTemplateColumns='repeat('+Math.ceil(N/n)+',minmax(0,1fr))'}}
  if(p==='cores'){const u=(n>1||v?1.85:2.4)*rem,pl=$('#pal');if(pl){if(v){q.style.width=Math.max(4.2*rem,n*(u+3)+10)+'px';pl.style.gridTemplateColumns='repeat('+n+',minmax(0,1fr))';pl.style.gridTemplateRows=pl.style.gridAutoFlow=pl.style.maxHeight='';pl.style.gridAutoColumns=''}else{pl.style.gridTemplateColumns='';pl.style.gridTemplateRows='repeat('+n+','+u+'px)';pl.style.gridAutoFlow='column';pl.style.gridAutoColumns=u+'px'}}}
  if(p==='op')q.style.maxHeight='';
  if(p==='tempo'){if(v)q.style.width=Math.round(innerWidth*n/100)+'px';else q.style.height=Math.round(innerHeight*n/100)+'px'}}
 const ac=$('#acoes');if(ac){const dentro=T.cores.l==='b'&&tem('cores')?$('#cores'):$('#topo');if(ac.parentNode!==dentro){if(dentro.id==='topo')dentro.insertBefore(ac,$('#bg'));else dentro.append(ac)}}
 const bc=$('#bc');if(bc)bc.setAttribute('aria-pressed',!!tem('tempo'));
 const kk=JSON.stringify([T,TEMPO,k,vz]);if(kk!==telaK){telaK=kk;tempoK='';tempo();pega();if(S.docs)menusP()}}
addEventListener('resize',()=>{fechaSolto();if(!$('#arr').hidden)arruma(false);tela();setTimeout(()=>{if(S.docs)P('encaixa')},260)});
/* a alça de Camadas e quadros fica sempre à mão */
function pega(){const q=$('#tempo'),l=lay().tempo.l;let a=$('.puxa',q);if(!a){a=E('div','puxa');q.append(a);puxa(a,'tempo')}a.className='puxa '+(l==='b'||l==='c'?'h':l==='e'?'w e':'w d');a.style.top=l==='c'?'auto':'';a.style.bottom=l==='c'?'-11px':''}
function puxa(a,p,fim){a.onpointerdown=e=>{e.preventDefault();e.stopPropagation();a.setPointerCapture(e.pointerId);const T=lay()[p],l=T.l,v=l==='e'||l==='d',r=$(IDP[p]).getBoundingClientRect(),ini=v?r.width:r.height,x0=e.clientX,y0=e.clientY,rem=parseFloat(getComputedStyle(document.documentElement).fontSize);let ult_=T.n;
  a.onpointermove=m=>{const dd=l==='b'?y0-m.clientY:l==='c'?m.clientY-y0:l==='e'?m.clientX-x0:x0-m.clientX,t=ini+dd;let n;if(p==='tempo')n=Math.max(v?22:14,Math.min(65,Math.round(t/(v?innerWidth:innerHeight)*100)));else{const u=p==='ferr'?(v?3.1*rem:3.1*rem):p==='cores'?1.9*rem+3:3.1*rem;n=Math.max(1,Math.min(MAX[p],Math.round((t-8)/u)))}if(n!==ult_){ult_=n;poeLay(p,{n});if(fim)fim()}};
  a.onpointerup=a.onpointercancel=()=>{a.onpointermove=null;setTimeout(()=>S.docs&&P('encaixa'),120)}}}
/* arrumar: cada painel vira uma peça que muda de lado e de tamanho */
function arruma(on){const a=$('#arr');if(!on){a.hidden=true;a.replaceChildren();setTimeout(()=>S.docs&&P('encaixa'),150);return}fechaFolha(true);fechaSolto();if(!TEMPO){TEMPO=true;tela()}a.hidden=false;
 const des=()=>{a.replaceChildren();const T=lay(),pr=palco.getBoundingClientRect();
  const m=E('div','meio','<p>Arraste para mudar de lado. Puxe a borda para o tamanho.</p>'),bs=E('div'),bt=(t,c,f)=>{const b=E('button',c,t);b.onclick=f;bs.append(b)};
  bt('Pronto','p',()=>arruma(false));bt('Voltar ao padrão','',()=>{delete LAY[qual()];tela();guardaLay();des()});bt('Inverter lados','',()=>{for(const p in T){const l=T[p].l;if(l==='e'||l==='d')poeLay(p,{l:l==='e'?'d':'e'})}des()});
  for(const p in T)if(T[p].l==='x')bt('Mostrar '+NOMES[p].toLowerCase(),'',()=>{poeLay(p,{l:PADRAO[qual()][p].l});des()});
  m.append(bs);m.style.cssText='left:'+pr.left+'px;top:'+pr.top+'px;width:'+pr.width+'px;height:'+pr.height+'px';a.append(m);
  for(const p in T){if(T[p].l==='x')continue;const r=$(IDP[p]).getBoundingClientRect(),l=T[p].l,v=l==='e'||l==='d',n=E('div','pn'+(r.width<120?' em':''),'<span>'+NOMES[p]+'</span>');n.style.cssText='left:'+r.left+'px;top:'+r.top+'px;width:'+r.width+'px;height:'+r.height+'px';
   if(p!=='ferr'){const x=E('button','es','Esconder');x.onpointerdown=e=>e.stopPropagation();x.onclick=()=>{poeLay(p,{l:'x'});des()};n.append(x)}
   const h=E('div','alca '+(v?'w':'h'));h.style[l==='b'?'top':l==='c'?'bottom':l==='e'?'right':'left']='-17px';n.append(h);puxa(h,p,()=>{const r=$(IDP[p]).getBoundingClientRect();n.style.left=r.left+'px';n.style.top=r.top+'px';n.style.width=r.width+'px';n.style.height=r.height+'px'});h.addEventListener('pointerup',()=>setTimeout(des,30));
   n.onpointerdown=e=>{if(e.target===h)return;e.preventDefault();n.setPointerCapture(e.pointerId);const x0=e.clientX,y0=e.clientY;let z=null,lado='';
    n.onpointermove=q=>{const dx=q.clientX-x0,dy=q.clientY-y0;if(Math.hypot(dx,dy)<8&&!z)return;n.classList.add('leva');n.style.transform='translate('+dx+'px,'+dy+'px)';const t=$('#topo').getBoundingClientRect().bottom,H=innerHeight-t,fx=q.clientX/innerWidth,fy=(q.clientY-t)/H,op={e:fx,d:1-fx,c:fy,b:1-fy};lado=[...PODE[p]].reduce((s,i)=>op[i]<op[s]?i:s);if(!z){z=E('div','zona');a.append(z)}const g=64;z.style.cssText=lado==='e'?'left:4px;top:'+(t+4)+'px;width:'+g+'px;height:'+(H-8)+'px':lado==='d'?'right:4px;top:'+(t+4)+'px;width:'+g+'px;height:'+(H-8)+'px':'left:4px;right:4px;height:'+g+'px;'+(lado==='c'?'top:'+(t+4)+'px':'bottom:4px')};
    n.onpointerup=n.onpointercancel=()=>{n.onpointermove=null;if(z&&lado&&lado!==l){const v2=lado==='e'||lado==='d',o={l:lado};if(v2!==v)o.n=p==='tempo'?(v2?36:32):p==='cores'?(v2?3:2):p==='ferr'?(v2&&innerHeight<560?2:1):1;poeLay(p,o)}des()}};
   a.append(n)}};des()}
function foco(v){FOCO=v;document.body.classList.toggle('foco',v);$('#mostra').hidden=!v;tela();setTimeout(()=>P('encaixa'),200);if(v)dica('Dois dedos desfazem. O botão do canto traz tudo de volta.',3200)}
/* ---------- barras ---------- */
const G2=[['Desfazer','desf','bd'],['Refazer','refaz','br'],['Camadas e quadros','cam','bc']];
function monta(){
 $('#topo').innerHTML='<button class="ib" id="bv" aria-label="Voltar para o Kothyn">'+ic('volta')+'</button><div id="menus" role="menubar"></div><div id="abas" role="tablist"></div><button class="ib" id="bn" aria-label="Desenho novo ou abrir">'+ic('soma')+'</button><div id="acoes">'+G2.map(x=>'<button class="ib" id="'+x[2]+'" aria-label="'+x[0]+'">'+ic(x[1])+'</button>').join('')+'</div><button class="ib guarda" id="bg" aria-label="Guardar">'+ic('disco')+'</button>';
 $('#bv').onclick=sair;$('#bd').onclick=()=>manda('Undo');$('#br').onclick=()=>manda('Redo');$('#bg').onclick=()=>guarda();$('#bc').onclick=()=>mostraTempo();
 $('#bn').onclick=e=>desce($('#bn'),[{t:'Desenho novo',i:'soma',f:()=>novoD()},{t:'Abrir arquivo',i:'arq',f:()=>ACT.abrir()},{t:'Importar folha de sprites',i:'grade',f:()=>ACT.importa()}]);
 $('#mostra').innerHTML=ic('arruma');$('#mostra').onclick=()=>foco(false);
 $('#ferr').replaceChildren(...FER.map(g=>{const b=E('button',g.f.length>1?'mais':'');b.onclick=()=>{if(b.getAttribute('aria-pressed')==='true'&&g.f.length>1)grupo(g);else{P('ferramenta',USO[g.g]||g.f[0].id);olha()}};b.oncontextmenu=e=>{e.preventDefault();if(g.f.length>1)grupo(g)};b.dataset.g=g.g;return b}));
 $('#cores').innerHTML='<div class="duas"><button class="f" aria-label="Cor principal"></button><button class="b" aria-label="Cor de fundo"></button></div><button class="ib" id="tc" aria-label="Trocar as duas cores">'+ic('troca')+'</button><div id="pal"></div>';
 $('.duas .f').onclick=()=>cor(0);$('.duas .b').onclick=()=>cor(1);$('#tc').onclick=()=>manda('SwitchColors');
 const rz=$('#risca');rz.innerHTML=ic('pencil');rz.onpointerdown=e=>{e.preventDefault();rz.setPointerCapture(e.pointerId);if(MIRA){P('ponteiro',0,MIRA.x|0,MIRA.y|0,0,1,0,0);P('ponteiro',1,MIRA.x|0,MIRA.y|0,1,1,0,0);MIRA.b=1;rz.classList.add('on')}};rz.onpointerup=rz.onpointercancel=()=>{if(MIRA&&MIRA.b){P('ponteiro',2,MIRA.x|0,MIRA.y|0,1,1,0,0);MIRA.b=0;rz.classList.remove('on');setTimeout(olha,80)}};
 tela();olha()}
function mostraTempo(){if(lay().tempo.l==='x'){TEMPO=true;poeLay('tempo',{l:PADRAO[qual()].tempo.l})}else TEMPO=!TEMPO;tela();setTimeout(()=>P('encaixa'),180)}
/* cursor de precisão: o dedo empurra o cursor de longe, e o botão desenha */
function mira(v){if(v){MIRA={x:Module.telaL/2,y:Module.telaA/2,b:0};moveMira(0,0);dica('Arraste para mover o cursor. Segure o lápis do canto para riscar.',4200)}else MIRA=null;$('#mira').hidden=$('#risca').hidden=!v}
function moveMira(dx,dy){if(!MIRA)return;MIRA.x=Math.max(0,Math.min(Module.telaL-1,MIRA.x+dx));MIRA.y=Math.max(0,Math.min(Module.telaA-1,MIRA.y+dy));P('ponteiro',0,Math.round(MIRA.x),Math.round(MIRA.y),0,1,0,0);const m=$('#mira');m.style.left=MIRA.x*palco.clientWidth/Module.telaL+'px';m.style.top=MIRA.y*palco.clientHeight/Module.telaA+'px'}
const USO={};
const LIMPA=t=>t.replace(/^Ferramenta (de |do |da )?/i,'').replace(/ Tool$/,'').replace(/^./,c=>c.toUpperCase());
function grupo(g){const b=[...document.querySelectorAll('#ferr button')].find(b=>b.dataset.g===g.g);desce(b,g.f.map(t=>({t:LIMPA(TXT(t.t)),i:t.id,ck:S.ferramenta===t.id,f:()=>{P('ferramenta',t.id);setTimeout(olha,60)}})))}
const PT={'Selection Tools':'Seleção','Pencil Tool':'Lápis','Spray Tool':'Spray','Eraser Tool':'Borracha','Eyedropper Tool':'Conta-gotas','Zoom Tool':'Lupa','Hand Tool':'Mão','Move Tool':'Mover','Slice Tool':'Fatia','Paint Bucket Tool':'Balde','Gradient Tool':'Degradê','Line Tool':'Linha','Curve Tool':'Curva','Rectangle Tool':'Retângulo','Filled Rectangle Tool':'Retângulo cheio','Ellipse Tool':'Elipse','Filled Ellipse Tool':'Elipse cheia','Contour Tool':'Contorno','Polygon Tool':'Polígono','Blur Tool':'Desfoque','Jumble Tool':'Embaralhar','Rectangular Marquee Tool':'Seleção em retângulo','Elliptical Marquee Tool':'Seleção em elipse','Lasso Tool':'Laço','Polygonal Lasso Tool':'Laço de pontos','Magic Wand Tool':'Varinha mágica'};
const TXT=t=>PT[t]||t;
let ult='',abasK='';
function abas(){const l=J('docs'),k=JSON.stringify(l.map(x=>[x,D[x.id]&&D[x.id].nome]));if(k===abasK)return;abasK=k;const c=$('#abas');
 c.replaceChildren(...l.map(x=>{const n=D[x.id]&&D[x.id].nome||x.p.split('/').pop()||'Sem nome',b=E('div','aba','<button role="tab">'+esc(n)+'</button><button class="x" aria-label="Fechar '+esc(n)+'">'+(x.mod?'<i></i>':ic('fecha'))+'</button>');if(x.at)b.setAttribute('aria-current','true');b.firstChild.onclick=()=>x.at?arquivo():vai(x.id);b.lastChild.onclick=()=>fechaAba(x.id);return b}));
 const a=$('.aba[aria-current]');if(a)a.scrollIntoView({block:'nearest',inline:'nearest'});PAI.abertas(l.map(x=>({ref:D[x.id]&&D[x.id].ref||'',nome:D[x.id]&&D[x.id].nome||'Sem nome',mod:x.mod,at:x.at})))}
function olha(){if(falhou||!Module._ponte_pronto||!$('#bg'))return;let e;try{e=J('estado')}catch(x){return}S=e;document.body.classList.toggle('janela',!!e.janela);if(e.id&&!D[e.id]&&!ESPERA_)D[e.id]={ref:novaRef(),nome:(e.arquivo||'').split('/').pop()||'Sem nome',p:'',novo:true};
 tecladoVe();abas();if(TEMPO)tempo();const k=JSON.stringify(e);if(k===ult)return;ult=k;const o=D[e.id];
 if(e.docs&&document.body.classList.contains('vazio')&&$('#capa').classList.contains('vai')){document.body.classList.remove('vazio');tela()}
 if(e.docs&&!$('#capa').classList.contains('vai')&&o&&!ESPERA_)chega();
 $('#bd').disabled=!e.desfaz;$('#br').disabled=!e.refaz;$('#bg').disabled=!e.docs||!e.mod&&!!o&&!o.conv&&!o.novo;menusP();
 document.querySelectorAll('#ferr button').forEach((b,i)=>{const g=FER[i],t=g.f.find(x=>x.id===e.ferramenta);if(t)USO[g.g]=t.id;const x=t||g.f.find(x=>x.id===USO[g.g])||g.f[0];if(b.dataset.t!==x.id){b.dataset.t=x.id;b.innerHTML=ic(x.id);b.setAttribute('aria-label',LIMPA(TXT(x.t)))}b.setAttribute('aria-pressed',!!t)});
 const f=$('.duas .f'),b=$('.duas .b');f.style.background=e.cor;f.classList.toggle('vazia',!e.cor);b.style.background=e.corFundo;b.classList.toggle('vazia',!e.corFundo);
 const pk=e.paleta+'|';if(PAL!==pk){PAL=pk;const p=$('#pal');p.replaceChildren(...J('paleta').map(c=>{const b=E('button');b.style.background=c;b.dataset.c=c;b.setAttribute('aria-label','Cor '+c);b.onclick=()=>{P('cor',0,c);olha()};b.oncontextmenu=x=>{x.preventDefault();P('cor',1,c);dica('Cor de fundo: '+c);olha()};return b}))}
 document.querySelectorAll('#pal button').forEach(b=>b.classList.toggle('on',b.dataset.c===e.cor));opcoes(e)}
let ESPERA_=false;
/* opções da ferramenta em uso: tudo numa linha, sem rolar */
const PINTA=new Set('pencil,spray,eraser,line,curve,rectangle,ellipse,contour,polygon,blur,jumble,filled_rectangle,filled_ellipse'.split(','));
let opK='';
function opcoes(e){const k=[e.ferramenta,e.tamanho,e.forma,e.tolerancia,e.contiguo,e.pixel,e.opacidade,e.simetria,e.cebola,e.quadros>1,e.mascara,e.mexendo,e.previa].join();if(k===opK)return;opK=k;const x=[];
 const bt=(t,i,fn,on)=>{const b=E('button','op',ic(i)+'<small>'+t+'</small>');if(on!=null)b.setAttribute('aria-pressed',!!on);b.onclick=()=>fn(b);x.push(b);return b};
 const val=(t,v,tit,min,max,un,fn)=>{const b=E('button','op','<b>'+v+un+'</b><small>'+t+'</small>');b.onclick=()=>regua(b,tit,v,min,max,un,fn);x.push(b)};
 if(e.mexendo)bt('Pronto','certo',()=>{P('tecla',P('codigo',1),13,0);olha()}).classList.add('pr');
 if(PINTA.has(e.ferramenta)){val('Pincel',e.tamanho,'Tamanho do pincel',1,64,'',v=>P('ajuste','tamanho',v));
  val('Força',Math.round(e.opacidade/2.55),'Força do traço',1,100,'%',v=>P('ajuste','opacidade',Math.round(v*2.55)));
  bt('Forma',['redondo','quadrado','risco'][e.forma]||'pencil',()=>{P('ajuste','forma',((e.forma||0)+1)%3);olha()});
  if(e.ferramenta==='pencil'||e.ferramenta==='eraser')bt('Limpo','curve',()=>{P('ajuste','pixel',e.pixel?0:1);olha()},e.pixel)}
 if(e.ferramenta==='paint_bucket'||e.ferramenta==='magic_wand'){val('Tolerância',e.tolerancia,'Tolerância',0,255,'',v=>P('ajuste','tolerancia',v));bt('Ligada','paint_bucket',()=>{P('ajuste','contiguo',e.contiguo?0:1);olha()},e.contiguo)}
 if(e.mascara)bt('Soltar','fecha',()=>manda('DeselectMask'));
 bt('Caber','tela',()=>{P('encaixa');olha()});
 bt('Simetria','simetria',b=>desce(b,[['Sem simetria',0],['Esquerda e direita',1],['Em cima e embaixo',2],['Os dois lados',3],['Diagonal',4],['Outra diagonal',8],['Meia volta',16]].map(([t,v])=>({t,ck:e.simetria===v,f:()=>{P('vista_ajuste','simetria',v);setTimeout(olha,80)}}))),e.simetria);
 if(e.quadros>1)bt('Cebola','cebola',()=>cebola(),e.cebola);
 bt('Prévia','olho',()=>{manda('TogglePreview');setTimeout(olha,120)},e.previa);
 bt('Mais','menu',()=>mais());
 $('#opcoes').replaceChildren(...x)}
/* régua para valores: arrasta, ou anda de um em um */
function regua(al,tit,v,min,max,un,fn){solto(al,d=>{const r=E('div','rg'),a=E('button','ib',ic('menos')),c=E('button','ib',ic('soma')),i=E('input'),b=E('b','',v+un);i.type='range';i.min=min;i.max=max;i.value=v;i.setAttribute('aria-label',tit);a.setAttribute('aria-label','Diminuir');c.setAttribute('aria-label','Aumentar');const poe=n=>{v=Math.max(min,Math.min(max,n));i.value=v;b.textContent=v+un;fn(v)};i.oninput=()=>poe(+i.value);a.onclick=()=>poe(v-1);c.onclick=()=>poe(v+1);r.append(a,i,c,b);d.append(E('h3','',tit),r)},()=>olha())}
const linhaR=(t,v,min,max,fn)=>{const r=E('div','rgf','<span>'+t+'</span>'),a=E('button','ib',ic('menos')),b=E('b','',v),c=E('button','ib',ic('soma'));a.setAttribute('aria-label',t+': diminuir');c.setAttribute('aria-label',t+': aumentar');const p=n=>{v=Math.max(min,Math.min(max,n));b.textContent=v;fn(v)};a.onclick=()=>p(v-1);c.onclick=()=>p(v+1);r.append(a,b,c);return r};
const linhaF=(t,v,min,max,fn)=>{const r=E('div','rgf','<span>'+t+'</span>'),i=E('input'),b=E('b','',v);i.type='range';i.min=min;i.max=max;i.value=v;i.setAttribute('aria-label',t);i.oninput=()=>{b.textContent=i.value};i.onchange=()=>fn(+i.value);r.append(i,b);return r};
const escol=(ops,at,fn,c='t3')=>{const g=E('div','gr '+c);g.append(...ops.map(([t,v])=>{const b=E('button','',t);b.setAttribute('aria-pressed',v===at);b.onclick=()=>{fn(v);[...g.children].forEach(x=>x.setAttribute('aria-pressed',x===b))};return b}));return g};
function cebola(){const q=J('quadros');if(!q)return;const c=q.ceb,m=(k,v)=>P('faz','cebola',v,0,k);folha('Casca de cebola',d=>rol(d,escol([['Desligada',0],['Ligada',1]],S.cebola,v=>P('vista_ajuste','cebola',v),''),linhaR('Quadros antes',c.antes,0,12,v=>m('antes',v)),linhaR('Quadros depois',c.depois,0,12,v=>m('depois',v)),linhaF('Força',c.forca,8,255,v=>m('forca',v)),linhaF('Some por quadro',c.passo,0,120,v=>m('passo',v)),E('h3','','Cores'),escol([['Do desenho',0],['Vermelho e azul',1]],c.tom,v=>m('tom',v),''),E('h3','','Onde aparece'),escol([['Atrás',0],['Na frente',1]],c.frente,v=>m('frente',v),''),E('h3','','Camadas'),escol([['Todas',0],['Só a atual',1]],c.so,v=>m('so',v),'')))}
function mais(){folha('Mais opções',d=>rol(d,E('h3','','Tinta'),escol([['Simples',0],['Mistura',1],['Copia a cor',2],['Só onde já há cor',3],['Sombreado',4]],S.tinta,v=>P('ajuste','tinta',v),''),
 E('h3','','Ver'),escol([['Sem grade',0],['Grade',1],['Cada pixel',2]],S.gradePixel?2:S.grade?1:0,v=>{P('vista_ajuste','grade',v===1?1:0);P('vista_ajuste','gradePixel',v===2?1:0)}),
 E('h3','','Repetir o desenho em volta'),escol([['Não',0],['Lados',1],['Em pé',2],['Tudo',3]],S.ladrilho,v=>P('vista_ajuste','ladrilho',v),'t4'),
 E('h3','','Toque'),li('Cursor de precisão','O dedo move o cursor de longe e um botão desenha',()=>{fechaFolha();mira(!MIRA)},{i:'alvo',ck:!!MIRA}),li('Só o desenho','Esconde todos os botões',()=>{fechaFolha(true);foco(true)},{i:'tela'}),li('Barra completa da ferramenta','Ângulo, spray, degradê e o que mais o LibreSprite tiver',()=>{fechaFolha(true);painel(32)},{i:'menu',ck:PAINEIS&32})))}
function painel(b){PAINEIS^=b;P('paineis',PAINEIS);opK='';ult='';olha();if(b!==32)setTimeout(()=>{P('encaixa');olha()},140)}
/* ---------- caixas que descem de um botão ---------- */
let soltoFim=null;
function solto(al,monta,fim){fechaSolto();const s=$('#solto'),c=E('div','cx');monta(c);s.replaceChildren(c);s.hidden=false;soltoFim=fim;s.onpointerdown=e=>{if(e.target===s){e.preventDefault();fechaSolto()}};
 const r=al.getBoundingClientRect(),w=c.offsetWidth,W=innerWidth,H=innerHeight,emb=H-r.bottom,lado=lay().ferr.l;const h0=c.scrollHeight;
 if(al.closest('#ferr.v,#cores.v')){const dir=r.left<W/2;c.style.left=dir?r.right+4+'px':'';c.style.right=dir?'':W-r.left+4+'px';c.style.maxHeight=H-12+'px';c.style.top=Math.max(6,Math.min(r.top,H-Math.min(h0,H-12)-8))+'px'}
 else{c.style.left=Math.max(6,Math.min(r.left,W-w-6))+'px';if(emb>r.top||emb>=h0+12){c.style.top=r.bottom+3+'px';c.style.maxHeight=emb-12+'px'}else{c.style.bottom=H-r.top+3+'px';c.style.maxHeight=r.top-12+'px'}}al.setAttribute('aria-expanded','true');solto.al=al}
function fechaSolto(){const s=$('#solto');if(s.hidden)return;s.hidden=true;s.replaceChildren();if(solto.al)solto.al.removeAttribute('aria-expanded');const f=soltoFim;soltoFim=null;if(f)f()}
function desce(al,itens){const faz=(c,l,volta)=>{const r=[];if(volta)r.push((()=>{const b=E('button','mi',ic('volta')+'<span>'+esc(volta.t)+'</span>');b.onclick=()=>poe(volta.l,volta.v);return b})(),E('hr'));
  l.forEach(x=>{if(x.sep){r.push(E('hr'));return}const b=E('button','mi',(x.i?ic(x.i):'')+'<span>'+esc(x.t)+'</span>'+(x.s?ic('seta'):x.ck?ic('certo'):''));if(x.ck)b.setAttribute('aria-checked','true');if(x.off)b.disabled=true;b.onclick=()=>{if(x.s)return poe(x.s,{t:x.t,l,v:volta});fechaSolto();x.f()};r.push(b)});c.replaceChildren(...r)};
 let alt;const poe=(l,v)=>{solto(al,c=>faz(c,l,v))};poe(itens)}
/* ---------- menus, na ordem do LibreSprite ---------- */
const FORA=new Set(['Exit','ToggleFullScreen','ToggleTouchbar','AlternateTouchbar','AlternateToolbar','AlternateTimeline','Launch','Share','OpenScriptsFolder','Home','Timeline','CloseAllFiles']);
const TROCA={NewFile:()=>novoD(),SaveFile:()=>guarda(),OpenFile:()=>ACT.abrir(),CloseFile:()=>fechaAba(S.id)};
function podar(m,cam=''){const o=[];m.forEach((x,i)=>{const c=cam?cam+'.'+i:''+i;if(!x){if(o.length&&o[o.length-1].sep!==1)o.push({sep:1});return}if(x.c&&FORA.has(x.c))return;if(x.s){const s=podar(x.s,c);if(s.length)o.push({t:x.t,s});return}if(!x.c&&!x.on)return;o.push({t:x.t,c:x.c,off:!x.on&&!TROCA[x.c],ck:x.ck,cam:c,f:()=>acao(x.c,c)})});while(o.length&&o[o.length-1].sep)o.pop();return o}
const semAc=s=>s.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase();
const plano=(m,t='')=>m.flatMap(x=>x.sep?[]:x.s?plano(x.s,t?t+', '+x.t:x.t):[{...x,de:t}]);
function acao(c,cam){fechaFolha(true);if(TROCA[c])TROCA[c]();else{P('menu_aciona','main_menu',cam);setTimeout(olha,150)}}
const MEUS=()=>[{t:'Procurar comando',i:'lupa',f:()=>procura()},{t:'Arrumar a tela',i:'arruma',f:()=>arruma(true)},{t:'Tamanho dos botões',i:'tela',s:[['Pequeno','p'],['Médio','m'],['Grande','g']].map(([t,v])=>({t,ck:(LAY.hud||'p')===v,f:()=>{LAY.hud=v;tela();guardaLay();arrumaIni();dica('As janelas de filtro mudam na próxima abertura do Korite',3000);setTimeout(()=>P('encaixa'),200)}}))},{t:'Só o desenho',i:'olho',f:()=>foco(true)},{t:'Cursor de precisão',i:'alvo',ck:!!MIRA,f:()=>mira(!MIRA)},{sep:1},{t:'Camadas e quadros',i:'cam',ck:!!TEMPO,f:()=>mostraTempo()},{t:'Painel completo de cores',i:'cor',ck:!!(PAINEIS&4),f:()=>painel(4)},{t:'Linha do tempo do LibreSprite',i:'tempo',ck:!!(PAINEIS&64),f:()=>painel(64)},{sep:1},{t:'Sobre o Korite',i:'arq',f:()=>sobre()}];
const CURTO={File:'Arquivo',Edit:'Editar',Selecionar:'Seleção',Visualizar:'Ver',Visualização:'Ver',Exibir:'Ver',View:'Ver'};
let menusK='';
function menusP(){const c=$('#menus'),um=qual()==='largo'&&innerWidth<1000,k=um+'|'+!!S.docs;if(k===menusK)return;menusK=k;const m=J('menu','main_menu').filter(x=>x&&x.s).slice(0,7),nm=t=>CURTO[t]||t,de=t=>{const a=J('menu','main_menu'),k=a.findIndex(y=>y&&y.t===t);return podar(a[k].s,''+k)};
 const bt=(t,f)=>{const b=E('button','',esc(t));b.onclick=()=>desce(b,f());return b};
 if(um)c.replaceChildren(bt('Menus',()=>[...m.map(x=>({t:nm(x.t),s:de(x.t)})),{t:'Tela',s:MEUS()}]));else c.replaceChildren(...m.map(x=>bt(nm(x.t),()=>de(x.t))),bt('Tela',MEUS))}
function procura(){const tudo=[...podar(J('menu','main_menu')),{t:'Tela',s:MEUS().filter(x=>!x.sep)}];folha('Procurar comando',d=>{const w=E('div','busca'),q=E('input','bus');q.type='search';q.placeholder='Comando, filtro ou ajuste';q.setAttribute('aria-label','Procurar comando');w.append(q);d.append(w);const r=rol(d);const faz=()=>{const v=semAc(q.value.trim()),a=plano(tudo).filter(x=>semAc(x.t+' '+x.de).includes(v));r.replaceChildren(...(a.length?a.map(x=>li(x.t,x.de,()=>{fechaFolha(true);x.f()},{off:x.off,ck:x.ck})):[E('p','','Nenhum comando com esse nome.')]))};q.oninput=faz;faz()})}
function sobre(){folha('Sobre o Korite',d=>rol(d,E('p','','Korite é o editor de sprites do Kothyn. O motor dele é o LibreSprite 1.3, software livre sob a licença GPL versão 2, com modificações.'),E('p','','LibreSprite: feito por David Capello (2001 a 2016) e pelos colaboradores do LibreSprite (2016 a 2026). Vem sem garantia.'),E('p','','O código completo deste editor está em github.com/KrathK9722/kothyn, na pasta editor, sob a mesma licença.')))}
const lerTxt=p=>{try{return FS.readFile(p,{encoding:'utf8'})}catch(e){return ''}};
function arquivo(){const o=D[S.id]||{};folha(o.nome||'Desenho',d=>rol(d,E('p','',S.l+' x '+S.a+' pixels, '+S.quadros+(S.quadros>1?' quadros, ':' quadro, ')+S.camadas+(S.camadas>1?' camadas':' camada')),li('Guardar',o.novo?'Escolhe o nome, o formato e a pasta':'No mesmo arquivo',()=>{fechaFolha(true);guarda()},{i:'disco'}),li('Guardar como','Outro nome ou formato',()=>{fechaFolha(true);manda('SaveFileAs')},{i:'arq'}),li('Exportar','PNG, GIF, WebP e outros, com tamanho maior se quiser',()=>{fechaFolha(true);manda('SaveFileCopyAs')},{i:'seta'}),li('Exportar folha de sprites','Todos os quadros numa imagem só',()=>{fechaFolha(true);manda('ExportSpriteSheet')},{i:'grade'}),li('Propriedades','Tamanho, cores e quadros',()=>{fechaFolha(true);manda('SpriteProperties')},{i:'menu'}),li('Fechar','',()=>{fechaFolha(true);fechaAba(S.id)},{i:'fecha'})))}
/* ---------- camadas e quadros ---------- */
let tempoK='',MINI=new Map(),Q=null;
const faz=(q,a,b,t)=>{P('faz',q,a||0,b||0,t||'');[90,260].forEach(ms=>setTimeout(()=>{tempoK='';tempo();olha()},ms))};
function mini(c,i,f,h){const k=S.id+':'+h;let m=MINI.get(k);if(!m){const n=40,p=Module._ponte_mini(i,f,n,n);m=new ImageData(new Uint8ClampedArray(HEAPU8.slice(p,p+n*n*4)),n,n);MINI.set(k,m);if(MINI.size>900)MINI.delete(MINI.keys().next().value)}c.width=c.height=40;c.getContext('2d').putImageData(m,0,0)}
const VE=new IntersectionObserver(l=>l.forEach(x=>{if(x.isIntersecting){VE.unobserve(x.target);const c=x.target;try{mini(c,+c.dataset.i,+c.dataset.f,c.dataset.h)}catch(e){}}}),{rootMargin:'80px'});
function tempo(){if(!TEMPO||document.body.classList.contains('vazio')||!S.docs||LEVA)return;let s=UTF8ToString(P('quadros'));if(s===tempoK)return;tempoK=s;Q=JSON.parse(s);if(!Q)return;const t=$('#tempo');let g=$('.tgr',t),cb=$('.tcab',t);
 if(!g){cb=E('div','tcab');g=E('div','tgr');t.append(cb,g)}
 const bt=(i,n,fn,off)=>{const b=E('button','ib',ic(i));b.setAttribute('aria-label',n);b.onclick=()=>fn(b);b.disabled=!!off;return b};const f=Q.q_at,N=Q.ms.length;
 cb.replaceChildren(bt(Q.toca?'para':'toca',Q.toca?'Parar':'Tocar',()=>{manda('PlayAnimation');setTimeout(()=>{tempoK='';tempo()},120)},N<2),E('span','',(f+1)+' de '+N+', '+Q.ms[f]+' ms'),
  bt('soma','Adicionar',b=>desce(b,[{t:'Camada nova',i:'cam',f:()=>{manda('NewLayer');faz('nada')}},{t:'Quadro igual a este',i:'dupl',f:()=>{manda('NewFrame',{content:'frame'});faz('nada')}},{t:'Quadro vazio',i:'soma',f:()=>{manda('NewFrame',{content:'empty'});faz('nada')}},{t:'Etiqueta de animação',i:'etiq',f:()=>etiq()}])),
  bt('tempo','Este quadro',()=>quadroF(f)),bt('cam','Esta camada',()=>camadaF(Q.cam_at)),bt('cebola','Casca de cebola',()=>cebola(),N<2));
 const nl=lay().tempo.l==='b'||lay().tempo.l==='c'?'11.5rem':'9.5rem', sx=g.scrollLeft, sy=g.scrollTop;g.style.gridTemplateColumns=nl+' repeat('+N+',3rem)';const o=[E('div','tq0 tq')];
 for(let i=0;i<N;i++){const e=Q.et.find(x=>i>=x.a&&i<=x.z),b=E('button','tq'+(i===f?' at':''),(e?'<u style="background:'+e.cor+'"></u>':'')+(i+1));b.setAttribute('aria-label','Quadro '+(i+1)+(e?', '+e.n:''));b.onclick=()=>i===f?quadroF(i):faz('quadro',i);o.push(b)}
 for(let i=Q.cam.length-1;i>=0;i--){const c=Q.cam[i],r=E('div','tl'+(i===Q.cam_at?' at':''));r.dataset.i=i;const v=E('button','ib'+(c.v?'':' off'),ic(c.v?'olho':'cego')),k=E('button','ib'+(c.e?'':' off'),ic(c.e?'solta':'trava')),n=E('button','n',esc(c.n));v.setAttribute('aria-label',(c.v?'Esconder ':'Mostrar ')+c.n);k.setAttribute('aria-label',(c.e?'Trancar ':'Destrancar ')+c.n);v.onclick=()=>faz('ver',i,c.v?0:1);k.onclick=()=>faz('tranca',i,c.e?0:1);n.onclick=()=>i===Q.cam_at?camadaF(i):faz('camada',i);levaC(n,r,i);r.append(v,k,n);o.push(r);
  for(let j=0;j<N;j++){const h=c.c[j],b=E('button','tc'+(i===Q.cam_at&&j===f?' at':''));b.setAttribute('aria-label',c.n+', quadro '+(j+1)+(h?'':', vazio'));b.onclick=()=>{if(i===Q.cam_at&&j===f)return desce(b,[{t:'Limpar este quadro da camada',i:'lixo',off:!h,f:()=>faz('limpa',i,j)},{t:'Propriedades',i:'menu',off:!h,f:()=>manda('CelProperties')}]);P('faz','camada',i,0,'');faz('quadro',j)};if(h){const q=E('canvas');q.dataset.i=i;q.dataset.f=j;q.dataset.h=h;b.append(q);if(MINI.has(S.id+':'+h))mini(q,i,j,h);else VE.observe(q)}o.push(b)}}
 g.replaceChildren(...o);g.scrollLeft=sx;g.scrollTop=sy;const at=$('.tq.at',g);if(at&&faz.ult!==f+':'+S.id){faz.ult=f+':'+S.id;const x=at.offsetLeft,w=$('.tq0',g).offsetWidth;if(x-w<g.scrollLeft)g.scrollLeft=x-w;else if(x+at.offsetWidth>g.scrollLeft+g.clientWidth)g.scrollLeft=x+at.offsetWidth-g.clientWidth}}
/* segurar o nome da camada e arrastar muda a ordem */
let LEVA=null;
function levaC(n,r,i){let t,y0;n.addEventListener('pointerdown',e=>{y0=e.clientY;t=setTimeout(()=>{if(Q.cam[i].f)return dica('A camada de fundo fica embaixo');vibra();LEVA={i,para:i};r.classList.add('leva');try{n.setPointerCapture(e.pointerId)}catch(x){}},380)});
 n.addEventListener('pointermove',e=>{if(!LEVA){if(Math.abs(e.clientY-y0)>8)clearTimeout(t);return}const a=document.elementsFromPoint(e.clientX,e.clientY).map(x=>x.closest('.tl')).find(Boolean);document.querySelectorAll('.tl.alvo').forEach(x=>x.classList.remove('alvo'));if(a){a.classList.add('alvo');LEVA.para=+a.dataset.i}});
 n.addEventListener('touchmove',e=>{if(LEVA)e.preventDefault()},{passive:false});
 const fim=e=>{clearTimeout(t);if(!LEVA)return;const L=LEVA;LEVA=null;n.onclick=null;tempoK='';if(L.para!==L.i&&e.type!=='pointercancel')faz('leva',L.i,L.para);else tempo()};n.addEventListener('pointerup',fim);n.addEventListener('pointercancel',fim);n.oncontextmenu=e=>e.preventDefault()}
const MIST=['Normal','Multiplicar','Tela','Sobrepor','Escurecer','Clarear','Subexpor cor','Superexpor cor','Luz forte','Luz suave','Diferença','Exclusão','Matiz','Saturação','Cor','Luminosidade'];
function camadaF(i){const c=Q&&Q.cam[i];if(!c)return;folha(c.n,d=>{const n=E('input','bus');n.value=c.n;n.setAttribute('aria-label','Nome da camada');n.onchange=()=>{if(n.value.trim())faz('nome',i,0,n.value.trim())};const s=E('select','bus');s.setAttribute('aria-label','Mistura');s.append(...MIST.map((t,v)=>{const o=E('option','',t);o.value=v;o.selected=v===c.b;return o}));s.onchange=()=>faz('mistura',i,+s.value);
  const vai_=(f)=>{fechaFolha(true);P('faz','camada',i,0,'');f();faz('nada')};
  rol(d,E('h3','','Nome'),n,...(c.f?[]:[linhaF('Opacidade',c.o,0,255,v=>faz('opacidade',i,v)),E('h3','','Mistura com o que está embaixo'),s]),E('div','sep'),li('Duplicar','',()=>vai_(()=>manda('DuplicateLayer')),{i:'dupl'}),li('Juntar com a de baixo','',()=>vai_(()=>manda('MergeDownLayer')),{i:'cam',off:i===0}),li('Subir','',()=>{fechaFolha(true);faz('leva',i,i+1)},{i:'soma',off:c.f||i===Q.cam.length-1}),li('Descer','',()=>{fechaFolha(true);faz('leva',i,i-1)},{i:'menos',off:c.f||i===0||Q.cam[i-1].f}),li(c.f?'Virar camada comum':'Virar fundo','',()=>vai_(()=>manda(c.f?'LayerFromBackground':'BackgroundFromLayer')),{i:'quadrado',off:!c.f&&Q.cam.some(x=>x.f)}),li('Excluir a camada','Dá para desfazer',()=>{fechaFolha(true);faz('tira',i)},{i:'lixo',off:Q.cam.length<2}))})}
function quadroF(f){const N=Q.ms.length;folha('Quadro '+(f+1),d=>{const i=E('input','bus');i.inputMode='numeric';i.value=Q.ms[f];i.setAttribute('aria-label','Duração em milésimos');let ms=Q.ms[f];i.oninput=()=>{ms=+i.value||0};i.onchange=()=>{if(ms>0)faz('ms',f,ms)};
  const e=Q.et.filter(x=>f>=x.a&&f<=x.z);rol(d,E('h3','','Duração em milésimos de segundo'),i,li('Usar em todos os quadros','',()=>{if(ms>0){faz('msTodos',0,ms);fechaFolha()}},{i:'tempo',off:N<2}),E('div','sep'),li('Duplicar','',()=>{fechaFolha(true);manda('NewFrame',{content:'frame'});faz('nada')},{i:'dupl'}),li('Mover para a esquerda','',()=>{fechaFolha(true);faz('levaQ',f,f-1)},{i:'volta',off:!f}),li('Mover para a direita','',()=>{fechaFolha(true);faz('levaQ',f,f+1)},{i:'seta',off:f===N-1}),li('Excluir o quadro','Dá para desfazer',()=>{fechaFolha(true);faz('tiraQ',f)},{i:'lixo',off:N<2}),E('div','sep'),...e.map(x=>li('Etiqueta '+x.n,'Quadros '+(x.a+1)+' a '+(x.z+1),()=>etiq(x),{i:'etiq',sub:1})),li('Etiqueta nova','Dá nome a uma animação, como andar ou pular',()=>etiq(),{i:'soma'}))})}
function etiq(x){const N=Q.ms.length,f=Q.q_at;let a=x?x.a:f,z=x?x.z:Math.min(N-1,f+(N>1?1:0)),n=x?x.n:'',dr=x?x.d:0;folha(x?'Etiqueta '+x.n:'Etiqueta nova',d=>{const i=E('input','bus');i.value=n;i.placeholder='andar';i.setAttribute('aria-label','Nome da etiqueta');i.oninput=()=>n=i.value;const ok=E('button','bt p',x?'Pronto':'Criar');ok.onclick=()=>{fechaFolha(true);if(x){if(n.trim()&&n!==x.n)P('faz','tagNome',x.id,0,n.trim());P('faz','tagDir',x.id,dr,'');if(z>=x.a){P('faz','tagAte',x.id,z-0,'');P('faz','tagDe',x.id,a-0,'')}else{P('faz','tagDe',x.id,a-0,'');P('faz','tagAte',x.id,z-0,'')}faz('nada')}else faz('tagNova',a,z,n.trim()||'animação')};
  rol(d,E('h3','','Nome'),i,linhaR('Do quadro',a+1,1,N,v=>a=v-1),linhaR('Até o quadro',z+1,1,N,v=>z=v-1),...(x?[E('h3','','Direção'),escol([['Para a frente',0],['Para trás',1],['Vai e volta',2]],dr,v=>dr=v),li('Excluir a etiqueta','Os quadros continuam',()=>{fechaFolha(true);faz('tagTira',x.id)},{i:'lixo'})]:[]),ok)})}
/* ---------- cor ---------- */
const hsv=(h,s,v)=>{const f=n=>{const k=(n+h/60)%6;return Math.round(255*(v-v*s*Math.max(0,Math.min(k,4-k,1))))};return '#'+[f(5),f(3),f(1)].map(x=>x.toString(16).padStart(2,'0')).join('')};
const paraHsv=c=>{const [r,g,b]=[1,3,5].map(i=>parseInt(c.slice(i,i+2),16)/255),m=Math.max(r,g,b),d=m-Math.min(r,g,b);let h=0;if(d)h=m===r?((g-b)/d+6)%6:m===g?(b-r)/d+2:(r-g)/d+4;return [h*60,m?d/m:0,m]};
function cor(fundo){let [h,s,v]=paraHsv((fundo?S.corFundo:S.cor)||'#ffffff');folha(fundo?'Cor de fundo':'Cor principal',d=>{const q=E('div','sv','<i></i>'),u=E('div','hue','<i></i>'),x=E('div','hx','<span></span>'),i=E('input','bus');i.maxLength=7;i.setAttribute('aria-label','Código da cor');x.append(i);
  const pinta=(dig)=>{const c=hsv(h,s,v);q.style.background='linear-gradient(0deg,#000,transparent),linear-gradient(90deg,#fff,transparent),'+hsv(h,1,1);q.firstChild.style.cssText='left:'+s*100+'%;top:'+(1-v)*100+'%;background:'+c;u.firstChild.style.left=h/3.6+'%';u.firstChild.style.background=hsv(h,1,1);x.firstChild.style.background=c;if(!dig)i.value=c;P('cor',fundo,c)};
  const arr=(el,fn)=>{const m=e=>{const r=el.getBoundingClientRect();fn(Math.max(0,Math.min(1,(e.clientX-r.left)/r.width)),Math.max(0,Math.min(1,(e.clientY-r.top)/r.height)));pinta()};el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);m(e);el.onpointermove=m};el.onpointerup=el.onpointercancel=()=>el.onpointermove=null};
  arr(q,(a,b)=>{s=a;v=1-b});arr(u,a=>{h=Math.min(359.9,a*360)});i.oninput=()=>{let c=i.value.trim();if(c[0]!=='#')c='#'+c;if(/^#[0-9a-f]{6}$/i.test(c)){[h,s,v]=paraHsv(c);pinta(1)}};
  const b1=E('button','bt','Transparente');b1.onclick=()=>{P('cor',fundo,'');fechaFolha()};const b2=E('button','bt p','Pronto');b2.onclick=()=>fechaFolha();rol(d,q,u,x,b1,b2).classList.add('cr');pinta()})}
/* ---------- toque ---------- */
const palco=$('#palco'),cv=$('#canvas');let zoomTela=1;
const pos=e=>{const r=cv.getBoundingClientRect();return [Math.round((e.clientX-r.left)*Module.telaL/r.width),Math.round((e.clientY-r.top)*Module.telaA/r.height)]};
const vibra=()=>{try{navigator.vibrate&&navigator.vibrate(12)}catch(e){}};
const DEDOS=new Map();let G=null,ultT={t:0,x:0,y:0};
const ptr=(t,p,b,pr,cn)=>P('ponteiro',t,p[0],p[1],b,pr||1,cn?1:0,0);
cv.addEventListener('pointerdown',e=>{e.preventDefault();e.stopImmediatePropagation();if(falhou||!S)return;try{cv.setPointerCapture(e.pointerId)}catch(x){}fechaSolto();const p=pos(e);DEDOS.set(e.pointerId,{p,x:e.clientX,y:e.clientY});
 if(DEDOS.size===1&&MIRA&&P('onde',p[0],p[1])===1){G={id:e.pointerId,p,mira:1,dedos:1,t0:performance.now(),andou:0,onde:1};return}
 if(DEDOS.size===1){const onde=P('onde',p[0],p[1]),caneta=e.pointerType==='pen',rato=e.pointerType==='mouse';ptr(0,p,0,e.pressure,caneta);
  G={id:e.pointerId,p,x:e.clientX,y:e.clientY,t0:performance.now(),onde,caneta,b:e.button===2?2:1,baixo:false,dedos:1,ini:p};
  if(caneta||rato){ptr(1,p,G.b,e.pressure,caneta);G.baixo=true}
  else G.lg=setTimeout(()=>{if(!G||G.baixo||G.dedos>1)return;G.longo=true;vibra();if(onde===1){pegaCor(G.p)}else{ptr(1,G.p,2);ptr(2,G.p,2);setTimeout(olha,120)}},onde===1?520:480)}
 else if(G&&!G.caneta){clearTimeout(G.lg);G.dedos=Math.max(G.dedos,DEDOS.size);if(G.baixo&&!G.solto){G.solto=true;ptr(2,G.p,G.b);if(G.onde===1&&performance.now()-G.tb<260)manda('Undo')}const [a,b]=[...DEDOS.values()];G.mira=0;G.base={d:Math.hypot(a.x-b.x,a.y-b.y),z:(S.zoom||1000)/1000,mx:(a.p[0]+b.p[0])/2,my:(a.p[1]+b.p[1])/2};G.andou=0}},true);
cv.addEventListener('pointermove',e=>{e.preventDefault();e.stopImmediatePropagation();const D=DEDOS.get(e.pointerId);if(!D||!G)return;const p=pos(e);D.p=p;D.x=e.clientX;D.y=e.clientY;
 if(DEDOS.size===1&&G.dedos===1&&e.pointerId===G.id){if(G.longo)return;
  if(G.mira){const k=.75;moveMira((p[0]-G.p[0])*k,(p[1]-G.p[1])*k);G.p=p;G.andou+=1;return}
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
 if(g.mira){setTimeout(olha,60);return}
 if(g.longo||g.anda){setTimeout(olha,60);return}
 if(e.type==='pointercancel'){if(g.baixo){ptr(2,g.p,g.b);if(g.onde===1)manda('Undo')}return}
 if(!g.baixo)ptr(1,g.p,g.b,0,g.caneta);
 const dup=g.onde!==1&&performance.now()-ultT.t<330&&Math.hypot(e.clientX-ultT.x,e.clientY-ultT.y)<22;ptr(2,g.p,g.b,0,g.caneta);if(dup)ptr(3,g.p,1);ultT={t:dup?0:performance.now(),x:e.clientX,y:e.clientY};
 if(g.onde!==1)ptr(0,g.p,0);[50,160,400].forEach(t=>setTimeout(olha,t))}
cv.addEventListener('pointerup',solta,true);cv.addEventListener('pointercancel',solta,true);
['mousedown','mousemove','mouseup','touchstart','touchmove','touchend','touchcancel','contextmenu'].forEach(t=>palco.addEventListener(t,e=>{if(e.target!==cv)return;e.stopPropagation();e.stopImmediatePropagation();if(e.cancelable&&t!=='mousemove')e.preventDefault()},{capture:true,passive:false}));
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
async function guarda(){if(!S.docs)return false;const o=D[S.id];if(!o||!o.ref||o.novo){manda('SaveFileAs');return false}const b=$('#bg');b.disabled=true;let bom=false;try{await grava(o);o.conv='';dica('Guardado');bom=true}catch(e){if(e)dica(e.message||String(e),4200)}ult='';olha();return bom}
/* o motor escreve no disco da memória; daqui os bytes vão para o Kothyn, que guarda a versão anterior antes */
function pede(p,copia){return new Promise((ok,no)=>{const n=++nGrava;GRAVA[n]=r=>r?ok():no(Error('O editor não conseguiu escrever o arquivo.'));P('grava',p,copia?1:0,n)})}
const quando=p=>{try{return +FS.stat(p).mtime}catch(e){return 0}};
async function grava(o){try{FS.unlink(o.p)}catch(e){}await pede(o.p,false);if(!quando(o.p))throw Error('Nada foi guardado.');const r=await PAI.salva({ref:o.ref,nome:o.nome,bytes:FS.readFile(o.p)});if(r&&r.nome){o.nome=r.nome;o.ref=r.ref}P('limpo');guardaAjustes()}
const QUER=new Map(); /* caminhos que o próprio motor vai escrever */
async function vigia(){for(const [p,q] of QUER){const m=quando(p);if(!m||S.janela&&Date.now()-q.t<600)continue;QUER.delete(p);try{const o=D[q.doc]||{},r=await PAI.salva({ref:o.novo?'':o.ref,nome:q.nome,bytes:FS.readFile(p),copia:q.copia,onde:true});if(!q.copia){if(o.novo)PAI.rascunho(o.ref,null);D[q.doc]={ref:r.ref,nome:r.nome||q.nome,p};P('limpo')}dica('Guardado: '+(r&&r.nome||q.nome),3000)}catch(e){if(e)dica(e.message||String(e),4200)}ult='';olha()}for(const [p,q] of QUER)if(Date.now()-q.t>90000)QUER.delete(p)}
const TEMPL={Palette:1};
const TIT={'Save Copy As':'Exportar','Save As':'Guardar como','Save File':'Guardar','Open Sprite':'Abrir desenho','Open':'Abrir','Load Palette':'Abrir paleta','Save Palette':'Guardar paleta','Load .msk File':'Abrir seleção','Save .msk File':'Guardar seleção','Select JSON File':'Dados em JSON','Select Texture File':'Imagem da folha de sprites'};
async function escolheArquivo(tit,ini,exts,salvar,tam){const orig=tit;tit=TIT[tit]||tit;const lista=exts.split(/[,;]/).filter(Boolean);
 if(!salvar){const r=await PAI.escolhe(tit,exts);if(!r)return '';const p='/projeto/'+r.nome.replace(/[\/\\]/g,'_');let b=new Uint8Array(r.bytes);if(tipoDe(p)==='pixil'){b=await dePixil(b);const q=p.replace(/\.pixil$/i,'.aseprite');FS.writeFile(q,b);return '1|'+q}FS.writeFile(p,b);return '1|'+p}
 const o0=D[S.id],base=(o0&&/^Save/.test(orig)?o0.nome:ini.split('/').pop()||'desenho').replace(/\.[^.]*$/,'')||'desenho',jaE=tipoDe(ini);
 return new Promise(ok=>{let ext=lista.includes(jaE)?jaE:lista.includes('aseprite')?'aseprite':lista[0],esc_=1;folha(tit,d=>{const i=E('input','bus');i.value=base;i.setAttribute('aria-label','Nome do arquivo');const lab=E('p','','Formato'),g=E('div','gr'),r=rol(d);
   const NOMES={aseprite:'Aseprite, com camadas',ase:'Aseprite antigo',png:'PNG, imagem',gif:'GIF, animado',webp:'WebP',jpg:'JPG, sem transparência',bmp:'BMP',ico:'Ícone',tga:'TGA',pcx:'PCX',gpl:'Paleta GPL',pal:'Paleta PAL',json:'JSON'};
   const ord=['aseprite','png','gif','webp','ase','bmp','jpg','ico','tga','pcx'];const ls=[...ord.filter(x=>lista.includes(x)),...lista.filter(x=>!ord.includes(x)&&x!=='jpeg')];
   const bot=ls.map(x=>{const b=E('button','','<span>'+esc(NOMES[x]||x.toUpperCase())+'</span>');b.onclick=()=>{ext=x;ve()};b.dataset.x=x;return b});const ve=()=>bot.forEach(b=>b.setAttribute('aria-pressed',b.dataset.x===ext));g.append(...bot);ve();
   const nada=E('p','','');nada.style.margin='14px 0 8px';r.append(E('p','','Nome'),i,Object.assign(lab,{style:'margin:14px 0 8px'}),g);
   if(tam){nada.textContent='Tamanho';const t=E('div','gr');const v=[1,2,4,8].map(n=>{const b=E('button','',n+'x, '+S.l*n+' por '+S.a*n);b.onclick=()=>{esc_=n;w()};b.dataset.n=n;return b});const w=()=>v.forEach(b=>b.setAttribute('aria-pressed',+b.dataset.n===esc_));t.append(...v);w();r.append(nada,t)}
   const b=E('button','bt p','Continuar');b.onclick=()=>{const n=(i.value.trim().replace(/[\/\\:*?"<>|]/g,'_')||'desenho')+'.'+ext;const p='/saida/'+n;try{FS.unlink(p)}catch(e){}QUER.set(p,{doc:S.id,nome:n,copia:!!tam||!/ase|png|gif|bmp|jpg|webp|tga|pcx|ico/.test(ext)||!/^Save (As|File)$/.test(orig),t:Date.now()});FOLHA.fim=null;fechaFolha(true);ok(esc_+'|'+p)};r.append(b)});
  FOLHA.fim=()=>ok('')})}
/* ajustes e pincéis próprios */
function guardaAjustes(){try{P('config');const o={};const anda=(d,n)=>{if(n>5)return;for(const f of FS.readdir(d)){if(f[0]==='.'&&f!=='.config')continue;const p=d+'/'+f,s=FS.stat(p);if(FS.isDir(s.mode))anda(p,n+1);else if(s.size<200000&&!/\.log$/.test(f))o[p]=em64(FS.readFile(p))}};anda('/casa',0);PAI.guardaAjustes(JSON.stringify(o))}catch(e){}}
/* rascunho: uma cópia fora do projeto, a cada minuto com mudança */
const ultR={};
async function rascunho(){if(falhou||!S.docs||!S.mod||S.janela||G)return;const o=D[S.id],p='/saida/rascunho.aseprite';if(!o)return;try{await pede(p,true);const b=FS.readFile(p),h=b.length+':'+b.slice(-64).join();if(h!==ultR[o.ref]){ultR[o.ref]=h;PAI.rascunho(o.ref,b,o.nome)}}catch(e){}}
setInterval(()=>{if(!Module.dorme)rascunho()},45000);
setInterval(()=>{if(document.hidden||falhou||!FER.length||Module.dorme)return;if(!G)olha();vigia();cabe();const o=D[S.id];PAI.vivo(S.docs&&o?o.ref:'')},450);
/* janela do editor maior que a tela: abre espaço até caber, sem cortar */
function cabe(){let f=1;if(S.janela){const l=P('janela',0),a=P('janela',1);const w=palco.clientWidth*dpr(),h=palco.clientHeight*dpr();f=Math.min(2.6,Math.max(1,(l+4)/w,(a+4)/h));if(f<1.02)f=1}if(Math.abs(f-zoomTela)>.02&&(f>zoomTela||!S.janela)){zoomTela=f;mede()}if(S.janela&&!G)P('ajeita')}
function mede(){const w=palco.clientWidth,h=palco.clientHeight;if(!w||!h)return;Module.telaL=Math.round(w*dpr()*zoomTela);Module.telaA=Math.round(h*dpr()*zoomTela);if(Module.acorda)Module.acorda()}
new ResizeObserver(mede).observe(palco);mede();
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
