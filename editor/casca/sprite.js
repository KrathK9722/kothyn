'use strict';
/* Korite, o editor de sprites do Kothyn: a tela de toque. O motor é o LibreSprite 1.3 (GPL 2), compilado para rodar aqui dentro. */
const $=(s,p=document)=>p.querySelector(s), E=(t,c,h)=>{const e=document.createElement(t);if(c)e.className=c;if(h!=null)e.innerHTML=h;return e};
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const ic=PELE.ic;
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
  arrumaIni();PELE_OK.then(()=>LAY.hud&&pele()).then(()=>removeRunDependency('dados'))}).catch(e=>parou('Os arquivos do editor não carregaram.'))}],
 setStatus(){},monitorRunDependencies(){},
 onRuntimeInitialized(){anda(.7);setTimeout(()=>{try{Module._motor_main()}catch(e){if(e!=='unwind')parou(e)}espera()},30)},
 onAbort(x){parou(x)},
 escolheArquivo:(t,p,ex,salvar,tam)=>escolheArquivo(t,p,ex,salvar,tam),
 gravou(n,ok){const f=GRAVA[n];delete GRAVA[n];if(f)f(ok)}};
const INI='/casa/.config/libresprite/libresprite.ini', GRAVA={};let nGrava=0;
const HUD={p:1.78,m:2.15,g:2.5}, escalaBase=()=>Math.max(1,Math.round(dpr()*(HUD[LAY.hud]||HUD.p)));
const pele=()=>PELE.poe(escalaBase(),devicePixelRatio||1), PELE_OK=pele();
/* a escala das janelas do motor segue o tamanho dos botões */
function arrumaIni(){let t='';try{t=FS.readFile(INI,{encoding:'utf8'})}catch(e){}const poe=(s,k,x)=>{const r=new RegExp('(\\['+s+'\\][^\\[]*?\\n)'+k+' *=[^\\n]*');if(r.test(t))t=t.replace(r,'$1'+k+' = '+x);else if(t.includes('['+s+']'))t=t.replace('['+s+']\n','['+s+']\n'+k+' = '+x+'\n');else t+='\n['+s+']\n'+k+' = '+x+'\n'};poe('experimental','ui_scale',escalaBase());poe('general','show_scrollbars','false');poe('editor','show_scrollbars','false');poe('general','autoshow_timeline','false');FS.writeFile(INI,t)}
const de64=t=>Uint8Array.from(atob(t),c=>c.charCodeAt(0)), em64=u=>{let s='';for(let i=0;i<u.length;i+=32768)s+=String.fromCharCode.apply(null,u.subarray(i,i+32768));return btoa(s)};
function P(f,...a){if(f==='ferramenta'){DG.on=a[0]==='gradient';if(DG.on)a[0]='paint_bucket'}const u=[];const r=Module['_ponte_'+f](...a.map(x=>{if(typeof x!=='string')return x;const p=stringToNewUTF8(x);u.push(p);return p}));u.forEach(_free);return r}
const J=(f,...a)=>JSON.parse(UTF8ToString(P(f,...a)));
const manda=(c,p)=>{P('comando',c,p?Object.entries(p).map(x=>x.join('=')).join('\n'):'');olha()};
function parou(e){falhou=String(e&&e.message||e);console.warn('PAROU',falhou);capa('<h1>O editor parou</h1><p>O arquivo do projeto não foi alterado. '+(S.arquivo?'O último rascunho continua guardado.':'')+'</p><button class="b bt p" data-a="fecha">'+VOLTAK()+'</button>')}
/* ---------- telas da casca ---------- */
function capa(h){const c=$('#capa');c.innerHTML=h;c.classList.remove('vai');$$a(c)}
const $$a=c=>c.querySelectorAll('[data-a]').forEach(b=>b.onclick=()=>ACT[b.dataset.a](b));
function anda(v){const i=$('.barra i');if(i)i.style.transform='scaleX('+v+')'}
let tDica;function dica(t,ms){const d=$('#dica');d.textContent=t;d.classList.add('on');clearTimeout(tDica);tDica=setTimeout(()=>d.classList.remove('on'),ms||2200)}
let FOLHA=null;
function folha(tit,monta,volta){fechaFolha(true);const f=$('#folha'),d=E('div','in');d.setAttribute('role','dialog');d.setAttribute('aria-label',tit);
 const h=E('header',volta?'v':'',(volta?'<button class="ib" aria-label="Voltar">'+ic('volta')+'</button>':'')+'<h2>'+esc(tit)+'</h2><button class="ib" aria-label="Fechar">'+ic('window_close_button_normal')+'</button>');
 if(volta)h.firstChild.onclick=volta;h.lastChild.onclick=()=>fechaFolha();d.append(h);monta(d);tamJ(d);f.replaceChildren(d);f.hidden=false;f.onclick=e=>{if(e.target===f)fechaFolha()};FOLHA={fim:null};return d}
function fechaFolha(mudo){fechaS();const f=$('#folha');if(f.hidden)return;f.hidden=true;f.replaceChildren();const x=FOLHA;FOLHA=null;if(x&&x.fim)x.fim(null);if(!mudo)olha()}
const rol=(d,...x)=>{const r=E('div','rol');r.append(...x);d.append(r);return r};
/* o.lig: linha que liga e desliga, com a caixa marcada e o estado escrito */
const ligaL=(b,v)=>{b.setAttribute('role','checkbox');b.setAttribute('aria-checked',!!v);b.firstChild.innerHTML=ic(v?'cxl':'cxv');b.lastChild.textContent=v?'Ligado':'Desligado'};
function li(t,sub,fn,o={}){if(o.lig!=null){const b=E('button','li lg','<span class="vz"></span><span class="x">'+esc(t)+(sub?'<small>'+esc(sub)+'</small>':'')+'</span><em></em>');if(o.off)b.disabled=true;ligaL(b,o.lig);b.onclick=fn;return b}const b=E('button','li',(o.i?'<span class="vz">'+ic(o.i)+'</span>':'')+'<span class="x">'+esc(t)+(sub?'<small>'+esc(sub)+'</small>':'')+'</span>'+(o.ck?ic('certo'):o.sub?ic('seta'):''));if(o.off)b.disabled=true;if(o.ck)b.setAttribute('aria-checked','true');b.onclick=fn;return b}
/* ---------- começo e desenhos abertos ---------- */
capa('<h1>Korite</h1><div class="barra"><i></i></div><p>Preparando as ferramentas</p>');document.body.classList.add('vazio');anda(.2);
function espera(){if(falhou)return;if(!Module._ponte_pronto||!P('pronto'))return setTimeout(espera,60);anda(1);FER=J('ferramentas');{const g=FER.find(g=>g.f.some(t=>t.id==='paint_bucket'));if(g)g.f.push({id:'gradient',t:'Degradê'})}monta();P('paineis',PAINEIS);comeca()}
const LE='ase,aseprite,pixil,png,gif,bmp,jpg,jpeg,webp,tga,pcx,ico,fli,flc,qoi,anim', dorme=ms=>new Promise(r=>setTimeout(r,ms));
async function comeca(){let a=null;try{a=await PAI.inicial()}catch(e){return naoAbriu(e)}if(!a||!a.bytes)inicio();ABRE(a)}
const naoAbriu=e=>{ESPERA_=false;if(S.docs)return dica(e.message||String(e),4500);capa('<h1>Não abriu</h1><p>'+esc(e.message||e)+'</p><button class="b bt p" data-a="fecha">Voltar</button>')};
function inicio(){document.body.classList.add('vazio');capa('<h1>Korite</h1><p>Comece um desenho novo ou abra um que já existe.</p><button class="b bt p" data-a="novo">Desenho novo</button><button class="b bt" data-a="abrir">Abrir arquivo</button><button class="b bt" data-a="fecha">'+VOLTAK()+'</button>')}
const ACT={fecha(){sair()},novo(){novoD()},async abrir(){try{const r=await PAI.escolhe('Abrir desenho',LE);if(r&&!TEM(r.ref))await poe(r)}catch(e){naoAbriu(e)}},importa(){importaF()},cores(){inicio();corTudoF(PAI.dirU&&PAI.dirU())}};
/* chamadas do Kothyn */
window.MORTO=()=>!!falhou;
window.TEM=ref=>{const i=Object.keys(D).find(k=>D[k].ref===ref);if(!i)return false;vai(+i);return true};
window.ABRE=a=>{if(falhou||!FER.length)return;if(a&&a.bytes)poe(a);else if(a&&ACT[a.faz])ACT[a.faz]();else if(!S.docs)inicio()};
window.DORME=async v=>{if(v){fechaFolha(true);fechaSolto();await rascunho();await gravaG();await gravaS();await gravaR();guardaAjustes();Module.dorme=true}else{Module.dorme=false;if(Module.acorda)Module.acorda();mede();ult='';olha()}};
let nDoc=0;
async function espDoc(antes,ms){ESPERA_=true;for(let i=0;i<ms/50;i++){await dorme(50);S=J('estado');if(S.docs>antes||S.id&&!D[S.id])return true}return false}
async function poe(a){try{let nome=a.nome.replace(/[\/\\]/g,'_'),b=new Uint8Array(a.bytes),ext=tipoDe(nome),conv='';
  if(ext==='pixil'){b=await dePixil(b);conv=nome.replace(/\.pixil$/i,'.aseprite');nome=conv}
  const p='/projeto/'+(++nDoc)+'/'+nome, antes=S.docs||0;FS.mkdirTree('/projeto/'+nDoc);FS.writeFile(p,b);P('abre',p);
  if(!await espDoc(antes,12000)){if(S.janela)await espDoc(antes,1e6);else throw Error('Este arquivo não pôde ser lido. Ele pode estar incompleto ou em um formato diferente do nome.')}
  D[S.id]={ref:a.ref||novaRef(),nome,p,conv,novo:!a.ref||!!a.novo,rasc:!!(a.rascunho||a.ref&&a.novo)};chega();
  if(conv)setTimeout(()=>dica('Aberto a partir do .pixil. Ao guardar, vira '+conv+'.',5000),700);if(a.rascunho)dica('Rascunho recuperado',3000);return true
 }catch(e){naoAbriu(e)}}
/* tem algo que ainda não foi para o arquivo; um rascunho reaberto conta, mesmo sem mudança nova */
const falta=x=>!!(x.mod||(D[x.id]||{}).rasc);
const VOLTAK=()=>PAI.saida?PAI.saida.replace('Só ir','Voltar'):'Voltar para o Kothyn';
const novaRef=()=>'Korite-rascunho-'+Date.now()+'.aseprite';
function chega(){ESPERA_=false;document.body.classList.remove('vazio');$('#capa').classList.add('vai');ult='';olha();if(TEMPO===null)TEMPO=LAY.tl!==0;tela();setTimeout(()=>{encaixa();olha()},180)}
function vai(id){if(S.id===id)return;P('vai',id);setTimeout(()=>{ult='';olha();if(CAM[id])CAM[id].sujo=1;camera()},140)}
function fechaAba(id){const x=J('docs').find(x=>x.id===id);if(!x)return;const o=D[id]||{};
 const tira=()=>{PAI.rascunho(o.ref,null);delete D[id];P('fecha',id);setTimeout(()=>{ult='';olha();if(!S.docs){inicio();PAI.fecha()}},220)};
 if(!falta(x))return tira();if(S.id!==id)vai(id);
 folha('Fechar '+(o.nome||'este desenho')+'?',d=>{const a=E('button','b bt p','Guardar e fechar'),b=E('button','b bt','Fechar sem guardar'),c=E('button','b bt','Continuar aberto');a.onclick=async()=>{fechaFolha(true);if(await guardaEsp())tira()};b.onclick=()=>{fechaFolha(true);tira()};c.onclick=()=>fechaFolha();rol(d,E('p','','Há mudanças que ainda não foram para o arquivo.'),a,b,c)})}
function novoD(){let w=32,h=32,bg=0,md=0;folha('Desenho novo',d=>{const t=E('div','gr t4'),l=E('div','dup'),iw=E('input','bus'),ih=E('input','bus');[iw,ih].forEach(i=>{i.inputMode='numeric';i.maxLength=4});
  const ve=()=>{iw.value=w;ih.value=h;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};
  t.append(...[8,16,32,48,64,96,128,256].map(n=>{const b=E('button','b',n+' x '+n);b.dataset.n=n;b.onclick=()=>{w=h=n;ve()};return b}));
  iw.oninput=()=>{w=+iw.value||0;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};ih.oninput=()=>{h=+ih.value||0;[...t.children].forEach(b=>b.setAttribute('aria-pressed',w===h&&+b.dataset.n===w))};
  const lw=E('label','','Largura'),lh=E('label','','Altura');lw.append(iw);lh.append(ih);l.append(lw,lh);
  const esc1=(ops,at,fn)=>{const g=E('div','gr t3 flx');g.append(...ops.map((o,i)=>{const b=E('button','b',o);b.setAttribute('aria-pressed',i===at);b.onclick=()=>{fn(i);[...g.children].forEach(x=>x.setAttribute('aria-pressed',x===b))};return b}));return g};
  const ok=E('button','b bt p','Criar');ok.onclick=async()=>{if(!(w>0&&h>0&&w<=4096&&h<=4096))return dica('Use de 1 a 4096 pixels');fechaFolha(true);const antes=S.docs||0;manda('NewFile',{width:w,height:h,mode:md,bg});if(await espDoc(antes,6000)){D[S.id]={ref:novaRef(),nome:'Sem nome '+(++nDoc),p:'',novo:true};chega()}};
  rol(d,t,E('h3','','Outro tamanho'),l,E('h3','','Fundo'),esc1(['Transparente','Branco','Preto'],0,i=>bg=i),E('h3','','Cores'),esc1(['RGB','Cinza','Paleta'],0,i=>md=i),ok);ve()})}
/* voltar para o Kothyn sem fechar nada: os desenhos seguem abertos nas abas */
function deixa(){PAI.fecha()}
/* sair do Korite: pergunta antes, porque os desenhos fecham */
function sair(){if(!S.docs)return deixa();const l=J('docs'),m=l.filter(falta),n=m.length;folha('Sair do Korite?',d=>{const bt=(t,f,p)=>{const b=E('button','b bt'+(p?' p':''),t);b.onclick=f;return b},fecha=async()=>{for(const x of J('docs')){const o=D[x.id]||{};PAI.rascunho(o.ref,null);delete D[x.id];P('fecha',x.id);await dorme(160)}ult='';olha();if(!S.docs)inicio();PAI.fecha()};
  rol(d,E('p','',n?(n===1?'Um desenho tem mudanças que ainda não foram para o arquivo'+(D[m[0].id]?': '+esc(D[m[0].id].nome):'')+'.':n+' desenhos têm mudanças que ainda não foram para o arquivo.'):l.length===1?'O desenho já está guardado.':'Os '+l.length+' desenhos já estão guardados.'),
   ...(n?[bt('Guardar e sair',async()=>{fechaFolha(true);for(const x of m){if(S.id!==x.id){vai(x.id);for(let i=0;i<30&&S.id!==x.id;i++){await dorme(80);olha()}}if(!await guardaEsp())return dica('O Korite continua aberto, porque um desenho não foi guardado.',3500)}fecha()},1),bt('Sair sem guardar',()=>{fechaFolha(true);fecha()})]:[bt('Sair',()=>{fechaFolha(true);fecha()},1)]),
   bt('Continuar desenhando',()=>fechaFolha()),li(PAI.saida||'Só ir para o Kothyn','Os desenhos continuam abertos',()=>{fechaFolha(true);deixa()},{i:'casa'}))})}
