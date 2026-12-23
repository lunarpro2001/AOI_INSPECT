"""Compile the supplied data tables. No JS/HTML engine is used."""
import json
import re
import sys
from pathlib import Path

html = Path(sys.argv[1]).read_text(encoding='utf-8')
data = json.JSONDecoder().raw_decode(html.split('const UI_DATA = ',1)[1])[0]
out = []
emit = out.append

def section(key):
    return html.split("const "+key+" = ",1)[1].split(';\n',1)[0]

def q(s):
    return 'L'+json.dumps(s or "",ensure_ascii=False)

def menu(nodes, depth=0):
    count = 0
    for n in nodes:
        i = n.get('id',0)
        title = n.get('text','')
        ko = data['koMenu'].get(str(i),'')
        if ko:
            key = re.search(r'&([a-zA-Z])',title)
            if key:
                ko += '(&'+key[1].upper()+')'
            if '\t' in title:
                ko += '\t'+title.split('\t')[1]
        emit(f'{{{depth},{i},{q(title)},{q(ko)}}},')
        count += bool(i) + menu(n.get('children',[]),depth+1)
    return count

emit('const MenuItem menu_items[] = {')
assert menu(data['menu']) == 82
emit('{-1}};')
emit('const Toolbar toolbar[] = {')
buttons = 0
for line in section('TOOLBAR_ITEMS').splitlines():
    if '{' not in line:
        continue
    props = dict(re.findall(r'(\w+): "?([^",}]+)',line))
    i = int(props.get('id','-1' if 'grip' in props else '0'))
    buttons += i>0
    emit('{%d,%s,%s,%s,%s},' % (i, q(props.get('l1')),q(props.get('l2')),
        q(props.get('l1r') or props.get('l2r')), q(data['tips'].get(str(i),props.get('l1')))))
assert buttons==33
emit('{-2}};')
emit('const Link subdialogs[] = {')
for a,b,c in re.findall(r'"(\d+):(\d+)":\s*(\d+)',section('SUB_DLG_MAP')):
    emit('{'+','.join([a,b,c])+'},')
emit('{0}};')
emit('const Link commands[] = {')
for a,b in re.findall(r'(\d+):\s*(\d+)',section('CMD_TO_DLG')):
    emit('{'+a+',0,'+b+'},')
emit('{0}};')
emit('const Tab tabs[10] = {')
for name,num in re.findall(r'label: "(.*?)", id: (\d+)',section('CTRL_TABS')):
    emit('{'+num+','+q(name)+'},')
emit('};')
emit('const Mode modes[20]={')
for m in data['teachModes']:
    fields = [q(m['name'])]
    for k in ('rows','units'):
        fields.append('{'+','.join(map(q,(m[k]+['']*3)[:3]))+'}')
    for k in ('shown','hidden','disabled'):
        fields.append('{'+','.join(map(str,m.get(k,[])+[0]))+'}')
    emit('{'+','.join(fields)+'},')
emit('};')
emit('const wchar_t *ko_defects[8]={'+','.join(map(q,data['koDefects']))+'};')
emit('const Control controls[]={')
index = []
offset = 0
for info in data['index']:
    i = info['id']
    dlg = data['dlgs'][str(i)]
    ctls = dlg['ctls']
    index.append('{%d,%d,%d,%d,%d,%s},'%(i,dlg['w'],dlg['h'],offset,len(ctls),q(dlg['title'])))
    offset += len(ctls)
    for c in ctls:
        emit('{%d,CT_%s,%d,%d,%d,%d,%s},'%(c['id'],c['k'].upper(),c['x'],c['y'],c['w'],c['h'],q(c['t'])))
emit('};')
assert len(index)==159
emit('const Template templates[159]={\n'+'\n'.join(index)+'\n};')
print(f"Catalog: {len(index)} dialogs, {offset} controls, {buttons} toolbar actions")
Path(sys.argv[2]).write_text('\n'.join(out)+'\n',encoding='utf-8')

