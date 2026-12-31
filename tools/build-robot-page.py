# Assemble l'interface (android-app + web) en une seule page compressée, écrite dans firmware/sesame-spider/page-sesame.h
# Rebuilds the robot's web page from the app sources. Usage: python tools/build-robot-page.py
import re,base64,gzip,hashlib,os
T=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','')
W=T+'android-app/app/src/main/assets/www/';X=T+'web/'; r=lambda f:open(f,encoding='utf-8').read()
css=re.sub(r'url\((polices/[^)]+)\)',lambda m:'url(data:font/woff2;base64,'+base64.b64encode(open(W+m[1],'rb').read()).decode()+')',r(W+'style.css'))+r(X+'avance.css')
h=r(W+'index.html').replace('<link rel="stylesheet" href="style.css">','<link rel="icon" href="data:,"><style>'+css+'</style>')
h=h.replace('<script src="demo.js"></script>','<script>'+r(X+'pont-web.js')+'</script>').replace('<script src="appli.js"></script>','<script src="appli.js"></script>\n<script>'+r(X+'avance.js')+'</script>')
h=re.sub(r'<script src="([^"]+)"></script>',lambda m:'<script>'+r(W+m[1])+'</script>',h)
assert 'src="' not in h and h.count('</script>')==h.count('<script>')
z=gzip.compress(h.encode(),9,mtime=0); tag=hashlib.sha256(z).hexdigest()[:16]
out='#pragma once\n// Page du robot, compressée. Fabriquée par tools/build-robot-page.py à partir des sources de l\'appli : ne pas modifier ici.\n#include <Arduino.h>\nstatic const char PAGE_VERSION[] = "\\"%s\\"";\nstatic const uint8_t page_sesame[] PROGMEM = {\n%s\n};\n'%(tag,',\n'.join(','.join(map(str,z[i:i+32])) for i in range(0,len(z),32)))
open(T+'firmware/sesame-spider/page-sesame.h','w',encoding='utf-8').write(out); print(len(h),len(z),tag)