window.SAIR=()=>{ult='';olha();if(!FOLHA)sair()};
/* guarda o desenho da frente e espera, inclusive quando ainda falta escolher o nome */
async function guardaEsp(){const id=S.id,o=D[id];if(!o)return false;if(!o.novo)return guarda();guarda();for(let q=0;q<12;){await dorme(300);if(D[id]&&!D[id].novo)return true;q=QUER.size||SALVA_||S.janela||FOLHA?0:q+1}return false}
let SALVA_=0;
window.VOLTA=()=>{if(SOB)return fechaS();if(LQ&&!FOLHA&&$('#solto').hidden)return lqFim(false);if(FT&&!FOLHA&&$('#solto').hidden)return fatias(false);if(!$('#arr').hidden)return arruma(false);if(!$('#solto').hidden)return fechaSolto();if(FOLHA){fechaFolha();return}if(FOCO)return foco(false);if(S.janela){P('tecla',P('codigo',2),27,0);setTimeout(olha,120);return}if(P('fecha_solta'))return;sair()};
/* ---------- a tela: lugar e tamanho de cada painel ---------- */
const NOMES={ferr:'Ferramentas',cores:'Cores',op:'Opções',tempo:'Linha do tempo'}, IDP={ferr:'#ferr',cores:'#cores',op:'#opcoes',tempo:'#tempo'}, AREA={ferr:'fer',cores:'cor',op:'op',tempo:'tem'};
const PADRAO={alto:{ferr:{l:'b',n:1},cores:{l:'b',n:2},op:{l:'b',n:1},tempo:{l:'b',n:28}},largo:{ferr:{l:'e',n:2},cores:{l:'d',n:3},op:{l:'b',n:1},tempo:{l:'d',n:34}},tab:{ferr:{l:'e',n:1},cores:{l:'d',n:4},op:{l:'c',n:1},tempo:{l:'b',n:26}}};
/* a linha do tempo é a clássica, desenhada pelo motor; a de toque, com miniaturas, é uma escolha do menu Tela */
const CL=()=>LAY.tt!=='t';
function rcP(p){const r=$(IDP[p]).getBoundingClientRect();if(p!=='tempo'||!CL())return r;const a=J('areas')[1],o=palco.getBoundingClientRect(),k=palco.clientWidth/Module.telaL;return a?new DOMRect(o.left+a[0]*k,o.top+a[1]*k,a[2]*k,a[3]*k):r}
const PODE={ferr:'bed',cores:'bed',op:'bc',tempo:'bedc'}, MAX={ferr:3,cores:6,op:2,tempo:65};
const qual=()=>innerWidth>=700&&innerHeight>=561?'tab':innerWidth>innerHeight?'largo':'alto';
function lay(){const k=qual(),b=PADRAO[k],s=LAY[k]||{},o={};for(const p in b){const x=s[p]||{};o[p]={l:PODE[p].includes(x.l)||x.l==='x'&&p!=='ferr'?x.l:b[p].l,n:x.n>0?Math.min(MAX[p],x.n):b[p].n}}return o}
function poeLay(p,o){const k=qual();LAY[k]=LAY[k]||{};LAY[k][p]=Object.assign({},lay()[p],o);tela();guardaLay()}
let tLay;function guardaLay(){clearTimeout(tLay);tLay=setTimeout(()=>{try{FS.writeFile(TELA,JSON.stringify(LAY));guardaAjustes()}catch(e){}},700)}
let telaK='';
function tela(){const T=lay(),k=qual(),vz=document.body.classList.contains('vazio')||FOCO, tem=p=>!vz&&T[p].l!=='x'&&(p!=='tempo'||TEMPO&&!CL());
 document.body.classList.toggle('largo',k!=='alto');
 const rem=parseFloat(getComputedStyle(document.documentElement).fontSize), ord=['ferr','cores','op','tempo'].filter(tem), L=l=>ord.filter(p=>T[p].l===l);
 const e=L('e'),d=L('d').reverse(),c=L('c'),b=L('b').reverse(), ar=(p,x)=>p==='tempo'&&x!=='palco'?x:AREA[p], lin=x=>'"'+[...e.map(p=>ar(p,x)),x,...d.map(p=>ar(p,x))].join(' ')+'"';
 const cols=e.length+d.length+1, inf=!vz&&LAY.info!==0,rows=[...c.map(p=>AREA[p]),'palco',...b.map(p=>AREA[p])];$('#info').hidden=!inf;
 document.body.style.gridTemplateAreas=['"'+Array(cols).fill('topo').join(' ')+'"',...rows.map(lin),...(inf?['"'+Array(cols).fill('info').join(' ')+'"']:[])].join(' ');
 document.body.style.gridTemplateColumns=[...e.map(()=>'auto'),'minmax(0,1fr)',...d.map(()=>'auto')].join(' ');
 document.body.style.gridTemplateRows=['auto',...rows.map(r=>r==='palco'?'minmax(0,1fr)':'auto'),...(inf?['auto']:[])].join(' ');
 for(const p in IDP){const q=$(IDP[p]),{l,n}=T[p],v=l==='e'||l==='d';q.hidden=!tem(p);q.classList.toggle('v',v);q.classList.toggle('esq',l==='e');q.classList.toggle('dir',l==='d');q.classList.toggle('bai',l==='b');q.classList.toggle('cim',l==='c');q.style.width=q.style.height='';
  if(p==='ferr'){const N=FER.length||11;if(v){q.style.width=(3.1*n+1.3)*rem+'px';q.style.gridTemplateColumns='repeat('+n+',1fr)';q.style.gridTemplateRows='repeat('+Math.ceil(N/n)+',minmax(30px,'+3.2*rem+'px))'}else{q.style.gridTemplateRows='';q.style.gridTemplateColumns='repeat('+Math.ceil(N/n)+',minmax(0,1fr))'}}
  if(p==='cores'){const bl=B&&BL.on,u0=(n>1||v?1.85:2.4)*rem,nb=bl?Math.max(1,Math.floor(n/2)):n,u=bl&&!v?Math.min(4.2*rem,n*u0/nb):u0,pl=$('#pal');if(pl){if(v){q.style.width=Math.max(4.2*rem,n*(u+3)+10+.8*rem)+'px';pl.style.gridTemplateColumns='repeat('+(bl?n>3?3:n>2?2:1:n)+',minmax(0,1fr))';pl.style.gridTemplateRows=pl.style.gridAutoFlow=pl.style.maxHeight='';pl.style.gridAutoColumns=''}else{pl.style.gridTemplateColumns='';pl.style.gridTemplateRows='repeat('+nb+','+u+'px)';pl.style.gridAutoFlow='column';pl.style.gridAutoColumns=u+'px'}}}
  if(p==='op')q.style.maxHeight='';
  if(p==='tempo'){if(v)q.style.width=Math.round(innerWidth*n/100)+'px';else q.style.height=Math.round(innerHeight*n/100)+'px'}}
 const ac=$('#acoes');if(ac){const dentro=T.cores.l==='b'&&tem('cores')?$('#cores'):$('#topo');if(ac.parentNode!==dentro){if(dentro.id==='topo')dentro.insertBefore(ac,$('#bg'));else dentro.append(ac)}}
 const bc=$('#bc');if(bc)bc.setAttribute('aria-pressed',!!TEMPO&&T.tempo.l!=='x');
 classica();
 const kk=JSON.stringify([T,TEMPO,k,vz,LAY.tt]);if(kk!==telaK){telaK=kk;tempoK='';tempo();pega();if(S.docs)menusP()}}
let claK='';
function classica(){if(!Module._ponte_paineis||!FER.length)return;const T=lay().tempo,on=!!TEMPO&&CL()&&!FOCO&&T.l!=='x'&&!document.body.classList.contains('vazio');if(!!(PAINEIS&64)!==on){PAINEIS^=64;P('paineis',PAINEIS);claK=''}
 const v=T.l==='e'||T.l==='d',pc=Math.min(80,v?T.n*innerWidth/Math.max(1,palco.clientWidth):T.n*innerHeight/Math.max(1,palco.clientHeight)),kk=on?T.l+pc.toFixed(1):'';if(kk!==claK){claK=kk;if(on)P('tempo',{b:0,d:1,e:2,c:3}[T.l],pc)}setTimeout(pegaT,60);setTimeout(pegaT,320)}
/* a alça da linha do tempo clássica acompanha a divisa */
function pegaT(){let a=$('#pegat');const on=PAINEIS&64&&!S.janela;if(!a){a=E('div','puxa');a.id='pegat';palco.append(a);puxa(a,'tempo')}a.hidden=!on;if($('#novac'))$('#novac').hidden=!on||!S.docs;if(!on)return;const l=lay().tempo.l,r=rcP('tempo'),o=palco.getBoundingClientRect(),v=l==='e'||l==='d';if(!$('#novac')){const b=E('button','b',ic('soma')+'<span>Nova</span>');b.id='novac';b.setAttribute('aria-label','Nova camada, pasta ou quadro');b.onclick=()=>desce(b,adiciona());palco.append(b)}
 const nv=$('#novac'),U=parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--u'))||1;nv.style.cssText='right:'+(o.right-r.right+U*2)+'px;top:'+(r.top-o.top+U*1)+'px;height:'+U*13+'px';{const w=S.previaR,k=palco.clientWidth/Module.telaL,a=nv.getBoundingClientRect(),x=a.left-o.left,y=a.top-o.top;nv.style.visibility=w&&w[0]*k<x+a.width&&(w[0]+w[2])*k>x&&w[1]*k<y+a.height&&(w[1]+w[3])*k>y?'hidden':''}
 a.className='puxa '+(v?'w':'h');a.style.left=(v?(l==='e'?r.right:r.left)-o.left:r.left-o.left+r.width/2)+'px';a.style.top=(v?r.top-o.top+r.height/2:(l==='c'?r.bottom:r.top)-o.top)+'px'}
addEventListener('resize',()=>{fechaSolto();refaz_();if(!$('#arr').hidden)arruma(false);tela();setTimeout(()=>{if(S.docs)camera()},260)});
/* a alça de Camadas e quadros fica sempre à mão */
function pega(){for(const p of['tempo','ferr','cores']){const q=$(IDP[p]),l=lay()[p].l;let a=q.querySelector(':scope>.puxa');if(!a){a=E('div','puxa');q.append(a);puxa(a,p)}a.className='puxa '+(l==='b'?'h t':l==='c'?'h b':l==='e'?'w e':'w d')}}
function puxa(a,p,fim){a.onpointerdown=e=>{e.preventDefault();e.stopPropagation();a.setPointerCapture(e.pointerId);const T=lay()[p],l=T.l,v=l==='e'||l==='d',r=rcP(p),ini=v?r.width:r.height,x0=e.clientX,y0=e.clientY,rem=parseFloat(getComputedStyle(document.documentElement).fontSize);let ult_=T.n;
  a.onpointermove=m=>{const dd=l==='b'?y0-m.clientY:l==='c'?m.clientY-y0:l==='e'?m.clientX-x0:x0-m.clientX,t=ini+dd;let n;if(p==='tempo')n=Math.max(v?22:14,Math.min(65,Math.round(t/(v?innerWidth:innerHeight)*100)));else{const u=p==='ferr'?(v?3.1*rem:3.1*rem):p==='cores'?1.9*rem+3:3.1*rem;n=Math.max(1,Math.min(MAX[p],Math.round((t-8)/u)))}if(n!==ult_){ult_=n;poeLay(p,{n});if(fim)fim()}};
  a.onpointerup=a.onpointercancel=()=>{a.onpointermove=null;setTimeout(()=>S.docs&&camera(),120)}}}
/* arrumar: cada painel vira uma peça que muda de lado e de tamanho */
function arruma(on){const a=$('#arr');if(!on){a.hidden=true;a.replaceChildren();setTimeout(()=>S.docs&&camera(),150);return}fechaFolha(true);fechaSolto();a.hidden=false;
 const des=()=>{a.replaceChildren();const T=lay(),pr=palco.getBoundingClientRect();
  const m=E('div','meio','<p>Arraste para mudar de lado. Puxe a borda para o tamanho.</p>'),bs=E('div'),bt=(t,c,f)=>{const b=E('button','b '+c,t);b.onclick=f;bs.append(b)};
  bt('Pronto','p',()=>arruma(false));bt('Voltar ao padrão','',()=>{delete LAY[qual()];tela();guardaLay();des()});bt('Inverter lados','',()=>{for(const p in T){const l=T[p].l;if(l==='e'||l==='d')poeLay(p,{l:l==='e'?'d':'e'})}des()});
  for(const p in T)if(T[p].l==='x')bt('Mostrar '+NOMES[p].toLowerCase(),'',()=>{poeLay(p,{l:PADRAO[qual()][p].l});des()});
  m.append(bs);m.style.cssText='left:'+pr.left+'px;top:'+pr.top+'px;width:'+pr.width+'px;height:'+pr.height+'px';a.append(m);
  for(const p in T){if(T[p].l==='x'||p==='tempo'&&!TEMPO)continue;const r=rcP(p),l=T[p].l,v=l==='e'||l==='d',n=E('div','pn'+(r.width<120?' em':''),'<span>'+NOMES[p]+'</span>');n.style.cssText='left:'+r.left+'px;top:'+r.top+'px;width:'+r.width+'px;height:'+r.height+'px';
   if(p!=='ferr'){const x=E('button','b',ic('cego'));x.setAttribute('aria-label','Esconder '+NOMES[p]);x.onpointerdown=e=>e.stopPropagation();x.onclick=()=>{poeLay(p,{l:'x'});des()};n.append(x)}
   const h=E('div','alca '+(v?'w':'h'));h.style[l==='b'?'top':l==='c'?'bottom':l==='e'?'right':'left']='-17px';n.append(h);puxa(h,p,()=>{const r=rcP(p);n.style.left=r.left+'px';n.style.top=r.top+'px';n.style.width=r.width+'px';n.style.height=r.height+'px'});h.addEventListener('pointerup',()=>setTimeout(des,30));
   n.onpointerdown=e=>{if(e.target===h)return;e.preventDefault();n.setPointerCapture(e.pointerId);const x0=e.clientX,y0=e.clientY;let z=null,lado='';
    n.onpointermove=q=>{const dx=q.clientX-x0,dy=q.clientY-y0;if(Math.hypot(dx,dy)<8&&!z)return;n.classList.add('leva');n.style.transform='translate('+dx+'px,'+dy+'px)';const t=$('#topo').getBoundingClientRect().bottom,H=innerHeight-t,fx=q.clientX/innerWidth,fy=(q.clientY-t)/H,op={e:fx,d:1-fx,c:fy,b:1-fy};lado=[...PODE[p]].reduce((s,i)=>op[i]<op[s]?i:s);if(!z){z=E('div','zona');a.append(z)}const g=64;z.style.cssText=lado==='e'?'left:4px;top:'+(t+4)+'px;width:'+g+'px;height:'+(H-8)+'px':lado==='d'?'right:4px;top:'+(t+4)+'px;width:'+g+'px;height:'+(H-8)+'px':'left:4px;right:4px;height:'+g+'px;'+(lado==='c'?'top:'+(t+4)+'px':'bottom:4px')};
    n.onpointerup=n.onpointercancel=()=>{n.onpointermove=null;if(z&&lado&&lado!==l){const v2=lado==='e'||lado==='d',o={l:lado};if(v2!==v)o.n=p==='tempo'?(v2?36:32):p==='cores'?(v2?3:2):p==='ferr'?(v2&&innerHeight<560?2:1):1;poeLay(p,o)}des()}};
   a.append(n)}};des()}
