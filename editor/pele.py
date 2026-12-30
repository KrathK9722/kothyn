#!/usr/bin/env python3
# Pele do Korite: a pele "classic" do LibreSprite (Ilija Melentijevic e David Capello) com as cores do Kothyn.
import re,os
from PIL import Image
B=os.path.dirname(os.path.abspath(__file__)); D=B+'/fonte/data/skins/classic'; S=B+'/dados/skins/default'
h=lambda s:tuple(int(s[i:i+2],16) for i in (1,3,5))
MOLD={(0,0,0):'#0E1113',(255,255,255):'#87959E',(198,198,198):'#414A51',(124,145,157):'#34454F',(125,146,158):'#34454F',(173,202,222):'#5F8293',(120,96,80):'#7FA9BD',(149,129,116):'#7FA9BD',(100,84,96):'#23272B',(83,96,105):'#5F8293',(153,179,194):'#486270',(210,202,189):'#2C3136',(211,203,190):'#2C3136',(217,217,217):'#4A5259',(255,255,125):'#BFE3F2',(255,255,124):'#BFE3F2',(64,64,43):'#0E1113',(255,218,181):'#5F8293'}
MOLD={k:h(v) for k,v in MOLD.items()}
def ramo(l,p):
    for (a,x),(b,y) in zip(p,p[1:]):
        if l<=b: k=(l-a)/(b-a); return tuple(round(m+(n-m)*k) for m,n in zip(h(x),h(y)))
CLARO=[(0,'#E8EEF1'),(128,'#8796A0'),(255,'#23272B')]; FUNDO=[(0,'#0E1113'),(128,'#2A3035'),(255,'#87959E')]
im=Image.open(D+'/sheet.png').convert('RGBA'); px=im.load(); feito=set(); t=open(D+'/skin.xml').read()
def pinta(x0,y0,w,k,f):
    for y in range(y0,y0+k):
        for x in range(x0,x0+w):
            if (x,y) in feito or x>=im.width or y>=im.height: continue
            r,g,b,a=px[x,y]; feito.add((x,y))
            if a: px[x,y]=f(r,g,b)+(a,)
lum=lambda r,g,b:round(.3*r+.59*g+.11*b)
moldura=lambda r,g,b:MOLD.get((r,g,b)) or ramo(lum(r,g,b),FUNDO)
campo=lambda r,g,b:h('#1D2125') if (r,g,b)==(255,255,255) else moldura(r,g,b)
quente=lambda r,g,b:h('#56636C') if (r,g,b)==(255,255,255) else moldura(r,g,b)
icone=lambda r,g,b:(r,g,b) if max(r,g,b)-min(r,g,b)>60 else ramo(lum(r,g,b),CLARO)
aceso=lambda r,g,b:h('#FFFFFF') if (r,g,b)==(255,255,255) else icone(r,g,b)
n=lambda s,k:int((re.search(r'\b'+k+r'="(\d+)"',s) or [0,0])[1])
MOL=re.compile('^(button|window$|menu$|toolbutton|tab_(normal|active|bottom|filler|icon_bg)|slider|mini_slider|drop_down|colorbar_\\d|scrollbar|mini_scrollbar|transparent_scrollbar|editor_|tooltip|timeline_(normal|active|hover|active_hover|clicked|padding)|window_)')
partes=[(m[1],m[2]) for m in re.finditer(r'<part id="(\w+)"([^>]*)/>',t)]
partes.sort(key=lambda p:(not MOL.match(p[0]) and not p[0].startswith('sunken')))
for i,s in partes:
    w=n(s,'w') or n(s,'w1')+n(s,'w2')+n(s,'w3'); k=n(s,'h') or n(s,'h1')+n(s,'h2')+n(s,'h3')
    if re.match('colorbar_border|icon_(rgb|gray|black|white|transp)|warning|color_wheel',i): f=lambda r,g,b:(r,g,b)
    elif i.startswith('sunken'): f=campo
    elif MOL.match(i): f=quente if 'hot' in i and i.startswith(('button','toolbutton','drop')) else moldura
    elif re.match('icon_|flag_',i): f=lambda r,g,b:h('#E8EEF1') if (r,g,b)==(255,255,255) else icone(r,g,b)
    elif re.search('_(active|selected)$',i): f=aceso
    else: f=icone
    pinta(n(s,'x'),n(s,'y'),w,k,f)
