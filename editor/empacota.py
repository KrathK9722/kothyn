#!/usr/bin/env python3
# Junta a pasta data do editor num arquivo só: [tamanho do índice][índice JSON][bytes]
import os,json,struct,sys,zlib
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'dados'); out=sys.argv[1]
idx=[];b=b''
for d,_,fs in sorted(os.walk(R)):
    for f in sorted(fs):
        p=os.path.join(d,f); x=open(p,'rb').read(); idx.append([os.path.relpath(p,R),len(x)]); b+=x
j=json.dumps(idx,separators=(',',':')).encode(); open(out,'wb').write(struct.pack('<I',len(j))+j+b); print(out,len(idx),len(b))