function foco(v){FOCO=v;document.body.classList.toggle('foco',v);$('#mostra').hidden=!v;tela();setTimeout(()=>camera(),200);if(v)dica('Dois dedos desfazem. O botão do canto traz tudo de volta.',3200)}
/* ---------- barras ---------- */
const G2=[['Desfazer','desf','bd'],['Refazer','refaz','br'],['Linha do tempo','cam','bc']];
function monta(){
 $('#topo').innerHTML='<button class="ib" id="bv" aria-label="Início do Korite">'+ic('casa')+'</button><div id="menus" role="menubar"></div><div id="abas" role="tablist"></div><button class="ib" id="bn" aria-label="Desenho novo ou abrir">'+ic('soma')+'</button><div id="acoes">'+G2.map(x=>'<button class="ib" id="'+x[2]+'" aria-label="'+x[0]+'">'+ic(x[1])+'</button>').join('')+'</div><button class="ib guarda" id="bg" aria-label="Guardar">'+ic('disco')+'</button>';
 $('#bv').onclick=deixa;$('#bd').onclick=()=>manda('Undo');$('#br').onclick=()=>manda('Redo');$('#bg').onclick=()=>guarda();$('#bc').onclick=()=>mostraTempo();
 $('#bn').onclick=e=>desce($('#bn'),[{t:'Desenho novo',i:'soma',f:()=>novoD()},{t:'Abrir arquivo',i:'arq',f:()=>ACT.abrir()},{t:'Importar folha de sprites',i:'grade',f:()=>ACT.importa()}]);
 $('#mostra').className=$('#risca').className='b';$('#mostra').innerHTML=ic('arruma');$('#mostra').onclick=()=>foco(false);
 $('#ferr').replaceChildren(...FER.map(g=>{const b=E('button',g.f.length>1?'mais':'');b.onclick=()=>{if(b.getAttribute('aria-pressed')==='true'&&g.f.length>1)grupo(g);else{P('ferramenta',USO[g.g]||g.f[0].id);olha();setTimeout(olha,70)}};b.oncontextmenu=e=>{e.preventDefault();if(g.f.length>1)grupo(g)};b.dataset.g=g.g;return b}));
 $('#cores').innerHTML='<button id="bat" aria-label="Bloco escolhido"></button><div class="duas"><button class="f" aria-label="Cor principal"></button><button class="b" aria-label="Cor de fundo"></button></div><button class="ib" id="tc" aria-label="Trocar as duas cores">'+ic('troca')+'</button><div id="pal"></div>';
 $('#bat').onclick=()=>conjF();$('.duas .f').onclick=()=>cor(0);$('.duas .b').onclick=()=>cor(1);$('#tc').onclick=()=>manda('SwitchColors');
 const rz=$('#risca');rz.innerHTML=ic('pencil');rz.onpointerdown=e=>{e.preventDefault();rz.setPointerCapture(e.pointerId);if(MIRA){ptr(0,[MIRA.x|0,MIRA.y|0],0);ptr(1,[MIRA.x|0,MIRA.y|0],1);MIRA.b=1;rz.setAttribute('aria-pressed','true')}};rz.onpointerup=rz.onpointercancel=()=>{if(MIRA&&MIRA.b){ptr(2,[MIRA.x|0,MIRA.y|0],1);MIRA.b=0;rz.removeAttribute('aria-pressed');setTimeout(olha,80)}};
 tela();olha()}
function mostraTempo(){LAY.tl=TEMPO&&lay().tempo.l!=='x'?0:1;guardaLay();if(lay().tempo.l==='x'){TEMPO=true;poeLay('tempo',{l:PADRAO[qual()].tempo.l})}else TEMPO=!TEMPO;tela();setTimeout(()=>camera(),180)}
/* cursor de precisão: o dedo empurra o cursor de longe, e o botão desenha */
function mira(v){if(v){MIRA={x:Module.telaL/2,y:Module.telaA/2,b:0};moveMira(0,0);dica('Arraste para mover o cursor. Segure o lápis do canto para riscar.',4200)}else MIRA=null;$('#mira').hidden=$('#risca').hidden=!v}
function moveMira(dx,dy){if(!MIRA)return;MIRA.x=Math.max(0,Math.min(Module.telaL-1,MIRA.x+dx));MIRA.y=Math.max(0,Math.min(Module.telaA-1,MIRA.y+dy));ptr(0,[Math.round(MIRA.x),Math.round(MIRA.y)],0);const m=$('#mira');m.style.left=MIRA.x*palco.clientWidth/Module.telaL+'px';m.style.top=MIRA.y*palco.clientHeight/Module.telaA+'px'}
const USO={};
const LIMPA=t=>t.replace(/^Ferramenta (de |do |da )?/i,'').replace(/ Tool$/,'').replace(/^./,c=>c.toUpperCase());
function grupo(g){const b=[...document.querySelectorAll('#ferr button')].find(b=>b.dataset.g===g.g);desce(b,g.f.map(t=>({t:LIMPA(TXT(t.t)),i:t.id,ck:S.ferramenta===t.id,f:()=>{P('ferramenta',t.id);setTimeout(olha,60)}})))}
const PT={'Selection Tools':'Seleção','Pencil Tool':'Lápis','Spray Tool':'Spray','Eraser Tool':'Borracha','Eyedropper Tool':'Conta-gotas','Zoom Tool':'Lupa','Hand Tool':'Mão','Move Tool':'Mover','Slice Tool':'Fatia','Paint Bucket Tool':'Balde','Gradient Tool':'Degradê','Line Tool':'Linha','Curve Tool':'Curva','Rectangle Tool':'Retângulo','Filled Rectangle Tool':'Retângulo cheio','Ellipse Tool':'Elipse','Filled Ellipse Tool':'Elipse cheia','Contour Tool':'Contorno','Polygon Tool':'Polígono','Blur Tool':'Desfoque','Jumble Tool':'Embaralhar','Rectangular Marquee Tool':'Seleção em retângulo','Elliptical Marquee Tool':'Seleção em elipse','Lasso Tool':'Laço','Polygonal Lasso Tool':'Laço de pontos','Magic Wand Tool':'Varinha mágica'};
const TXT=t=>PT[t]||t;
let ult='',abasK='';
function abas(){const l=J('docs'),k=JSON.stringify(l.map(x=>[x,D[x.id]&&D[x.id].nome]));if(k===abasK)return;abasK=k;const c=$('#abas');
 c.replaceChildren(...l.map(x=>{const n=D[x.id]&&D[x.id].nome||x.p.split('/').pop()||'Sem nome',b=E('div','aba','<button role="tab">'+esc(n)+'</button><button class="x" aria-label="Fechar '+esc(n)+'">'+ic(x.mod?'ponto':'tab_close_icon_active')+'</button>');if(x.at)b.setAttribute('aria-current','true');b.firstChild.onclick=()=>x.at?arquivo():vai(x.id);b.lastChild.onclick=()=>fechaAba(x.id);return b}));
 const a=$('.aba[aria-current]');if(a)a.scrollIntoView({block:'nearest',inline:'nearest'});PAI.abertas(l.map(x=>({ref:D[x.id]&&D[x.id].ref||'',nome:D[x.id]&&D[x.id].nome||'Sem nome',mod:falta(x),at:x.at})))}
function olha(){if(falhou||!Module._ponte_pronto||!$('#bg'))return;let e;try{e=J('estado')}catch(x){return}if(DG.on&&e.ferramenta==='paint_bucket')e.ferramenta='gradient';S=e;document.body.classList.toggle('janela',!!e.janela);if(e.id&&!D[e.id]&&!ESPERA_)D[e.id]={ref:novaRef(),nome:(e.arquivo||'').split('/').pop()||'Sem nome',p:'',novo:true};
 tecladoVe();abas();if(TEMPO)tempo();blocosVe(e);camera();if(!G)info();const k=JSON.stringify(e);if(k===ult)return;ult=k;const o=D[e.id];
 if(e.docs&&document.body.classList.contains('vazio')&&$('#capa').classList.contains('vai')){document.body.classList.remove('vazio');tela()}
 if(e.docs&&!$('#capa').classList.contains('vai')&&o&&!ESPERA_)chega();
 $('#bd').disabled=!e.desfaz;$('#br').disabled=!e.refaz;$('#bg').disabled=!e.docs||!e.mod&&!!o&&!o.conv&&!o.novo;menusP();
 document.querySelectorAll('#ferr button').forEach((b,i)=>{const g=FER[i],t=g.f.find(x=>x.id===e.ferramenta);if(t)USO[g.g]=t.id;const x=t||g.f.find(x=>x.id===USO[g.g])||g.f[0];if(b.dataset.t!==x.id){b.dataset.t=x.id;b.innerHTML=ic(x.id);b.setAttribute('aria-label',LIMPA(TXT(x.t)))}b.setAttribute('aria-pressed',!!t)});
 const f=$('.duas .f'),b=$('.duas .b');f.style.background=e.cor&&e.corA<255?corAX(e.cor,e.corA):e.cor;f.classList.toggle('vazia',!e.cor);b.style.background=e.corFundo&&e.fundoA<255?corAX(e.corFundo,e.fundoA):e.corFundo;b.classList.toggle('vazia',!e.corFundo);
 const pk=e.paleta+'|';if(PAL!==pk&&!(B&&BL.on)){PAL=pk;const p=$('#pal');p.replaceChildren(...J('paleta').map(c=>{const b=E('button');b.style.background=c;b.dataset.c=c;b.setAttribute('aria-label','Cor '+c);b.onclick=()=>{P('cor',0,c);olha()};b.oncontextmenu=x=>{x.preventDefault();P('cor',1,c);dica('Cor de fundo: '+c);olha()};return b}))}
 if(!(B&&BL.on))document.querySelectorAll('#pal button').forEach(b=>b.classList.toggle('on',b.dataset.c===e.cor));opcoes(e)}