for m in re.finditer(r'<tool id="\w+"([^>]*)/>',t): pinta(n(m[1],'x'),n(m[1],'y'),16,16,icone)
im.save(S+'/sheet.png'); im.save(B+'/casca/pele.png')
C=dict(text='#E8EEF1',disabled='#6B7780',face='#2C3136',hot_face='#414A51',selected='#BFE3F2',separator_label='#7FA9BD',background='#2C3136',desktop='#34454F',textbox_text='#E8EEF1',textbox_face='#1D2125',entry_suffix='#6B7780',link_text='#BFE3F2',link_hover='#FFFFFF',button_normal_text='#E8EEF1',button_normal_face='#414A51',button_hot_text='#FFFFFF',button_hot_face='#56636C',button_selected_text='#FFFFFF',button_selected_face='#34454F',check_hot_face='#414A51',check_focus_face='#414A51',radio_hot_face='#414A51',radio_focus_face='#414A51',
menuitem_normal_text='#E8EEF1',menuitem_normal_face='#2C3136',menuitem_hot_text='#FFFFFF',menuitem_hot_face='#414A51',menuitem_highlight_text='#FFFFFF',menuitem_highlight_face='#486270',window_face='#2C3136',window_titlebar_text='#FFFFFF',window_titlebar_face='#34454F',editor_face='#1D2125',editor_sprite_border='#000000',editor_sprite_bottom_border='#0E1113',listitem_normal_text='#E8EEF1',listitem_normal_face='#1D2125',listitem_selected_text='#FFFFFF',listitem_selected_face='#486270',slider_empty_text='#E8EEF1',slider_empty_face='#23272B',slider_full_text='#FFFFFF',slider_full_face='#5F8293',
tab_normal_text='#A9B4BB',tab_normal_face='#414A51',tab_active_text='#FFFFFF',tab_active_face='#34454F',splitter_normal_face='#34454F',scrollbar_bg_face='#0E1113',scrollbar_thumb_face='#5F8293',popup_window_border='#0E1113',tooltip_text='#16303C',tooltip_face='#BFE3F2',filelist_even_row_text='#E8EEF1',filelist_even_row_face='#1D2125',filelist_odd_row_text='#E8EEF1',filelist_odd_row_face='#23272B',filelist_selected_row_text='#FFFFFF',filelist_selected_row_face='#486270',filelist_disabled_row_text='#6B7780',workspace='#34454F',workspace_text='#E8EEF1',workspace_link='#BFE3F2',workspace_link_hover='#FFFFFF',
timeline_normal='#414A51',timeline_normal_text='#E8EEF1',timeline_hover='#4A5259',timeline_hover_text='#E8EEF1',timeline_active='#34454F',timeline_active_text='#FFFFFF',timeline_active_hover='#486270',timeline_active_hover_text='#FFFFFF',timeline_clicked='#5F8293',timeline_clicked_text='#FFFFFF',timeline_padding='#34454F',status_bar_text='#A9B4BB',status_bar_face='#34454F',flag_normal='#2C3136',flag_active='#F2B59B',flag_clicked='#34454F',select_box_ruler='#7FA9BD',select_box_grid='#64C864')
falta=[]
def troca(m):
    if m[1] not in C: falta.append(m[1]); return m[0]
    return '<color id="%s" value="%s"'%(m[1],C[m[1]])
open(S+'/skin.xml','w').write(re.sub(r'<color id="(\w+)"\s+value="(#\w{6})"',troca,t)); print('sem cor:',falta)
