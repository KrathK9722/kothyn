#!/usr/bin/env python3
# Troca as cores da pele padrão do LibreSprite pelas do Kothyn, sem mexer nos desenhos.
import re,os
from PIL import Image
B=os.path.dirname(os.path.abspath(__file__)); D=B+'/fonte/data/skins/default'; S=B+'/dados/skins/default'
P=[(0,(0x15,0x19,0x1c)),(31,(0x1d,0x21,0x25)),(58,(0x2c,0x31,0x36)),(70,(0x37,0x3d,0x43)),(107,(0x4a,0x52,0x59)),(140,(0x7a,0x86,0x8e)),(175,(0xa9,0xb4,0xbb)),(255,(0xe8,0xee,0xf1))]
def cinza(l):
    for (a,x),(b,y) in zip(P,P[1:]):
        if l<=b: k=(l-a)/(b-a); return tuple(round(m+(n-m)*k) for m,n in zip(x,y))
def cor(r,g,b):
    l=round(.3*r+.59*g+.11*b)
    if max(r,g,b)-min(r,g,b)<=26: return cinza(l)
    if (r,g,b) in((255,255,125),(255,255,124)): return (0xbf,0xe3,0xf2)
    if (r,g,b) in((0,153,219),(51,153,255),(3,141,206)): return (0x7f,0xa9,0xbd)
    return (r,g,b)
im=Image.open(D+'/sheet.png').convert('RGBA'); px=im.load()
for y in range(im.height):
    for x in range(im.width):
        r,g,b,a=px[x,y]
        if a: px[x,y]=cor(r,g,b)+(a,)
# desenhos que eram pretos sobre cinza claro: aqui o fundo é escuro, então clareiam
CL=[(240,12,12,108),(276,36,12,24),(264,12,12,12),(264,36,12,12),(144,192,48,13),(32,64,40,24),(99,148,42,57)]
for x0,y0,w,h in CL:
    for y in range(y0,y0+h):
        for x in range(x0,x0+w):
            r,g,b,a=px[x,y]
            if a and max(r,g,b)<=0x3d: px[x,y]=(0xa9,0xb4,0xbb,a)
im.save(S+'/sheet.png')
FIX={'selected':'#BFE3F2','hot_face':'#4A5259','desktop':'#23272B','link_text':'#BFE3F2','link_hover':'#E8EEF1','button_normal_text':'#E8EEF1','button_hot_text':'#E8EEF1','button_selected_text':'#BFE3F2','button_selected_face':'#16303C',
'menuitem_highlight_text':'#BFE3F2','menuitem_highlight_face':'#16303C','menuitem_hot_text':'#E8EEF1','window_titlebar_face':'#23272B','window_face':'#2C3136','background':'#23272B','textbox_face':'#1D2125','face':'#2C3136','editor_face':'#1D2125','editor_sprite_border':'#15191C','editor_sprite_bottom_border':'#15191C',
'listitem_normal_face':'#23272B','listitem_selected_face':'#16303C','listitem_selected_text':'#BFE3F2','slider_empty_text':'#E8EEF1','slider_full_face':'#7FA9BD','slider_full_text':'#10222B','slider_empty_face':'#373D43','tab_normal_text':'#A9B4BB','tab_active_text':'#BFE3F2','workspace':'#1D2125',
'tooltip_text':'#16303C','tooltip_face':'#BFE3F2','timeline_normal':'#2C3136','timeline_normal_text':'#E8EEF1','timeline_hover':'#373D43','timeline_hover_text':'#E8EEF1','timeline_active':'#7FA9BD','timeline_active_text':'#10222B','timeline_active_hover':'#BFE3F2','timeline_active_hover_text':'#10222B','timeline_clicked':'#BFE3F2','timeline_clicked_text':'#10222B','timeline_padding':'#23272B','menuitem_normal_face':'#2C3136','menuitem_normal_text':'#E8EEF1','text':'#E8EEF1','textbox_text':'#E8EEF1','flag_active':'#F2B59B','status_bar_text':'#A9B4BB','status_bar_face':'#23272B','filelist_selected_row_face':'#16303C','disabled':'#7A868E','popup_window_border':'#4A5259'}
def troca(m):
    i,v=m.group(1),m.group(2)
    if i in FIX: n=FIX[i]
    else: n='#%02x%02x%02x'%cor(int(v[1:3],16),int(v[3:5],16),int(v[5:7],16))
    return '<color id="%s" value="%s"'%(i,n)
t=open(D+'/skin.xml').read(); t=re.sub(r'<color id="(\w+)"\s+value="(#\w{6})"',troca,t); open(S+'/skin.xml','w').write(t)
