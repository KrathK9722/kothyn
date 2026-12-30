#!/usr/bin/env python3
# Faz a fonte em pixel do Korite (dados/fonts/font.ttf e casca/korite.woff2) a partir de ase1.pcx do LibreSprite,
# e desenha os acentos do português, que o original não tem. 1 pixel da letra = 1/8 do tamanho da fonte.
import os,sys
from PIL import Image
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
B=os.path.dirname(os.path.abspath(__file__)); im=Image.open(B+'/fonte/data/fonts/ase1.pcx').convert('RGB'); U=128
G={}
for i in range(224):
    x0,y0=1+(i%16)*11,1+(i//16)*11; w=0
    while x0+w<im.width and im.getpixel((x0+w,y0))!=(255,255,0): w+=1
    G[chr(32+i)]=(w,[(x,y) for y in range(7) for x in range(w) if im.getpixel((x0+x,y0+y))==(255,255,255)])
def mostra(c): w,p=G[c]; return '\n'.join(''.join('#' if (x,y) in p else '.' for x in range(w)) for y in range(min([q[1] for q in p]+[0]),max([q[1] for q in p]+[6])+1))
if '-v' in sys.argv:
    for c in 'HAgpaeiocu': print(c); print(mostra(c))
MARCA={'´':['.#','#.'],'`':['#.','.#'],'^':['.#.','#.#'],'~':['.#..#','#.##.'],'¨':['#.#']}
def poe(novo,base,m):
    w,p=G[base]; 
    if base=='i': p=[q for q in p if q[1]>=min(y for x,y in p)+2]
    t=min(y for x,y in p); a=MARCA[m]; lw=max(x for x,y in p)-min(x for x,y in p)+1; o=min(x for x,y in p)+(lw-len(a[0])+1)//2; d=max(0,-o)
    q=[(x+d,y) for x,y in p]+[(o+d+x,t-1-len(a)+y) for y,l in enumerate(a) for x,c in enumerate(l) if c=='#']; G[novo]=(max(w+d,max(x for x,y in q)+2),q)
for n,b,m in zip('áàâãäéèêëíìîïóòôõöúùûüÁÀÂÃÄÉÈÊËÍÌÎÏÓÒÔÕÖÚÙÛÜñÑ','aaaaaeeeeiiiiooooouuuuAAAAAEEEEIIIIOOOOOUUUUnN','´`^~¨´`^¨´`^¨´`^~¨´`^¨´`^~¨´`^¨´`^¨´`^~¨´`^¨~~'): poe(n,b,m)
for n,b in (('ç','c'),('Ç','C')):
    w,p=G[b]; y=max(q[1] for q in p); c=max(1,(max(x for x,_ in p))//2); G[n]=(w,p+[(c,y+1),(c-1 if c>1 else c,y+2)])
base=max(y for x,y in G['H'][1])+1
G['…']=(6,[(0,base-1),(2,base-1),(4,base-1)]); G['–']=G['-']; G['—']=G['-']; G['•']=(4,[(0,2),(1,2),(0,3),(1,3)]); G['“']=G['”']=G['"']; G['‘']=G['’']=G["'"]; G['×']=G['x']; G['\u200b']=(0,[])
fb=FontBuilder(8*U,isTTF=True); nomes=['.notdef']+['u%04X'%ord(c) for c in G]; fb.setupGlyphOrder(nomes); fb.setupCharacterMap({ord(c):'u%04X'%ord(c) for c in G})
def desenha(p):
    pen=TTGlyphPen(None); usado=set()
    for x,y in sorted(p,key=lambda q:(q[1],q[0])):
        if (x,y) in usado: continue
        n=1
        while (x+n,y) in p: n+=1
        usado|={(x+k,y) for k in range(n)}; a,b,t,f=x*U,(x+n)*U,(base-y)*U,(base-y-1)*U
        pen.moveTo((a,f)); pen.lineTo((a,t)); pen.lineTo((b,t)); pen.lineTo((b,f)); pen.closePath()
    return pen.glyph()
gl={'.notdef':desenha([])}; mt={'.notdef':(4*U,0)}
for c,(w,p) in G.items(): n='u%04X'%ord(c); gl[n]=desenha(p); mt[n]=((w+(0 if c==' ' or not p or max(x for x,y in p)<w-1 else 1))*U,min([x for x,y in p] or [0])*U)
fb.setupGlyf(gl); fb.setupHorizontalMetrics(mt); fb.setupHorizontalHeader(ascent=8*U,descent=-2*U); fb.setupNameTable({'familyName':'Korite Pixel','styleName':'Regular','copyright':'Letras de ase1.pcx, do LibreSprite (GPLv2); acentos do Kothyn.'}); fb.setupOS2(sTypoAscender=8*U,sTypoDescender=-2*U,usWinAscent=8*U,usWinDescent=2*U); fb.setupPost(); fb.save(B+'/dados/fonts/font.ttf')
from fontTools.ttLib import TTFont
f=TTFont(B+'/dados/fonts/font.ttf'); f.flavor='woff2'; f.save(B+'/casca/korite.woff2'); print(len(G),'letras, linha de base',base,os.path.getsize(B+'/casca/korite.woff2'))