let ESPERA_=false;
/* segurar um botão diz o nome dele */
let tNome;document.addEventListener('pointerdown',e=>{const b=e.target.closest&&e.target.closest('[aria-label]');clearTimeout(tNome);if(b&&b.id!=='risca'&&!b.closest('#pal,.tgr,#folha'))tNome=setTimeout(()=>dica(b.getAttribute('aria-label'),1400),480)},true);['pointerup','pointercancel','scroll'].forEach(n=>document.addEventListener(n,()=>clearTimeout(tNome),true));
/* opções da ferramenta em uso: tudo numa linha, sem rolar */
const PINTA=new Set('pencil,spray,eraser,line,curve,rectangle,ellipse,contour,polygon,blur,jumble,filled_rectangle,filled_ellipse'.split(','));
let opK='';
function opcoes(e){const k=[e.ferramenta,e.tamanho,e.forma,e.tolerancia,e.contiguo,e.pixel,e.opacidade,e.simetria,e.cebola,e.quadros>1,e.mascara,e.mexendo,e.previa,e.tipo,e.tinta,e.modo,B&&[BL.on,B.modo,BL.fl],LQ&&[LQ.m,LQ.r,LQ.f],TRAMA,LAY.balde,JSON.stringify(LAY.dg||0),FT&&[FT.sel,FT.dq,JSON.stringify(FT.l||0).length,(FT.l||[]).map(x=>x.f)]].join();if(k===opK)return;opK=k;const x=[];
 const bt=(t,i,fn,on)=>{const b=E('button','op',ic(i)+'<small>'+t+'</small>');if(on!=null)b.setAttribute('aria-pressed',!!on);b.onclick=()=>fn(b);x.push(b);return b};
 const val=(t,v,tit,min,max,un,fn)=>{const b=E('button','op','<b>'+v+un+'</b><small>'+t+'</small>');b.onclick=()=>regua(b,tit,v,min,max,un,fn);x.push(b)};
 if(LQ){opcoesLQ(bt,val);$('#opcoes').replaceChildren(...x);return}
 if(FT){opcoesF(bt);$('#opcoes').replaceChildren(...x);return}
 if(B)opcoesB(bt);
 if(e.mexendo)bt('Pronto','certo',()=>{P('tecla',P('codigo',1),13,0);olha()}).classList.add('pr');
 if(PINTA.has(e.ferramenta)&&!(B&&BL.on)){val('Pincel',e.tamanho,'Tamanho do pincel',1,64,'',v=>P('ajuste','tamanho',v));
  if(e.tinta!==2&&e.tinta!==4)val('Opaco',Math.round(e.opacidade/2.55),'Opacidade do traço',1,100,'%',v=>{P('ajuste','opacidade',Math.round(v*2.55));if(v<100&&e.modo===2)dica('Este desenho usa só as cores da paleta, então a mistura vai para a cor mais parecida. Em Sprite, Modo de cor, RGB mistura de verdade.',4500)});
  bt('Forma',['redondo','quadrado','risco'][e.forma]||'pencil',()=>{P('ajuste','forma',((e.forma||0)+1)%3);olha()});
  if(e.ferramenta==='pencil'||e.ferramenta==='eraser')bt(['Traço','Limpo','Pontos'][e.pixel||0],['line','pixel','trama'][e.pixel||0],b=>desce(b,[['Normal','line',0],['Limpo, sem dobras de pixel','pixel',1],['Pontos soltos, sem ligar','trama',2]].map(([t,i,v])=>({t,i,ck:(e.pixel||0)===v,f:()=>{P('ajuste','pixel',v);setTimeout(()=>{opK='';olha()},80)}}))),e.pixel)}
 if((PINTA.has(e.ferramenta)||e.ferramenta==='paint_bucket')&&!(B&&BL.on))bt('Trama','trama',b=>tramaF(b),TRAMA)
 if(!(B&&BL.on)&&(e.ferramenta==='paint_bucket'||e.ferramenta==='magic_wand')){val('Margem',e.tolerancia,'Tolerância: cores parecidas',0,255,'',v=>P('ajuste','tolerancia',v));if(e.ferramenta==='magic_wand')bt('Ligada','paint_bucket',()=>{P('ajuste','contiguo',e.contiguo?0:1);olha()},e.contiguo);else{const at=LAY.balde||(e.contiguo?-1:0),po=v=>{LAY.balde=v>0?v:0;guardaLay();P('ajuste','contiguo',v===-1?1:0);setTimeout(()=>{opK='';ult='';olha()},90)};bt({'-1':'Ligadas',0:'Camada',2:'Desenho',3:'Quadros'}[at],{'-1':'paint_bucket',0:'cam',2:'tela',3:'tempo'}[at],b=>solto(b,d=>{d.append(E('h3','','Onde o balde pinta'));for(const [t,v,i] of [['Só as cores ligadas',-1,'paint_bucket'],['Toda cor igual nesta camada',0,'cam'],['Toda cor igual no desenho todo',2,'tela'],['No desenho todo, em todos os quadros',3,'tempo']]){const x=E('button','mi','<span class="vz">'+ic(i)+'</span><span>'+t+'</span>'+(v===at?ic('certo'):''));x.onclick=()=>{fechaSolto();po(v)};d.append(x)}}),at!==-1)}}
 const SG=FER.find(g=>g.f.some(t=>t.id==='lasso')&&g.f.some(t=>t.id===e.ferramenta));
 if(SG&&!(B&&BL.on)){for(const t of SG.f)bt(({rectangular_marquee:'Caixa',elliptical_marquee:'Círculo',lasso:'Laço',polygonal_lasso:'Pontos',magic_wand:'Varinha'})[t.id]||LIMPA(TXT(t.t)),t.id,()=>{P('ferramenta',t.id);setTimeout(()=>{opK='';ult='';olha()},80)},t.id===e.ferramenta);
  const m=J('ferr').selM||0;bt(['Troca','Soma','Tira'][m],['quadrado','soma','menos'][m],()=>{P('ferr_poe','selM',''+(m+1)%3);dica(['A seleção nova soma com a anterior','A seleção nova tira da anterior','A seleção nova troca a anterior'][m],1800);setTimeout(()=>{opK='';ult='';olha()},90)},m)}
 if(e.ferramenta==='gradient')opcoesG(bt,val,e);
 if(e.mascara)bt('Soltar','drop_pixels_cancel',()=>manda('DeselectMask'));
 bt('Caber','tela',()=>{encaixa();olha()});
 if(!SG)bt('Simetria',{2:'vertical_symmetry',4:'diagonal_symmetry_45',8:'diagonal_symmetry_135',16:'rotational_symmetry_180'}[e.simetria]||(e.simetria&64?'roda':'simetria'),b=>simF(b,e),e.simetria);
 if(e.quadros>1)bt('Cebola','cebola',()=>cebola(),e.cebola);
 bt('Prévia','olho',()=>{manda('TogglePreview');setTimeout(olha,120)},e.previa);
 bt('Mais','menu',()=>mais());
 $('#opcoes').replaceChildren(...x)}
/* régua para valores: arrasta, ou anda de um em um */
function regua(al,tit,v,min,max,un,fn){solto(al,d=>{const r=E('div','rg'),a=E('button','b',ic('menos')),c=E('button','b',ic('soma')),i=E('input'),b=E('b','',v+un);i.type='range';i.min=min;i.max=max;i.value=v;i.setAttribute('aria-label',tit);a.setAttribute('aria-label','Diminuir');c.setAttribute('aria-label','Aumentar');const poe=n=>{v=Math.max(min,Math.min(max,n));i.value=v;b.textContent=v+un;fn(v)};i.oninput=()=>poe(+i.value);a.onclick=()=>poe(v-1);c.onclick=()=>poe(v+1);r.append(a,i,c,b);d.append(E('h3','',tit),r)},()=>olha())}
const linhaR=(t,v,min,max,fn)=>{const r=E('div','rgf nu','<span>'+t+'</span>'),a=E('button','b',ic('menos')),b=E('input','bus'),c=E('button','b',ic('soma'));b.inputMode='numeric';b.maxLength=5;b.value=v;b.setAttribute('aria-label',t);a.setAttribute('aria-label',t+': diminuir');c.setAttribute('aria-label',t+': aumentar');const p=(n,dig)=>{v=Math.max(min,Math.min(max,n));if(!dig)b.value=v;fn(v)};a.onclick=()=>p(v-1);c.onclick=()=>p(v+1);b.oninput=()=>{const n=parseInt(b.value,10);if(!isNaN(n)&&n>=min&&n<=max)p(n,1)};b.onchange=()=>{const n=parseInt(b.value,10);p(isNaN(n)?v:n)};r.append(a,b,c);return r};
const linhaF=(t,v,min,max,fn)=>{const r=E('div','rgf','<span>'+t+'</span>'),i=E('input'),b=E('b','',v);i.type='range';i.min=min;i.max=max;i.value=v;i.setAttribute('aria-label',t);i.oninput=()=>{b.textContent=i.value};i.onchange=()=>fn(+i.value);r.append(i,b);return r};
const escol=(ops,at,fn,c='t3')=>{const g=E('div','gr '+c);g.append(...ops.map(([t,v])=>{const b=E('button','b',t);b.setAttribute('aria-pressed',v===at);b.onclick=()=>{fn(v);[...g.children].forEach(x=>x.setAttribute('aria-pressed',x===b))};return b}));return g};
function cebola(){const q=J('quadros');if(!q)return;const c=q.ceb,m=(k,v)=>P('faz','cebola',v,0,k);folha('Casca de cebola',d=>rol(d,escol([['Desligada',0],['Ligada',1]],S.cebola,v=>P('vista_ajuste','cebola',v),''),linhaR('Quadros antes',c.antes,0,12,v=>m('antes',v)),linhaR('Quadros depois',c.depois,0,12,v=>m('depois',v)),linhaF('Força',c.forca,8,255,v=>m('forca',v)),linhaF('Some por quadro',c.passo,0,120,v=>m('passo',v)),E('h3','','Cores'),escol([['Do desenho',0],['Vermelho e azul',1]],c.tom,v=>m('tom',v),''),E('h3','','Onde aparece'),escol([['Atrás',0],['Na frente',1]],c.frente,v=>m('frente',v),''),E('h3','','Camadas'),escol([['Todas',0],['Só a atual',1]],c.so,v=>m('so',v),'')))}
/* só o que não está nos botões de baixo */
function ajustesFe(){const f=J('ferr');if(!f)return [];const p=k=>v=>{P('ferr_poe',k,''+v)},o=[],lg=(t,s,k)=>{const l=li(t,s,()=>{f[k]=f[k]?0:1;ligaL(l,f[k]);P('ferr_poe',k,''+f[k])},{lig:!!f[k]});return l};
 if('angulo' in f)o.push(linhaA('Ângulo do pincel',f.angulo,0,180,p('angulo')));
 if('sprayL' in f)o.push(linhaA('Largura do spray',f.sprayL,1,32,p('sprayL')),linhaA('Velocidade',f.sprayV,1,100,p('sprayV')));
 if('baldeR' in f)o.push(E('p','cur','A borda das cores ligadas vem de'),escol([['Esta camada',0],['Todas as camadas',1]],f.baldeR,p('baldeR'),''),E('p','cur','Para na linha da grade'),escol([['Nunca',0],['Se aparece',1],['Sempre',2]],f.baldeG,p('baldeG')));
 if('selM' in f)o.push(E('p','cur','Cada seleção nova'),escol([['Troca',0],['Soma',1],['Tira',2]],f.selM,p('selM')),E('p','cur','Ao girar'),escol([['Rápido',0],['RotSprite, mais limpo',1]],f.selR,p('selR'),''),lg('Mover com o fundo','O vazio também cobre o que está embaixo','selO'),lg('Mostrar o eixo do giro','Dá para arrastar o ponto de giro','selP'));
 if('gotaA' in f)o.push(E('p','cur','Pega a cor de'),escol([['Todas as camadas',0],['Esta camada',1]],f.gotaA,p('gotaA'),''),E('p','cur','O que pega'),escol([['Cor e transparência',0],['Só a cor',1],['Só transparência',2],['Da paleta',9]],f.gotaC,p('gotaC'),''));
 if('padrao' in f)o.push(E('p','cur','Pincel próprio'),escol([['Alinha na folha',0],['Alinha no traço',1],['Carimba',2]],f.padrao,p('padrao')));
 if('moveA' in f)o.push(lg('Escolher a camada pelo toque','Move a camada do que está debaixo do dedo','moveA'));
 if(f.tons){const cs=J('paleta').slice(0,64),g=E('div','quadc'),l=f.tons.filter(i=>i>=0&&i<cs.length),ve=()=>[...g.children].forEach((b,i)=>b.textContent=l.includes(i)?l.indexOf(i)+1:'');g.append(...cs.map((c,i)=>{const b=E('button','tomn');b.style.background=c;b.setAttribute('aria-label',c);b.onclick=()=>{const a=l.indexOf(i);a<0?l.push(i):l.splice(a,1);ve();P('ferr_poe','tons',l.join())};return b}));ve();o.push(E('p','cur','Tons do sombreado, na ordem do toque. Sem escolher, usa a paleta inteira.'),g)}
 return o.length?[E('h3','','Ajustes da ferramenta'),...o]:[]}
function mais(){folha('Mais opções',d=>rol(d,...ajustesFe(),E('h3','','Tinta'),escol([['Simples',0],['Mistura',1],['Copia a cor',2],['Só onde já há cor',3],['Sombreado',4]],S.tinta,v=>{P('ajuste','tinta',v);if((v===4)!==(S.tinta===4))setTimeout(()=>{olha();mais()},160)},''),
 E('h3','','Ver'),escol([['Sem grade',0],['Grade',1],['Cada pixel',2]],S.gradePixel?2:S.grade?1:0,v=>{P('vista_ajuste','grade',v===1?1:0);P('vista_ajuste','gradePixel',v===2?1:0)}),
 E('h3','','Repetir o desenho em volta'),escol([['Não',0],['Lados',1],['Em pé',2],['Tudo',3]],S.ladrilho,v=>P('vista_ajuste','ladrilho',v),'t4'),
 E('h3','','Toque'),li('Cursor de precisão','O dedo move o cursor de longe e um botão desenha',()=>{fechaFolha();mira(!MIRA)},{lig:!!MIRA}),li('Só o desenho','Esconde todos os botões',()=>{fechaFolha(true);foco(true)},{i:'tela'})))}
function painel(b){PAINEIS^=b;P('paineis',PAINEIS);opK='';ult='';olha();setTimeout(()=>{camera();olha()},140)}
/* ---------- caixas que descem de um botão ---------- */
let soltoFim=null;
function solto(al,monta,fim){fechaSolto();const s=$('#solto'),c=E('div','cx');monta(c);s.replaceChildren(c);s.hidden=false;soltoFim=fim;s.onpointerdown=e=>{if(e.target===s){e.preventDefault();fechaSolto()}};
 const r=al.getBoundingClientRect(),w=c.offsetWidth,W=innerWidth,H=innerHeight,emb=H-r.bottom,lado=lay().ferr.l;const h0=c.scrollHeight;
 if(al.closest('#ferr.v,#cores.v')){const dir=r.left<W/2;c.style.left=dir?r.right+4+'px':'';c.style.right=dir?'':W-r.left+4+'px';c.style.maxHeight=H-12+'px';c.style.top=Math.max(6,Math.min(r.top,H-Math.min(h0,H-12)-8))+'px'}
 else{c.style.left=Math.max(6,Math.min(r.left,W-w-6))+'px';if(emb>r.top||emb>=h0+12){c.style.top=r.bottom+3+'px';c.style.maxHeight=emb-12+'px'}else{c.style.bottom=H-r.top+3+'px';c.style.maxHeight=r.top-12+'px'}}al.setAttribute('aria-expanded','true');solto.al=al}
function fechaSolto(){const s=$('#solto');if(s.hidden)return;s.hidden=true;s.replaceChildren();if(solto.al)solto.al.removeAttribute('aria-expanded');const f=soltoFim;soltoFim=null;if(f)f()}
function desce(al,itens){const faz=(c,l,volta)=>{const r=[];if(volta)r.push((()=>{const b=E('button','mi',ic('volta')+'<span>'+esc(volta.t)+'</span>');b.onclick=()=>poe(volta.l,volta.v);return b})(),E('hr'));
  l.forEach(x=>{if(x.sep){r.push(E('hr'));return}const b=E('button','mi',(x.i?'<span class="vz">'+ic(x.i)+'</span>':'')+'<span>'+esc(x.t)+'</span>'+(x.s?ic('seta'):x.ck?ic('certo'):''));if(x.ck)b.setAttribute('aria-checked','true');if(x.off)b.disabled=true;b.onclick=()=>{if(x.s)return poe(x.s,{t:x.t,l,v:volta});fechaSolto();x.f()};r.push(b)});c.replaceChildren(...r)};
 let alt;const poe=(l,v)=>{solto(al,c=>faz(c,l,v))};poe(itens)}
