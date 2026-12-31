# Copie les visages du programme (face-bitmaps.h) dans l'interface (visages.js).
# Copies the robot faces into the app. Usage: python tools/extract-faces.py
import re,base64,json,os
T=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','')
s=open(T+'firmware/sesame-spider/face-bitmaps.h').read()
d={}
for m in re.finditer(r'epd_bitmap_(\w+)\s*\[\]\s*PROGMEM\s*=\s*\{(.*?)\};',s,re.S):
    b=bytes(int(x,16) for x in re.findall(r'0x[0-9a-fA-F]{2}',m[2])); assert len(b)==1024,(m[1],len(b))
    d[m[1]]=b
names=re.findall(r'X\((\w+)\) *\\?\n',s[:s.index('#undef X')])
out={}
for n in dict.fromkeys(names):
    f=[]
    for i in range(6):
        k=n if i==0 else f'{n}_{i}'
        if k not in d: break
        f.append(base64.b64encode(d[k]).decode())
    if f: out['default' if n=='defualt' else n]=f
print({k:len(v) for k,v in out.items()})
open(T+'android-app/app/src/main/assets/www/visages.js','w',encoding='utf-8').write('// Les vrais visages du programme du robot (face-bitmaps.h), 128 x 64 points.\nconst VISAGES = '+json.dumps(out,separators=(',',':'))+';\n')
