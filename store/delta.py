"""Fit Coolify's command limit while retaining a self-contained offline Dockerfile.
First deploy the seed Dockerfile, then the delta. Only public Store files qualify.
"""
import base64, hashlib, io, lzma, re, tarfile
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'.tools'
def read(name):
    docker=(out/name).read_text()
    raw=base64.b64decode(''.join(re.findall("RUN echo '([A-Za-z0-9+/=]+)' >> /tmp/site.b64",docker)),validate=True)
    with tarfile.open(fileobj=io.BytesIO(raw),mode='r:xz') as tar:
        files={}
        for entry in tar:
            assert entry.isfile() and re.fullmatch(r'index.html|(?:v1/)?[a-z0-9-]+\.(?:png|pod|json|txt)',entry.name)
            files[entry.name]=tar.extractfile(entry).read()
    return docker,raw,files

old,archive,base=read('shop-pre-engine.Dockerfile')
current,_,files=read('shop.Dockerfile')
# Regenerate the page slices inside the builder to avoid shipping duplicate records.
files={k:v for k,v in files.items() if not re.fullmatch(r'v1/p\d-\d\.(pod|json)',k)}
assert all(name in files or name.endswith('.pod') for name in base)
for key in ('v1/catalog.pod','v1/illustrated.pod'):
    assert files[key]==base[key]
name='base-'+hashlib.sha256(archive).hexdigest()+'.xz'
separator='FROM nginx:alpine'
copy='RUN cp /tmp/site.tar.xz /srv/store/'+name+'\n'
seed=old.replace(separator,copy+separator)
(out/'shop-seed.Dockerfile').write_text(seed)
delta=io.BytesIO()
with tarfile.open(fileobj=delta,mode='w') as bundle:
    for key,data in files.items():
        if base.get(key)==data:continue
        part=tarfile.TarInfo(key)
        part.size=len(data)
        bundle.addfile(part,io.BytesIO(data))
        base[key]=data
assert all(base[key]==data for key,data in files.items())
# Keep the second archive below Coolify's command limit. Use a single-quoted
# literal per chunk and avoid dollar expansion in both Coolify and Docker.
compressed=lzma.compress(delta.getvalue(),check=lzma.CHECK_CRC32,preset=9)
encoded=base64.b85encode(compressed).decode().replace('$',':')
assert "'" not in encoded and '\\' not in encoded
assert base64.b85decode(encoded.replace(':','$'))==compressed
header=current.split("RUN echo '",1)[0]
tail=current[current.index('RUN base64 -d'):].replace('base64 -d /tmp/site.b64',
    """python -c 'import base64,sys;sys.stdout.buffer.write(base64.b85decode(sys.stdin.read().replace(":",chr(36))))' < /tmp/site.b85""")
generator=base64.b64encode(Path(__file__).with_name('pages.py').read_bytes()).decode()
tail=tail.replace(separator,"RUN echo '"+generator+"' | base64 -d | python - /srv/store\n"+separator)
sha=hashlib.sha256(archive).hexdigest()
header+=('ADD https://store-pod.pubblica.app/'+name+' /srv/store/'+name+'\n'
    'RUN cd /srv/store && echo "'+sha+'  '+name+'" | sha256sum -c - && chmod 644 '+name+
    ' && python -m tarfile -e '+name+' /srv/store\n')
for i in range(0,len(encoded),50000):
    header+="RUN printf '%s' '"+encoded[i:i+50000]+"' >> /tmp/site.b85\n"
(out/'shop-delta.Dockerfile').write_text(header+tail)
print('Seed',len(seed),'delta',len(header+tail),name)
assert max(len(seed),len(header+tail))<96000