/* ---------- menus, na ordem do LibreSprite ---------- */
const FORA=new Set(['Exit','ToggleFullScreen','ToggleTouchbar','AlternateTouchbar','AlternateToolbar','AlternateTimeline','Launch','Share','OpenScriptsFolder','Home','Timeline','CloseAllFiles','DuplicateView','ToggleFullscreen','Refresh']);
const TROCA={MergeDownLayer:()=>juntaB(),SpriteSize:()=>tamSprite(),CanvasSize:()=>tamTela(),GridSettings:()=>gradeF(),ColorCurve:()=>curvaF(),ConvolutionMatrix:()=>matrizF(),Despeckle:()=>ruidoF(),Options:()=>ajustesK(),About:()=>sobre(),PasteText:()=>textoF(),CelProperties:()=>celF(),ImportSpriteSheet:()=>folha('Importar folha de sprites',d=>rol(d,...(S.docs?[li('Cortar a imagem aberta','Vira uma animação neste mesmo desenho',()=>{fechaFolha(true);cortaF(false)},{i:'grade'})]:[]),li('Escolher outra imagem','Vira um desenho novo',()=>{fechaFolha(true);importaF()},{i:'arq'}),li('Imagens numeradas','Um arquivo por quadro, como andar1.png',()=>{fechaFolha(true);numeradasF()},{i:'dupl'}))),DuplicateLayer:()=>faz('duplica',camAt()),RemoveLayer:()=>faz('tira',camAt()),InvertColor:()=>efeito('inverte'),ReplaceColor:()=>efeito('troca'),NewFile:()=>novoD(),SaveFile:()=>guarda(),OpenFile:()=>ACT.abrir(),CloseFile:()=>fechaAba(S.id)};
function podar(m,cam=''){const o=[];m.forEach((x,i)=>{const c=cam?cam+'.'+i:''+i;if(!x){if(o.length&&o[o.length-1].sep!==1)o.push({sep:1});return}if(x.c&&FORA.has(x.c))return;if(x.s){const s=podar(x.s,c);if(s.length)o.push({t:x.t,s});return}if(!x.c&&!x.on)return;o.push({t:x.t,c:x.c,off:!x.on&&!TROCA[x.c],ck:x.ck,cam:c,f:()=>acao(x.c,c)})});while(o.length&&o[o.length-1].sep)o.pop();return o}
const semAc=s=>s.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase();
const plano=(m,t='')=>m.flatMap(x=>x.sep?[]:x.s?plano(x.s,t?t+', '+x.t:x.t):[{...x,de:t}]);
function acao(c,cam){fechaFolha(true);if(TROCA[c])TROCA[c]();else{P('menu_aciona','main_menu',cam);setTimeout(olha,150)}}
const MEUS=()=>[{t:'Procurar comando',i:'lupa',f:()=>procura()},{t:'Arrumar a tela',i:'arruma',f:()=>arruma(true)},{t:'Tamanho dos botões',i:'tela',s:[['Pequeno','p'],['Médio','m'],['Grande','g']].map(([t,v])=>({t,ck:(LAY.hud||'p')===v,f:async()=>{LAY.hud=v;await pele();tela();guardaLay();arrumaIni();dica('As janelas de filtro mudam na próxima abertura do Korite',3000);setTimeout(()=>camera(),200)}}))},{t:'Barra de informações',i:'icon_pos',ck:LAY.info!==0,f:()=>{LAY.info=LAY.info===0?1:0;telaK='';tela();guardaLay()}},{t:'Só o desenho',i:'olho',f:()=>foco(true)},{t:'Cursor de precisão',i:'alvo',ck:!!MIRA,f:()=>mira(!MIRA)},{sep:1},{t:'Linha do tempo',i:'tempo',ck:!!TEMPO&&lay().tempo.l!=='x',f:()=>mostraTempo()},{t:'Linha do tempo de toque',i:'cam',ck:!CL(),f:()=>{LAY.tt=CL()?'t':'c';TEMPO=true;LAY.tl=1;guardaLay();tela();setTimeout(()=>camera(),200)}},{t:'Painel completo de cores',i:'cor',ck:!!(PAINEIS&4),f:()=>painel(4)},{t:'Botão de atalhos',i:'alvo',ck:!!GE().botao,f:()=>poeG({botao:GE().botao?0:1})},{t:'Alavanca',i:'alav',ck:!!GE().alav,f:()=>poeG({alav:GE().alav?0:1})},{sep:1},{t:'Preferências',i:'engre',f:()=>ajustesK()},{t:'Sobre o Korite',i:'arq',f:()=>sobre()}];
const CURTO={File:'Arquivo',Edit:'Editar',Selecionar:'Seleção',Visualizar:'Ver',Visualização:'Ver',Exibir:'Ver',View:'Ver'};
const comE=(l,n)=>n==='Editar'?[...l.filter(x=>x.c!=='ReplaceColor'&&x.c!=='InvertColor').map(x=>x.t==='FX'?{...x,s:[...efeitosM(),{sep:1},...x.s]}:x),...EXTRA[n]()]:n==='Camada'?[{t:'Nova',i:'soma',off:!S.docs,s:novasC()},...l.filter(x=>x.c!=='NewLayer'&&x.c!=='NewGroup'),...EXTRA[n]()]:EXTRA[n]?[...l,...EXTRA[n]()]:l, menuT=()=>podar(J('menu','main_menu')).map(x=>x.s?{...x,s:comE(x.s,CURTO[x.t]||x.t)}:x);
let menusK='';
function menusP(){const c=$('#menus'),um=qual()==='largo'&&innerWidth<1000,k=um+'|'+!!S.docs;if(k===menusK)return;menusK=k;const m=J('menu','main_menu').filter(x=>x&&x.s).slice(0,7),nm=t=>CURTO[t]||t,de=t=>{const a=J('menu','main_menu'),k=a.findIndex(y=>y&&y.t===t);return comE(podar(a[k].s,''+k),nm(t))};
 const bt=(t,f)=>{const b=E('button','',esc(t));b.onclick=()=>desce(b,f());return b};
 if(um)c.replaceChildren(bt('Menus',()=>[...m.map(x=>({t:nm(x.t),s:de(x.t)})),{t:'Tela',s:MEUS()}]));else c.replaceChildren(...m.map(x=>bt(nm(x.t),()=>de(x.t))),bt('Tela',MEUS))}
function procura(){const tudo=[...menuT(),{t:'Tela',s:MEUS().filter(x=>!x.sep)}];folha('Procurar comando',d=>{const w=E('div','busca'),q=E('input','bus');q.type='search';q.placeholder='Comando, filtro ou ajuste';q.setAttribute('aria-label','Procurar comando');w.append(q);d.append(w);const r=rol(d);const faz=()=>{const v=semAc(q.value.trim()),a=plano(tudo).filter(x=>semAc(x.t+' '+x.de).includes(v));r.replaceChildren(...(a.length?a.map(x=>li(x.t,x.de,()=>{fechaFolha(true);x.f()},{off:x.off,ck:x.ck})):[E('p','','Nenhum comando com esse nome.')]))};q.oninput=faz;faz()})}
function sobre(){folha('Sobre o Korite',d=>rol(d,E('p','','Korite é um editor de sprites. O motor dele é o LibreSprite 1.3, software livre sob a licença GPL versão 2, com modificações.'),E('p','','LibreSprite: feito por David Capello (2001 a 2016) e pelos colaboradores do LibreSprite (2016 a 2026). Vem sem garantia.'),E('p','','O código completo deste editor está em github.com/KrathK9722/korite, sob a mesma licença.')))}
const lerTxt=p=>{try{return FS.readFile(p,{encoding:'utf8'})}catch(e){return ''}};
function arquivo(){const o=D[S.id]||{};folha(o.nome||'Desenho',d=>rol(d,E('p','',S.l+' x '+S.a+' pixels, '+S.quadros+(S.quadros>1?' quadros, ':' quadro, ')+S.camadas+(S.camadas>1?' camadas':' camada')),li('Guardar',o.novo?'Escolhe o nome, o formato e a pasta':'No mesmo arquivo',()=>{fechaFolha(true);guarda()},{i:'disco'}),li('Guardar como','Outro nome ou formato',()=>{fechaFolha(true);manda('SaveFileAs')},{i:'arq'}),li('Exportar','PNG, GIF, WebP e outros, com tamanho maior se quiser',()=>{fechaFolha(true);manda('SaveFileCopyAs')},{i:'seta'}),...(PAI.partilha?[li('Baixar ou compartilhar','Uma imagem, um GIF ou o arquivo inteiro',()=>{fechaFolha(true);mandaF()},{i:'desf'})]:[]),li('Exportar folha de sprites','Todos os quadros numa imagem só',()=>{fechaFolha(true);manda('ExportSpriteSheet')},{i:'grade'}),li('Exportar para a Godot','Animações, blocos, mapas e fatias',()=>{fechaFolha(true);godot()},{i:'seta'}),li('Propriedades','Tamanho, cores e quadros',()=>{fechaFolha(true);manda('SpriteProperties')},{i:'menu'}),li('Fechar','',()=>{fechaFolha(true);fechaAba(S.id)},{i:'fecha'})))}
/* ---------- camadas e quadros ---------- */
let tempoK='',MINI=new Map(),Q=null;
const faz=(q,a,b,t)=>{P('faz',q,a||0,b||0,t||'');[90,260].forEach(ms=>setTimeout(()=>{tempoK='';tempo();olha()},ms))};
function mini(c,i,f,h){const k=S.id+':'+h;let m=MINI.get(k);if(!m){const n=40,p=Module._ponte_mini(i,f,n,n);m=new ImageData(new Uint8ClampedArray(HEAPU8.slice(p,p+n*n*4)),n,n);MINI.set(k,m);if(MINI.size>900)MINI.delete(MINI.keys().next().value)}c.width=c.height=40;c.getContext('2d').putImageData(m,0,0)}
const VE=new IntersectionObserver(l=>l.forEach(x=>{if(x.isIntersecting){VE.unobserve(x.target);const c=x.target;try{mini(c,+c.dataset.i,+c.dataset.f,c.dataset.h)}catch(e){}}}),{rootMargin:'80px'});
/* criar camada, pasta, quadro ou etiqueta: a mesma lista no menu Camada e no botão da linha do tempo */
const novasC=()=>{const c=camAt();return [{t:'Camada',i:'cam',off:!S.docs,f:()=>{manda('NewLayer');faz('nada')}},{t:'Pasta',i:'grupo',off:c<0,f:()=>{faz('grupoVazio');dica('Pasta criada. Segure o nome de uma camada e arraste para dentro.',3000)}},{t:'Pasta com esta camada dentro',i:'grupoab',off:c<0,f:()=>faz('grupoNovo',c,c)},{t:'Camada de blocos',i:'blocos',off:c<0,f:()=>novaB()},{t:'Imagem de referência',i:'olho',off:c<0,f:()=>refF()}]};
const adiciona=()=>[...novasC(),{sep:1},{t:'Quadro igual a este',i:'dupl',f:()=>{manda('NewFrame',{content:'frame'});faz('nada')}},{t:'Quadro vazio',i:'soma',f:()=>{manda('NewFrame',{content:'empty'});faz('nada')}},{t:'Etiqueta de animação',i:'etiq',f:()=>etiq()}];
function tempo(){if(!TEMPO||CL()||document.body.classList.contains('vazio')||!S.docs||LEVA)return;let s=UTF8ToString(P('quadros'));if(s===tempoK)return;tempoK=s;Q=JSON.parse(s);if(!Q)return;const t=$('#tempo');let g=$('.tgr',t),cb=$('.tcab',t);
 if(!g){cb=E('div','tcab');g=E('div','tgr');t.append(cb,g)}
 const bt=(i,n,fn,off)=>{const b=E('button','b',ic(i));b.setAttribute('aria-label',n);b.onclick=()=>fn(b);b.disabled=!!off;return b};const f=Q.q_at,N=Q.ms.length;
 cb.replaceChildren(bt(Q.toca?'para':'toca',Q.toca?'Parar':'Tocar',()=>{manda('PlayAnimation');setTimeout(()=>{tempoK='';tempo()},120)},N<2),E('span','',(f+1)+' de '+N+', '+Q.ms[f]+' ms'),
  bt('soma','Adicionar',b=>desce(b,adiciona())),
  bt('tempo','Este quadro',()=>quadroF(f)),bt('cam','Esta camada',()=>camadaF(Q.cam_at)),bt('cebola','Casca de cebola',()=>cebola(),N<2));
 const nl=lay().tempo.l==='b'||lay().tempo.l==='c'?'11.5rem':'9.5rem', sx=g.scrollLeft, sy=g.scrollTop;g.style.gridTemplateColumns=nl+' repeat('+N+',3rem)';const o=[E('div','tq0 tq')];
 for(let i=0;i<N;i++){const e=Q.et.find(x=>i>=x.a&&i<=x.z),b=E('button','tq'+(i===f?' at':''),(e?'<u></u>':'')+(i+1));if(e)b.firstChild.style.background=e.cor;b.setAttribute('aria-label','Quadro '+(i+1)+(e?', '+e.n:''));b.onclick=()=>i===f?quadroF(i):faz('quadro',i);o.push(b)}
 let dob=99;for(let i=Q.cam.length-1;i>=0;i--){const c=Q.cam[i];if(c.l>dob)continue;dob=c.k===1&&c.fe?c.l:99;const r=E('div','tl'+(i===Q.cam_at?' at':'')+(c.some?' some':''));r.dataset.i=i;const v=E('button','tz'+(c.v?'':' off'),ic(c.v?'olho':'cego')),k=E('button','tz'+(c.e?'':' off'),ic(c.e?'solta':'trava')),n=E('button','tz n',(c.k===1?ic(c.fe?'grupo':'grupoab'):c.k===2?ic('blocos'):c.r?ic('refe'):'')+'<span>'+esc(c.n)+'</span>');n.style.paddingLeft='calc(var(--u)*'+(1+Math.min(c.l,6)*5)+')';v.setAttribute('aria-label',(c.v?'Esconder ':'Mostrar ')+c.n);k.setAttribute('aria-label',(c.e?'Trancar ':'Destrancar ')+c.n);v.onclick=()=>faz('ver',i,c.v?0:1);k.onclick=()=>faz('tranca',i,c.e?0:1);n.onclick=e=>c.k===1&&e.target.closest('.px')?faz('abre',i,c.fe?0:1):i===Q.cam_at?camadaF(i):faz('camada',i);levaC(n,r,i);r.append(v,k,n);o.push(r);
  if(c.k===1){const g=E('div','tg');g.style.gridColumn='span '+N;o.push(g);continue}for(let j=0;j<N;j++){const h=c.c[j],zz=Q.zs[i+'_'+j],b=E('button','tc'+(i===Q.cam_at&&j===f?' at':''));b.setAttribute('aria-label',c.n+', quadro '+(j+1)+(h?'':', vazio'));b.onclick=()=>{if(i===Q.cam_at&&j===f)return desce(b,[{t:'Limpar este quadro da camada',i:'lixo',off:!h,f:()=>faz('limpa',i,j)},{t:'Ordem só neste quadro',i:'cam',off:!h,f:()=>regua(b,'Sobe ou desce só neste quadro',zz||0,-20,20,'',v=>P('faz','z',i,j,''+v))},{t:'Propriedades',i:'menu',off:!h,f:()=>setTimeout(celF,150)}]);P('faz','camada',i,0,'');faz('quadro',j)};if(zz)b.append(E('s','',(zz>0?'+':'')+zz));if(h){const q=E('canvas');q.dataset.i=i;q.dataset.f=j;q.dataset.h=h;b.append(q);if(MINI.has(S.id+':'+h))mini(q,i,j,h);else VE.observe(q)}o.push(b)}}
 g.replaceChildren(...o);g.scrollLeft=sx;g.scrollTop=sy;const at=$('.tq.at',g);if(at&&faz.ult!==f+':'+S.id){faz.ult=f+':'+S.id;const x=at.offsetLeft,w=$('.tq0',g).offsetWidth;if(x-w<g.scrollLeft)g.scrollLeft=x-w;else if(x+at.offsetWidth>g.scrollLeft+g.clientWidth)g.scrollLeft=x+at.offsetWidth-g.clientWidth}}
