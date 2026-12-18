import re,os,sys
import xml.etree.ElementTree as ET
sys.stdout.reconfigure(encoding='utf-8')
base='reference/SmartTube/common/src/main/res/'
def load(p):
    d={}
    for e in ET.parse(p).getroot():
        if e.tag=='string': d[e.get('name')]=''.join(e.itertext())
    return d
def norm(s): return re.sub(r'[\s.…:!?]+$','',s.strip()).lower().replace('ё','е')
ru=load(base+'values-ru/strings.xml')
inv={}
for k,v in ru.items(): inv.setdefault(norm(v),k)
ours=open('C:/Users/alex/AppData/Local/Temp/claude/s/269701518840/scratchpad/ru.txt',encoding='utf-8').read().split('\n')
miss=[o for o in ours if norm(o) not in inv and not re.match(r'^[kg]:',o)]
print(len(ours)-len(miss)-sum(1 for o in ours if re.match(r'^[kg]:',o)),'matched;',len(miss),'missing')
print('\n'.join(miss))
