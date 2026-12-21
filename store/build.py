"""Build the public files in a clean tree. No workspace files go into the image."""
import base64, hashlib, io, itertools, json, lzma, re, struct, subprocess, tarfile, tempfile, zlib
from pathlib import Path
from pages import pages
src=Path(__file__).resolve().parent
repo=src.parent
out=repo/'.tools'/'shop'
out.mkdir(parents=True,exist_ok=True)
categories=['Strumenti','Classici','Azione','Rompicapo','Avventure']
def rle(data):
    runs=[]
    for word,seq in itertools.groupby(struct.iter_unpack('<H',data)):
        count=sum(1 for _ in seq)
        runs.append(struct.pack('<HH',count,word[0]))
    return b''.join(runs)

def thumbnail(data):
    def chunk(t,x):return struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x))
    buf=bytearray()
    for i,(v,) in enumerate(struct.iter_unpack('<H',data[:4104])):
        if not i%76:buf.append(0)
        buf.extend([v>>11<<3,(v>>5&63)<<2,(v&31)<<3])
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',76,27,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(buf))+chunk(b'IEND',b'')

with tempfile.TemporaryDirectory() as d:
    subprocess.run(['cc','-I',repo/'scripts',src/'assets.c','-lm','-o',d+'/export'],check=True)
    stream=io.BytesIO(subprocess.check_output([d+'/export']))
# The C exporter uses the original Arcade enum order. Catalog order is independent.
artwork={}
for key in ('tris eco labirinto coppie luci riflessi orbita scudo rimbalzo corsie '
            'spilli anelli nodi memoria solitario sonar bosco laguna cosmo lucciole slalom totem').split():
    size=120656
    artwork[key]=stream.read(size)
    assert len(artwork[key])==size
for key in ('timer','cronometro','volume','voce','focus','contatore','ritmo',''):
    artwork[key]=stream.read(4104)
    assert len(artwork[key])==4104
assert not stream.read()
catalog=bytearray(b'PODCAT01')
illustrated=bytearray(b'PODCAT02')
items=[]
files={}
def game_source(source):
    # One top-level helper per block. Dependencies precede their callers.
    base=(src/'apps/base.lua').read_text()
    blocks=re.split(r'(?m)^local function ',base)
    for block in reversed(blocks[1:]):
        name=block.split('(',1)[0]
        if re.search(r'\b'+name+r'\b',source):
            source='local function '+block+source
    return '\n'.join(s.strip() for s in (blocks[0]+source).splitlines()
                     if s.strip() and not s.lstrip().startswith('--'))+'\n'

legacy=(src/'catalog.tsv').read_text().splitlines()
new=(src/'engine2.tsv').read_text().splitlines()
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['cc','-I',repo/'scripts',src/'next.c','-lm','-o',d+'/export'],check=True)
    stream=io.BytesIO(subprocess.check_output([d+'/export']))
    for row in new:
        artwork[row.split('|')[0]]=stream.read(2*(76*27+234*234+8*16*16))
    assert not stream.read()
for line in legacy+new:
    v2=line in new
    key,name,cat,tip,*versions=line.split('|')
    version=int(versions[0]) if versions else 1
    assert len(versions)<=1 and 1<=version<=9999 and cat in ('0','1','2','3','4')
    assert re.fullmatch('[a-z0-9-]{1,15}',key) and not key.startswith('usb-')
    assert re.fullmatch('[ -~]{1,23}',name) and re.fullmatch('[ -~]{1,63}',tip)
    assert key not in [row['id'] for row in items]
    game=cat!='0' and key!='ritmo'
    asset=src/'art'/(key+'.rgb565')
    art=asset.read_bytes() if asset.exists() else artwork.get(key,artwork[''])
    assert len(art)==117712 if v2 else len(art) in (4104,120656)
    files[key+'.png']=thumbnail(art)
    path=src/'apps'/(key+'.lua')
    if not path.exists():path=repo/'scripts/lua'/(key+'.lua')
    if v2:
        text=(src/'engine2/core.lua').read_text()+'\n'+(src/'engine2'/(key+'.lua')).read_text()
    else:
        text=game_source(path.read_text()) if game else '\n'+path.read_text()
    code=text.encode()
    assert len(code)<=(32768 if v2 else 4096),(key,len(code))
    body=code+rle(art)
    size=124+len(body)
    assert size<131072
    head=struct.pack('<16s24s64s5I',key.encode(),name.encode(),tip.encode(),version,int(cat),size,len(code),len(art)//2)
    assert len(head)==124
    data=head+body
    digest=hashlib.sha256(data).digest()
    catalog+=head+digest
    cover=rle(art[:4104])
    illustrated+=head+digest+struct.pack('<I',len(cover))+cover
    path='v1/'+digest.hex()+'.pod'
    files[path]=data
    items.append(dict(id=key,name=name,category=categories[int(cat)],description=tip,version=version,
                      size=size,url=path,sha256=digest.hex()))
    if len(items)==len(legacy):
        files['v1/catalog.pod']=bytes(catalog)
        files['v1/illustrated.pod']=bytes(illustrated)
assert 1<=len(legacy)<=48 and len(items)<=64
files['v1/catalog2.pod']=bytes(catalog)
files['v1/illustrated2.pod']=bytes(illustrated)
files['v1/catalog.json']=json.dumps(items,ensure_ascii=False,indent=2).encode()
files.update(pages(illustrated,items))
files['index.html']=(src/'index.html').read_text().replace('COUNT',str(len(items))).encode()
files['health.txt']=b'musePOD store v1\n'
archive=io.BytesIO()
with tarfile.open(fileobj=archive,mode='w') as bundle:
    for name,data in files.items():
        assert name=='index.html' or re.fullmatch(r'(?:v1/)?[a-z0-9-]+\.(?:png|pod|json|txt)',name)
        entry=tarfile.TarInfo(name)
        entry.size=len(data)
        bundle.addfile(entry,io.BytesIO(data))
        target=out/name
        target.parent.mkdir(exist_ok=True)
        target.write_bytes(data)
# Keep the Dockerfile small when Coolify passes it as a base64 command argument.
encoded=base64.b64encode(lzma.compress(archive.getvalue(),check=lzma.CHECK_CRC32)).decode()
docker=['FROM python:3.13-alpine AS unpack','RUN mkdir -p /srv/store']
for i in range(0,len(encoded),50000):
    docker.append("RUN echo '"+encoded[i:i+50000]+"' >> /tmp/site.b64")
docker+=["RUN base64 -d /tmp/site.b64 > /tmp/site.tar.xz && python -m tarfile -e /tmp/site.tar.xz /srv/store && test -s /srv/store/v1/illustrated.pod",
         "FROM nginx:alpine","COPY --from=unpack /srv/store /srv/store",
         """RUN echo 'server { listen 80; root /srv/store; server_tokens off; add_header Cache-Control "no-cache"; add_header X-Content-Type-Options nosniff; location / { try_files $uri $uri/ =404; } }' > /etc/nginx/conf.d/default.conf""","EXPOSE 80"]
(out.parent/'shop.Dockerfile').write_text('\n'.join(docker)+'\n')
print(len(items),'packages',sum(row['size'] for row in items),'bytes. Largest',max(row['size'] for row in items),'Dockerfile',len(encoded))