/* segurar o nome da camada e arrastar muda a ordem */
let LEVA=null;
function levaC(n,r,i){let t,y0;n.addEventListener('pointerdown',e=>{y0=e.clientY;t=setTimeout(()=>{if(Q.cam[i].f)return dica('A camada de fundo fica embaixo');vibra();LEVA={i,para:i};r.classList.add('leva');try{n.setPointerCapture(e.pointerId)}catch(x){}},380)});
 n.addEventListener('pointermove',e=>{if(!LEVA){if(Math.abs(e.clientY-y0)>8)clearTimeout(t);return}const a=document.elementsFromPoint(e.clientX,e.clientY).map(x=>x.closest('.tl')).find(Boolean);document.querySelectorAll('.tl.alvo').forEach(x=>x.classList.remove('alvo'));if(a){a.classList.add('alvo');LEVA.para=+a.dataset.i}});
 n.addEventListener('touchmove',e=>{if(LEVA)e.preventDefault()},{passive:false});
 const fim=e=>{clearTimeout(t);if(!LEVA)return;const L=LEVA;LEVA=null;n.onclick=null;tempoK='';if(L.para!==L.i&&e.type!=='pointercancel')faz('leva',L.i,L.para);else tempo()};n.addEventListener('pointerup',fim);n.addEventListener('pointercancel',fim);n.oncontextmenu=e=>e.preventDefault()}
const MIST=['Normal','Multiplicar','Tela','Sobrepor','Escurecer','Clarear','Subexpor cor','Superexpor cor','Luz forte','Luz suave','Diferença','Exclusão','Matiz','Saturação','Cor','Luminosidade','Somar','Subtrair','Dividir'];
function camadaF(i){const c=Q&&Q.cam[i];if(!c)return;folha(c.n,d=>{const n=E('input','bus');n.value=c.n;n.setAttribute('aria-label','Nome da camada');n.onchange=()=>{if(n.value.trim())faz('nome',i,0,n.value.trim())};const s=listaS('Mistura',MIST.map((t,v)=>[t,v]),c.b,v=>faz('mistura',i,v));
  const vai_=(f)=>{fechaFolha(true);P('faz','camada',i,0,'');f();faz('nada')},F=(q,b,t)=>()=>{fechaFolha(true);faz(q,i,b,t)},g=c.k===1,x=!g&&!c.f&&!c.r;
  rol(d,E('h3','','Nome'),n,...(c.f?[]:[linhaF('Opacidade',c.o,0,255,v=>faz('opacidade',i,v)),E('h3','','Mistura com o que está embaixo'),s]),E('div','sep'),li('Duplicar',g?'Com tudo que está dentro':'',F('duplica'),{i:'dupl'}),...(g?[li('Desfazer o grupo','As camadas continuam',F('grupoDesfaz'),{i:'grupoab'})]:[li('Pôr num grupo novo','',F('grupoNovo',i),{i:'grupo',off:c.f}),li('Juntar com a de baixo','',()=>vai_(()=>juntaB()),{i:'cam',off:i===0||Q.cam[i-1].k===1})]),li('Subir','',F('sobe'),{i:'soma',off:c.f||i===Q.cam.length-1}),li('Descer','',F('desce'),{i:'menos',off:c.f||i===0||Q.cam[i-1].f&&!c.l}),
   ...(c.k===2?[li('Conjunto de blocos','Nome, números e blocos sem uso',()=>{fechaFolha(true);P('faz','camada',i,0,'');setTimeout(()=>{olha();conjF()},150)},{i:'blocos'}),li('Virar camada comum','O desenho não muda',F('virarImagem'),{i:'quadrado'})]:x?[li('Virar camada de blocos','Partes iguais viram o mesmo bloco',()=>tamB('Virar camada de blocos',(w,h,v)=>{faz('virarBlocos',i,0,w+','+h+','+v)},true),{i:'blocos'})]:[]),
   ...(c.k||c.f?[]:[li('Recorte pela camada de baixo','Só aparece onde a de baixo tem desenho. Some no Aseprite do PC',F('recorte',c.cl?0:1),{lig:!!c.cl,off:i===0}),li(c.r?'Virar camada comum':'Virar referência',c.r?'Volta a aparecer ao exportar':'Aparece só aqui, nunca ao exportar',F('referencia',c.r?0:1),{i:'refe'}),...(c.r?[li('Separar em janela','Sai das camadas e flutua por cima da tela',()=>separaR(i,'j'),{i:'dupla'}),li('Separar em tela dividida','Sai das camadas e fica ao lado do desenho',()=>separaR(i,'d'),{i:'arruma'})]:[])]),...(c.k||c.r||c.l?[]:[li(c.f?'Virar camada comum':'Virar fundo','',()=>vai_(()=>manda(c.f?'LayerFromBackground':'BackgroundFromLayer')),{i:'quadrado',off:!c.f&&Q.cam.some(x=>x.f)})]),li(g?'Excluir o grupo e as camadas dele':'Excluir a camada','Dá para desfazer',F('tira'),{i:'lixo',off:Q.cam.length<2}))})}
/* o desenho de uma camada em um quadro */
function celF(){Q=J('quadros');const c=J('cel');if(!Q||!c)return dica('Não há desenho nesta camada e neste quadro');const i=Q.cam_at,f=Q.q_at;let x=c[0],y=c[1];folha(Q.cam[i].n+', quadro '+(f+1),d=>{const ok=E('button','b bt p','Pronto');ok.onclick=()=>{fechaFolha(true);if(x!==c[0]||y!==c[1])faz('celPos',i,0,x+','+y);else olha()};
  rol(d,E('p','',c[2]+' x '+c[3]+' pixels.'),linhaF('Opacidade',c[4],0,255,v=>faz('celOp',i,v)),linhaR('Esquerda',x,-4096,4096,v=>x=v),linhaR('Topo',y,-4096,4096,v=>y=v),linhaR('Sobe ou desce só neste quadro',Q.zs[i+'_'+f]||0,-20,20,v=>P('faz','z',i,f,''+v)),ok)})}
function quadroF(f){const N=Q.ms.length;folha('Quadro '+(f+1),d=>{const i=E('input','bus');i.inputMode='numeric';i.value=Q.ms[f];i.setAttribute('aria-label','Duração em milésimos');let ms=Q.ms[f];i.oninput=()=>{ms=+i.value||0};i.onchange=()=>{if(ms>0)faz('ms',f,ms)};
  const e=Q.et.filter(x=>f>=x.a&&f<=x.z);rol(d,E('h3','','Duração em milésimos de segundo'),i,li('Usar em todos os quadros','',()=>{if(ms>0){faz('msTodos',0,ms);fechaFolha()}},{i:'tempo',off:N<2}),E('div','sep'),li('Duplicar','',()=>{fechaFolha(true);manda('NewFrame',{content:'frame'});faz('nada')},{i:'dupl'}),li('Mover para a esquerda','',()=>{fechaFolha(true);faz('levaQ',f,f-1)},{i:'volta',off:!f}),li('Mover para a direita','',()=>{fechaFolha(true);faz('levaQ',f,f+1)},{i:'seta',off:f===N-1}),li('Excluir o quadro','Dá para desfazer',()=>{fechaFolha(true);faz('tiraQ',f)},{i:'lixo',off:N<2}),E('div','sep'),...e.map(x=>li('Etiqueta '+x.n,'Quadros '+(x.a+1)+' a '+(x.z+1),()=>etiq(x),{i:'etiq',sub:1})),li('Etiqueta nova','Dá nome a uma animação, como andar ou pular',()=>etiq(),{i:'soma'}))})}
function etiq(x){const N=Q.ms.length,f=Q.q_at;let a=x?x.a:f,z=x?x.z:Math.min(N-1,f+(N>1?1:0)),n=x?x.n:'',dr=x?x.d:0,rp=x?x.rp:0;folha(x?'Etiqueta '+x.n:'Etiqueta nova',d=>{const i=E('input','bus');i.value=n;i.placeholder='andar';i.setAttribute('aria-label','Nome da etiqueta');i.oninput=()=>n=i.value;const ok=E('button','b bt p',x?'Pronto':'Criar');ok.onclick=()=>{fechaFolha(true);if(x){if(n.trim()&&n!==x.n)P('faz','tagNome',x.id,0,n.trim());P('faz','tagDir',x.id,dr,'');if(rp!==x.rp)P('faz','tagRep',x.id,rp,'');if(z>=x.a){P('faz','tagAte',x.id,z-0,'');P('faz','tagDe',x.id,a-0,'')}else{P('faz','tagDe',x.id,a-0,'');P('faz','tagAte',x.id,z-0,'')}faz('nada')}else faz('tagNova',a,z,n.trim()||'animação')};
  rol(d,E('h3','','Nome'),i,linhaR('Do quadro',a+1,1,N,v=>a=v-1),linhaR('Até o quadro',z+1,1,N,v=>z=v-1),...(x?[E('h3','','Direção'),escol([['Para a frente',0],['Para trás',1],['Vai e volta',2],['Volta e vai',3]],dr,v=>dr=v,''),linhaR('Repetir, 0 é sem fim',rp,0,99,v=>rp=v),li('Excluir a etiqueta','Os quadros continuam',()=>{fechaFolha(true);faz('tagTira',x.id)},{i:'lixo'})]:[]),ok)})}
/* ---------- cor ---------- */
const hsv=(h,s,v)=>{const f=n=>{const k=(n+h/60)%6;return Math.round(255*(v-v*s*Math.max(0,Math.min(k,4-k,1))))};return '#'+[f(5),f(3),f(1)].map(x=>x.toString(16).padStart(2,'0')).join('')};
const paraHsv=c=>{const [r,g,b]=[1,3,5].map(i=>parseInt(c.slice(i,i+2),16)/255),m=Math.max(r,g,b),d=m-Math.min(r,g,b);let h=0;if(d)h=m===r?((g-b)/d+6)%6:m===g?(b-r)/d+2:(r-g)/d+4;return [h*60,m?d/m:0,m]};
const corAX=(c,a)=>'linear-gradient('+c+hx2(a)+','+c+hx2(a)+'),repeating-conic-gradient(#808080 0 25%,#c0c0c0 0 50%) 0 0/8px 8px',hx2=a=>Math.round(a).toString(16).padStart(2,'0');
function cor(fundo){const c0=fundo?S.corFundo:S.cor,a0=c0&&(fundo?S.fundoA:S.corA)||255;let c=c0||'#ffffff';folha(fundo?'Cor de fundo':'Cor principal',d=>{const bt=(t,f,p)=>{const b=E('button','b bt'+(p||''),t);b.onclick=f;return b},q=E('div','dois');
  q.append(bt('Pôr na paleta',()=>{if(J('paleta').includes(c))return dica('Esta cor já está na paleta',1500);paletaM([c]);dica('Cor no fim da paleta',1500)}),bt('Transparente',()=>{P('cor',fundo,'');fechaFolha()}));
  rol(d,selC({c,a:a0,alfa:1,muda:(x,a)=>{c=x;P('cor',fundo,a<255?x+hx2(a):x)}}),q,bt('Pronto',()=>fechaFolha(),' p'))})}
/* ---------- câmera ---------- */
/* CAM guarda o que está no meio da tela em cada desenho. Mudar o tamanho de um painel não tira a câmera do lugar. */
const CAM={};let V=null;
const areaD=()=>J('areas')[3]||[0,0,Module.telaL,Module.telaA];
function encaixa(){P('encaixa');const a=areaD(),L=J('lugar');if(L)CAM[S.id]={k:a[2]+','+a[3],z:L[2],x:(a[0]+a[2]/2-L[0])/L[2],y:(a[1]+a[3]/2-L[1])/L[2],fit:1}}
function camera(){if(!S.docs||!S.id||V||G)return;if(S.janela){if(CAM[S.id])CAM[S.id].sujo=1;return}const a=areaD(),k=a[2]+','+a[3],L=J('lugar');if(!L||a[2]<8||a[3]<8)return;const c=CAM[S.id];if(!c)return encaixa();
 if(c.k!==k||c.sujo){c.sujo=0;c.k=k;if(c.fit)return encaixa();P('camera',c.z,Math.round(a[0]+a[2]/2-c.x*c.z),Math.round(a[1]+a[3]/2-c.y*c.z));return}
 const x=(a[0]+a[2]/2-L[0])/L[2],y=(a[1]+a[3]/2-L[1])/L[2],e=1.5/L[2];if(L[2]!==c.z||Math.abs(x-c.x)>e||Math.abs(y-c.y)>e){c.z=L[2];c.x=x;c.y=y;c.fit=0}}
/* com os dedos na tela quem anda é uma foto do desenho, sem esperar o motor; ao soltar, o motor vai para o mesmo lugar */
function vooAbre(){const L=J('lugar');if(!L||S.mexendo||S.l*S.a>4194304)return false;const a=areaD(),k=palco.clientWidth/Module.telaL,q=$('#voo'),c=q.children[1],p=Module._ponte_foto();if(!p)return false;const cabe=S.l*S.a*9<=4194304,nx=S.ladrilho&1&&cabe?3:1,ny=S.ladrilho&2&&cabe?3:1,cl=S.l*nx,ca=S.a*ny,X0=nx>1?S.l:0,Y0=ny>1?S.a:0;if(c.width!==cl||c.height!==ca){c.width=cl;c.height=ca}{const x=c.getContext('2d');x.clearRect(0,0,cl,ca);x.putImageData(new ImageData(new Uint8ClampedArray(HEAPU8.slice(p,p+S.l*S.a*4)),S.l,S.a),X0,Y0);for(let i=0;i<nx;i++)for(let j=0;j<ny;j++)if(i*S.l!==X0||j*S.a!==Y0)x.drawImage(c,X0,Y0,S.l,S.a,i*S.l,j*S.a,S.l,S.a)}
 q.style.left=a[0]*k+'px';q.style.top=a[1]*k+'px';q.style.width=a[2]*k+'px';q.style.height=a[3]*k+'px';const pr=J('prefs'),r=pr.vista||a;q.style.clipPath='inset('+[r[1]-a[1],a[0]+a[2]-r[0]-r[2],a[1]+a[3]-r[1]-r[3],r[0]-a[0]].map(n=>Math.max(0,n)*k+'px').join(' ')+')';V={x:L[0],y:L[1],z:L[2],a,k,pr,nx,ny};vooPoe();q.hidden=false;guiasVe();return true}
function vooPoe(){if(!V)return;guiasVe();const [f,c,g]=$('#voo').children,ox=V.x-V.a[0],oy=V.y-V.a[1];const W=S.l*V.z,H=S.a*V.z,ex=V.nx>1?ox-W:ox,ey=V.ny>1?oy-H:oy,EW=W*V.nx,EH=H*V.ny;c.style.transform='translate('+ex*V.k+'px,'+ey*V.k+'px) scale('+V.z*V.k+')';
 for(const q of [f,g])if(q.width!==V.a[2]||q.height!==V.a[3]){q.width=V.a[2];q.height=V.a[3]}
 const x=f.getContext('2d');x.clearRect(0,0,f.width,f.height);x.fillStyle='#000';x.fillRect(ex-1,ey-1,EW+2,EH+2);for(let i=0;i<V.nx;i++)for(let j=0;j<V.ny;j++)xadrez(x,ex+i*W,ey+j*H,W,H,casaX(V.pr,V.z,1),V.pr);linhasV(g,ox,oy,W,H,ex,ey,EW,EH)}
/* o fundo do que é vazio, igual ao do motor: a mesma cor no canto, o mesmo tamanho */
const casaX=(p,z,n)=>{const t=[16,8,4,2][p.fundo]||16;return p.fundoZoom?Math.max(t*z,1):z>1?Math.max(1,Math.floor(t*n/z+.5))*z:t*n};
let xadP=null;
function xadrez(x,X,Y,W,H,n,p){const k=p.fundo1+p.fundo2;if(!xadP||xadP.k!==k){const c=E('canvas');c.width=c.height=2;const g=c.getContext('2d');g.fillStyle=p.fundo1;g.fillRect(0,0,2,2);g.fillStyle=p.fundo2;g.fillRect(1,0,1,1);g.fillRect(0,1,1,1);xadP={k,c}}
 const s=x.imageSmoothingEnabled,q=x.createPattern(xadP.c,'repeat');x.imageSmoothingEnabled=false;q.setTransform(new DOMMatrix([n,0,0,n,X,Y]));x.fillStyle=q;x.fillRect(X,Y,W,H);x.imageSmoothingEnabled=s}
/* grade, linhas entre os pixels e eixo da simetria enquanto a câmera anda */
function linhasV(c,ox,oy,W,H,EX,EY,EW,EH){const x=c.getContext('2d'),p=V.pr,z=V.z;x.clearRect(0,0,c.width,c.height);
 const cor=(h,a)=>'rgba('+[1,3,5].map(i=>parseInt(h.slice(i,i+2),16)).join()+','+Math.max(0,Math.min(255,a))/255+')',x0=Math.max(0,ox),y0=Math.max(0,oy),x1=Math.min(c.width,ox+W),y1=Math.min(c.height,oy+H);
 const g=(gx,gy,w,h,s)=>{if(x1<=x0||y1<=y0)return;x.fillStyle=s;const pw=w*z,ph=h*z,mx=((gx%w)+w)%w*z,my=((gy%h)+h)%h*z;for(let i=Math.ceil((x0-ox-mx)/pw);ox+mx+i*pw<x1;i++)x.fillRect(Math.round(ox+mx+i*pw),y0,1,y1-y0);for(let i=Math.ceil((y0-oy-my)/ph);oy+my+i*ph<y1;i++)x.fillRect(x0,Math.round(oy+my+i*ph),x1-x0,1);x.fillRect(Math.round(ox+W)-1,y0,1,y1-y0);x.fillRect(x0,Math.round(oy+H)-1,x1-x0,1)};
 if(S.gradePixel&&z>2)g(0,0,1,1,cor(p.corPixel,p.autoPixel?Math.min(255,p.forcaPixel*(z-2)/14):p.forcaPixel));
 const [gx,gy,gw,gh]=p.grade;if(S.grade&&gw*z>2&&gh*z>2){const a=p.autoGrade?Math.min(255,p.forcaGrade*(gw+gh)*z/64):p.forcaGrade;if(a>8)g(gx,gy,gw,gh,cor(p.corGrade,a))}
 const m=p.sim&64?16:p.sim,ex=Math.round(ox+p.simX*z),ey=Math.round(oy+p.simY*z);if(m){if(m&49&&p.simX>0){x.fillStyle=m&16?'#0f0':p.corGrade;x.fillRect(ex,EY,1,EH)}x.fillStyle=x.strokeStyle=p.corGrade;if(m&50&&p.simY>0)x.fillRect(EX,ey,EW,1);if(m&12){x.save();x.beginPath();x.rect(EX,EY,EW,EH);x.clip();x.beginPath();const d=EW+EH;if(m&4){x.moveTo(ex-d,ey+d);x.lineTo(ex+d,ey-d)}if(m&8){x.moveTo(ex-d,ey-d);x.lineTo(ex+d,ey+d)}x.stroke();x.restore()}}}
let vooR=0;const vooPede=()=>{if(!vooR)vooR=requestAnimationFrame(()=>{vooR=0;vooPoe()})};
/* mx, my: ponto que não sai do lugar quando o zoom acerta o número inteiro */
function vooFim(mx,my){if(!V)return;const v=V,z=nivel(v.z),x0=v.x,y0=v.y,z0=v.z,x1=Math.round(mx-(mx-v.x)*z/v.z),y1=Math.round(my-(my-v.y)*z/v.z),t0=performance.now(),D=Math.abs(z-z0)<1e-6?0:110;
 const lim=(p,t,a,l)=>Math.max(a-t+Math.min(t,40),Math.min(a+l-Math.min(t,40),p)),xf=lim(x1,S.l*z,v.a[0],v.a[2]),yf=lim(y1,S.a*z,v.a[1],v.a[3]);
 const anda=()=>{if(V!==v)return;const t=D?Math.min(1,(performance.now()-t0)/D):1,e=1-(1-t)*(1-t);v.z=z0+(z-z0)*e;v.x=x0+(xf-x0)*e;v.y=y0+(yf-y0)*e;vooPoe();if(t<1)return requestAnimationFrame(anda);const L=J('camera',z,Math.round(xf),Math.round(yf));if(L){v.x=L[0];v.y=L[1];v.z=L[2];vooPoe()}const c=CAM[S.id]||(CAM[S.id]={});Object.assign(c,{k:v.a[2]+','+v.a[3],z:v.z,x:(v.a[0]+v.a[2]/2-v.x)/v.z,y:(v.a[1]+v.a[3]/2-v.y)/v.z,fit:0});setTimeout(()=>{if(V===v){V=null;$('#voo').hidden=true;ult='';olha();if(FT)fatVe(true)}},130)};anda()}
/* ---------- barra de informações ---------- */
let INF={},infR=0;
function info(p,t){if(p){naTela.L=null;const L=J('lugar');if(!L)return;const x=Math.floor((p[0]-L[0])/L[2]),y=Math.floor((p[1]-L[1])/L[2]);if(t===1)INF.de=[x,y];INF.x=x;INF.y=y;INF.anda=t!==2&&!!INF.de;INF.cor=UTF8ToString(P('pixel',x,y))}if(!infR)infR=requestAnimationFrame(()=>{infR=0;infoVe()})}
const FORMAS=new Set('line,rectangle,filled_rectangle,ellipse,filled_ellipse,rectangular_marquee,elliptical_marquee,slice,gradient'.split(','));
function infoVe(){const q=$('#info');if(q.hidden||!S.docs||!S.l){q.replaceChildren();return}const L=J('lugar')||[0,0,1,0,0,0,0],o=[],i=(n,t)=>o.push('<span>'+ic(n)+t+'</span>');if(INF.x!=null)i('icon_pos',INF.x+' '+INF.y);if(INF.x!=null&&!INF.anda)o.push('<span><u class="'+(INF.cor?'':'vazia')+'"></u>'+(INF.cor||'vazio')+'</span>');
 if(INF.anda&&INF.de&&FORMAS.has(S.ferramenta)){const w=INF.x-INF.de[0],h=INF.y-INF.de[1];i('icon_start',INF.de.join(' '));i('icon_size',Math.abs(w)+1+' '+(Math.abs(h)+1));if(S.ferramenta==='line'||S.ferramenta==='gradient')i('icon_angle',(Math.atan2(-h,w)*180/Math.PI).toFixed(1));else if(w&&h){const g=(a,b)=>b?g(b,a%b):a,a=Math.abs(w)+1,b=Math.abs(h)+1,m=g(a,b);o.push('<span>'+a/m+':'+b/m+'</span>')}}
 else if(L[5]>0)i('icon_selsize',L[5]+' '+L[6]+' em '+L[3]+' '+L[4]);if(B&&BL.on&&INF.x!=null)i('blocos',Math.floor(INF.x/B.tw)+' '+Math.floor(INF.y/B.th));
 o.push('<span class="fim">'+ic('icon_size')+S.l+' '+S.a+'</span>');if(S.quadros>1)i('icon_frame',S.quadro+'/'+S.quadros);i('lupa',Math.round((V?V.z:L[2])*100)+'%');q.innerHTML=o.join('');const u=q.querySelector('u');if(u&&INF.cor)u.style.background=INF.cor}
/* ---------- toque ---------- */
const palco=$('#palco'),cv=$('#canvas');let zoomTela=1;
const pos=e=>{const r=cv.getBoundingClientRect();return [Math.round((e.clientX-r.left)*Module.telaL/r.width),Math.round((e.clientY-r.top)*Module.telaA/r.height)]};
const vibra=()=>{try{navigator.vibrate&&navigator.vibrate(12)}catch(e){}};
const DEDOS=new Map();let G=null,ultT={t:0,x:0,y:0};
/* balde no desenho todo: troca a cor em todas as camadas de uma vez */
let BD=0;const baldeP=(t,p)=>{if(t===1){BD=0;NADA=0;if(S.ferramenta!=='paint_bucket'||!LAY.balde||P('onde',p[0],p[1])!==1)return false;const L=J('lugar');if(!L||!S.cor)return false;BD=1;P('baldet',Math.floor((p[0]-L[0])/L[2]),Math.floor((p[1]-L[1])/L[2]),S.cor,LAY.balde,S.tolerancia||0);setTimeout(()=>{ult='';olha()},120);return true}if(!BD)return false;if(t===2)BD=0;return true};
let NADA=0;Module.baldeVazio=()=>{NADA=1;dica('Toque em cima de uma cor do desenho',2000)};
const ptr=(t,p,b,pr,cn)=>{if(LQ)return lqP(t,p);p=naGuia(t,p,b,pr,cn);if(!p)return;if(!G||G.onde===1)info(p,t);return b!==2&&(tocaB(t,p)||baldeP(t,p)||degP(t,p))||P('ponteiro',t,p[0],p[1],b,pr||1,cn?1:0,0)};
cv.addEventListener('pointerdown',e=>{e.preventDefault();e.stopImmediatePropagation();if(falhou||!S)return;P('dedo',1);try{cv.setPointerCapture(e.pointerId)}catch(x){}fechaSolto();const p=pos(e);DEDOS.set(e.pointerId,{p,x:e.clientX,y:e.clientY});
 if(DEDOS.size===1&&MIRA&&P('onde',p[0],p[1])===1){G={id:e.pointerId,p,mira:1,dedos:1,t0:performance.now(),andou:0,onde:1};return}
 if(DEDOS.size===1){const onde=P('onde',p[0],p[1]),caneta=e.pointerType==='pen',rato=e.pointerType==='mouse';ptr(0,p,0,e.pressure,caneta);
  G={id:e.pointerId,p,x:e.clientX,y:e.clientY,t0:performance.now(),onde,caneta,b:e.button===2?2:1,baixo:false,dedos:1,ini:p};
  if(caneta||rato){ptr(1,p,G.b,e.pressure,caneta);G.baixo=true}
  else G.lg=setTimeout(()=>{if(!G||G.baixo||G.dedos>1)return;G.longo=true;vibra();if(onde===1){BL.on&&B?pegaB(G.p):pegaCor(G.p)}else{ptr(1,G.p,2);ptr(2,G.p,2);setTimeout(olha,120)}},onde===1?520:480)}
 else if(G&&!G.caneta){clearTimeout(G.lg);G.dedos=Math.max(G.dedos,DEDOS.size);if(G.baixo&&!G.solto){G.solto=true;ptr(2,G.p,G.b);if(G.onde===1&&performance.now()-G.tb<260&&!(BL.on&&B&&BL.nada)&&!NADA)manda('Undo')}G.mira=0;if(G.dedos===2&&!G.base)G.andou=0;baseia()}},true);
/* recomeça a conta sempre que entra ou sai um dedo, senão a câmera pula */
function baseia(){if(DEDOS.size<2)return;if(V)V={...V};const [a,b]=[...DEDOS.values()];G.base={d:Math.max(20,Math.hypot(a.x-b.x,a.y-b.y)),mx:(a.p[0]+b.p[0])/2,my:(a.p[1]+b.p[1])/2,v:V&&{x:V.x,y:V.y,z:V.z},z:(S.zoom||1000)/1000};G.mxu=G.base.mx;G.myu=G.base.my}
cv.addEventListener('pointermove',e=>{e.preventDefault();e.stopImmediatePropagation();const D=DEDOS.get(e.pointerId);if(!D||!G)return;const p=pos(e);D.p=p;D.x=e.clientX;D.y=e.clientY;
 if(DEDOS.size===1&&G.dedos===1&&e.pointerId===G.id){if(G.longo)return;
  if(G.mira){const k=.75;moveMira((p[0]-G.p[0])*k,(p[1]-G.p[1])*k);G.p=p;G.andou+=1;return}
  if(S.ferramenta==='hand'&&G.onde===1&&!G.caneta&&e.pointerType!=='mouse'){clearTimeout(G.lg);if(!V){if(!vooAbre())return;G.v0={x:V.x-G.p[0],y:V.y-G.p[1]};G.mao=1}V.x=p[0]+G.v0.x;V.y=p[1]+G.v0.y;G.mxu=p[0];G.myu=p[1];vooPede();return}
  if(G.onde===4&&!G.baixo){if(!G.anda&&Math.abs(e.clientX-G.x)<7)return;clearTimeout(G.lg);G.anda=true;P('desliza',p[0]-G.p[0]);G.p=p;return}
  if(!G.baixo){if(Math.hypot(e.clientX-G.x,e.clientY-G.y)<7)return;clearTimeout(G.lg);ptr(1,G.p,G.b);G.baixo=true;G.tb=performance.now()}
  const ev=e.getCoalescedEvents?e.getCoalescedEvents():[];(ev.length?ev:[e]).forEach(x=>ptr(0,pos(x),0,x.pressure,G.caneta));G.p=p}
 else if(DEDOS.size>=2&&G.base){const [a,b]=[...DEDOS.values()],mx=(a.p[0]+b.p[0])/2,my=(a.p[1]+b.p[1])/2,d=Math.hypot(a.x-b.x,a.y-b.y);const dx=Math.round(mx-G.base.mx),dy=Math.round(my-G.base.my);G.andou+=Math.abs(dx)+Math.abs(dy);if(Math.abs(d-G.base.d)>14)G.andou+=99;
  if(G.andou<10*dpr())return;
  if(G.onde===1){if(!V&&!G.semVoo){if(vooAbre())baseia();else G.semVoo=1;if(!G.semVoo)return}
   if(V){const B0=G.base,f=d/B0.d;let z=B0.v.z;if(G.zz||Math.abs(f-1)>.05){if(!G.zz){G.zz=1;B0.d=d}z=Math.max(1/16,Math.min(64,B0.v.z*d/B0.d))}V.z=z;V.x=mx-(B0.mx-B0.v.x)*z/B0.v.z;V.y=my-(B0.my-B0.v.y)*z/B0.v.z;G.mxu=mx;G.myu=my;vooPede();info()}
   else{let z=0;const f=G.base.z*d/G.base.d;if(Math.abs(d/G.base.d-1)>.08||G.zz){z=nivel(f);G.zz=1;if(z===G.uz)z=0;else G.uz=z}P('vista',Math.round(mx),Math.round(my),dx,dy,z);G.base.mx+=dx;G.base.my+=dy}}
  else{G.ry=(G.ry||0)+dy;const q=26*dpr();if(Math.abs(G.ry)>q){P('roda',Math.round(mx),Math.round(my),0,G.ry>0?-1:1);G.ry=0}G.base.mx=mx;G.base.my=my}}},true);
const nivel=f=>f>=1?Math.min(64,Math.round(f)):1/Math.min(16,Math.round(1/f));
/* tela inteira redesenhada assim que a mão para: nenhum pedaço velho fica para trás */
let tRef;const refaz_=()=>{clearTimeout(tRef);tRef=setTimeout(()=>{if(G||V||DEDOS.size)return refaz_();if(S.docs)P('refaz')},260)};
function solta(e){e.preventDefault();e.stopImmediatePropagation();const D=DEDOS.get(e.pointerId);if(!D)return;DEDOS.delete(e.pointerId);refaz_();if(e.pointerType==='touch'&&!DEDOS.size)setTimeout(()=>{if(!DEDOS.size)P('dedo',0)},30);if(!G)return;const g=G;
 if(DEDOS.size){baseia();return}clearTimeout(g.lg);G=null;if(V)vooFim(g.mxu,g.myu);const dt=performance.now()-g.t0;
 if(g.dedos>1){if(e.type!=='pointercancel'&&GE().dedos&&g.andou<10*dpr()&&dt<420){if(g.dedos===2){if(S.desfaz){manda('Undo');dica('Desfeito',900)}}else if(S.refaz){manda('Redo');dica('Refeito',900)}}setTimeout(olha,60);return}
 if(g.mira){setTimeout(olha,60);return}
 if(g.mao||g.longo||g.anda){setTimeout(olha,60);return}
 if(e.type==='pointercancel'){if(g.baixo){ptr(2,g.p,g.b);if(g.onde===1&&!(BL.on&&B&&BL.nada)&&!NADA)manda('Undo')}return}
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
/* se a pessoa fechou o teclado, tocar de novo no campo do motor abre outra vez */
let altM=innerHeight,largM=innerWidth;addEventListener('resize',()=>{if(innerWidth!==largM){largM=innerWidth;altM=innerHeight}else altM=Math.max(altM,innerHeight)});
palco.addEventListener('pointerup',()=>{if(S.escreve&&tecOn&&innerHeight>altM-90){tec.blur();tec.focus({preventScroll:true})}},true);
tec.addEventListener('keydown',e=>{const k={Backspace:0,Enter:1,Escape:2,ArrowLeft:3,ArrowRight:4,Tab:5}[e.key];if(k!=null){e.preventDefault();P('tecla',P('codigo',k),k===1?13:k===0?8:0,0);setTimeout(olha,120)}e.stopPropagation()});
/* o motor escuta o teclado na página inteira e engole as teclas: com um campo em foco ou uma janela aberta, elas não chegam até ele */
['keydown','keypress','keyup'].forEach(t=>document.addEventListener(t,e=>{const x=e.target;if(x.closest&&x.closest('input,textarea,select')||!$('#folha').hidden){if(t==='keydown'&&e.key==='Enter'&&!e.isComposing&&x.matches&&x.matches('input.bus'))x.blur();e.stopPropagation()}}));
/* número: o toque já seleciona tudo, para digitar por cima */
document.addEventListener('focusin',e=>{const x=e.target;if(x.inputMode==='numeric')setTimeout(()=>{if(document.activeElement===x)x.select()},60)});
/* o motor pede uma janela da casca no lugar da dele */
Module.pedeJanela=(n,id)=>{if(n==='ajustes'){setTimeout(guardaAjustes,60);return 1}if(!S.docs)return 0;setTimeout(()=>{Q=J('quadros');if(!Q)return;if(n==='camada')camadaF(Q.cam_at);else if(n==='quadro')quadroF(Q.q_at);else if(n==='cel')celF();else etiq(id?Q.et.find(x=>x.id===id):undefined)},30);return 1};
/* ---------- arquivos ---------- */
const tipoDe=n=>n.split('.').pop().toLowerCase();
async function guarda(){if(!S.docs)return false;const o=D[S.id];if(!o||!o.ref||o.novo){manda('SaveFileAs');return false}const b=$('#bg');b.disabled=true;let bom=false;try{await grava(o);o.conv='';o.rasc=false;dica('Guardado');bom=true;foraP(true)}catch(e){if(e)dica(e.message||String(e),4200)}ult='';olha();return bom}
/* o motor escreve no disco da memória; daqui os bytes vão para o Kothyn, que guarda a versão anterior antes */
function pede(p,copia){return new Promise((ok,no)=>{const n=++nGrava;GRAVA[n]=r=>r?ok():no(Error('O editor não conseguiu escrever o arquivo.'));P('grava',p,copia?1:0,n)})}
const quando=p=>{try{return +FS.stat(p).mtime}catch(e){return 0}};
async function grava(o){try{FS.unlink(o.p)}catch(e){}await pede(o.p,false);if(!quando(o.p))throw Error('Nada foi guardado.');let r;try{r=await PAI.salva({ref:o.ref,nome:o.nome,bytes:FS.readFile(o.p)})}catch(e){naoFoi();throw e}if(r&&r.nome){o.nome=r.nome;o.ref=r.ref}P('limpo');guardaAjustes()}
/* não chegou ao celular: conta como não guardado, avisa ao sair e fica no rascunho */
const naoFoi=()=>{P('sujo');ult='';setTimeout(()=>{olha();rascunho()},250)};
const QUER=new Map(); /* caminhos que o próprio motor vai escrever */
async function vigia(){for(const [p,q] of QUER){const m=quando(p);if(!m||S.janela&&Date.now()-q.t<600)continue;QUER.delete(p);SALVA_=1;try{const o=D[q.doc]||{},r=await PAI.salva({ref:o.novo?'':o.ref,nome:q.nome,bytes:FS.readFile(p),copia:q.copia,onde:true});if(!q.copia){if(o.novo)PAI.rascunho(o.ref,null);D[q.doc]={ref:r.ref,nome:r.nome||q.nome,p};P('limpo')}dica('Guardado: '+(r&&r.nome||q.nome),3000)}catch(e){if(!q.copia)naoFoi();if(e)dica(e.message||String(e),4200)}SALVA_=0;ult='';olha()}for(const [p,q] of QUER)if(Date.now()-q.t>90000)QUER.delete(p)}
const TEMPL={Palette:1};
const TIT={'Save Copy As':'Exportar','Save As':'Guardar como','Save File':'Guardar','Open Sprite':'Abrir desenho','Open':'Abrir','Load Palette':'Abrir paleta','Save Palette':'Guardar paleta','Load .msk File':'Abrir seleção','Save .msk File':'Guardar seleção','Select JSON File':'Dados em JSON','Select Texture File':'Imagem da folha de sprites'};
async function escolheArquivo(tit,ini,exts,salvar,tam){const orig=tit;tit=TIT[tit]||tit;const lista=exts.split(/[,;]/).filter(Boolean);
 if(!salvar){const r=await PAI.escolhe(tit,exts);if(!r)return '';const p='/projeto/'+r.nome.replace(/[\/\\]/g,'_');let b=new Uint8Array(r.bytes);if(tipoDe(p)==='pixil'){b=await dePixil(b);const q=p.replace(/\.pixil$/i,'.aseprite');FS.writeFile(q,b);return '1|'+q}FS.writeFile(p,b);return '1|'+p}
 const o0=D[S.id],base=(o0&&/^Save/.test(orig)?o0.nome:ini.split('/').pop()||'desenho').replace(/\.[^.]*$/,'')||'desenho',jaE=tipoDe(ini);
 return new Promise(ok=>{let ext=lista.includes(jaE)?jaE:lista.includes('aseprite')?'aseprite':lista[0],esc_=1;folha(tit,d=>{const i=E('input','bus');i.value=base;i.setAttribute('aria-label','Nome do arquivo');const lab=E('p','','Formato'),g=E('div','gr'),r=rol(d);
   const NOMES={aseprite:'Com camadas (.aseprite)',ase:'Com camadas (.ase)',png:'PNG, imagem',gif:'GIF, animado',webp:'WebP',jpg:'JPG, sem transparência',bmp:'BMP',ico:'Ícone',tga:'TGA',pcx:'PCX',gpl:'Paleta GPL',pal:'Paleta PAL',json:'JSON'};
   const ord=['aseprite','png','gif','webp','ase','bmp','jpg','ico','tga','pcx'];const ls=[...ord.filter(x=>lista.includes(x)),...lista.filter(x=>!ord.includes(x)&&x!=='jpeg')];
   const bot=ls.map(x=>{const b=E('button','b','<span>'+esc(NOMES[x]||x.toUpperCase())+'</span>');b.onclick=()=>{ext=x;ve()};b.dataset.x=x;return b});const ve=()=>bot.forEach(b=>b.setAttribute('aria-pressed',b.dataset.x===ext));g.append(...bot);ve();
   const nada=E('p','','');nada.style.margin='14px 0 8px';r.append(E('p','','Nome'),i,Object.assign(lab,{style:'margin:14px 0 8px'}),g);
   if(tam){nada.textContent='Tamanho';const t=E('div','gr');const v=[1,2,4,8].map(n=>{const b=E('button','b',n+'x, '+S.l*n+' por '+S.a*n);b.onclick=()=>{esc_=n;w()};b.dataset.n=n;return b});const w=()=>v.forEach(b=>b.setAttribute('aria-pressed',+b.dataset.n===esc_));t.append(...v);w();r.append(nada,t)}
   const b=E('button','b bt p','Continuar');b.onclick=()=>{const n=(i.value.trim().replace(/[\/\\:*?"<>|]/g,'_')||'desenho')+'.'+ext;const p='/saida/'+n;try{FS.unlink(p)}catch(e){}QUER.set(p,{doc:S.id,nome:n,copia:!!tam||!/ase|png|gif|bmp|jpg|webp|tga|pcx|ico/.test(ext)||!/^Save (As|File)$/.test(orig),t:Date.now()});FOLHA.fim=null;fechaFolha(true);ok(esc_+'|'+p)};r.append(b)});
  FOLHA.fim=()=>ok('')})}
/* ajustes e pincéis próprios */
function guardaAjustes(){try{P('config');const o={};const anda=(d,n)=>{if(n>5)return;for(const f of FS.readdir(d)){if(f[0]==='.'&&f!=='.config')continue;const p=d+'/'+f,s=FS.stat(p);if(FS.isDir(s.mode))anda(p,n+1);else if(s.size<200000&&!/\.log$/.test(f))o[p]=em64(FS.readFile(p))}};anda('/casa',0);PAI.guardaAjustes(JSON.stringify(o))}catch(e){}}
/* rascunho: uma cópia fora do projeto, a cada minuto com mudança */
const ultR={};
async function rascunho(){if(falhou||!S.docs||!S.mod||S.janela||G)return;const o=D[S.id],p='/saida/rascunho.aseprite';if(!o)return;try{await pede(p,true);const b=FS.readFile(p),h=b.length+':'+b.slice(-64).join();if(h!==ultR[o.ref]){ultR[o.ref]=h;PAI.rascunho(o.ref,b,o.nome)}}catch(e){}}
setInterval(()=>{if(!Module.dorme)rascunho()},45000);
/* saiu do app ou apagou a tela: guarda o rascunho na hora */
document.addEventListener('visibilitychange',()=>{if(document.hidden&&!Module.dorme&&!falhou){rascunho();gravaG();gravaS();gravaR();guardaAjustes()}});
setInterval(()=>{if(document.hidden||falhou||!FER.length||Module.dorme)return;if(!G)olha();vigia();cabe();const o=D[S.id];PAI.vivo(S.docs&&o?o.ref:'')},450);
/* janela do editor maior que a tela: abre espaço até caber, sem cortar */
function cabe(){let f=1;if(S.janela){const l=P('janela',0),a=P('janela',1);const w=palco.clientWidth*dpr(),h=palco.clientHeight*dpr();f=Math.min(2.6,Math.max(1,(l+4)/w,(a+4)/h));if(f<1.02)f=1}if(Math.abs(f-zoomTela)>.02&&(f>zoomTela||!S.janela)){zoomTela=f;mede()}if(S.janela&&!G)P('ajeita')}
function mede(){const w=palco.clientWidth,h=palco.clientHeight;if(!w||!h)return;Module.telaL=Math.round(w*dpr()*zoomTela);Module.telaA=Math.round(h*dpr()*zoomTela);if(Module.acorda)Module.acorda();claK='';if(S.docs)classica()}
new ResizeObserver(mede).observe(palco);mede();
/* ---------- .pixil (pixilart) vira .aseprite, com camadas e quadros ---------- */
/* o que um .aseprite mais novo tem e este motor não guardaria */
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

flutMonta();alavMonta();setInterval(mesaTic,160);addEventListener('resize',()=>{if(!$('#folha').hidden)cxF()});
