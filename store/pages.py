"""Generate matching POD and web pages from the same versioned catalog."""
import hashlib, json, struct, sys
from pathlib import Path

def pages(data, items):
    revision = hashlib.sha256(data).digest()[:8]
    groups = [[] for _ in range(7)]
    pos = 8
    for item in items:
        art, = struct.unpack_from('<I', data, pos + 120)
        category, = struct.unpack_from('<I', data, pos + 108)
        length, = struct.unpack_from('<I', data, pos + 156)
        end = pos + 160 + length
        assert data[pos+124:pos+156].hex() == item['sha256']
        entry = data[pos:end], item
        groups[0].append(entry)
        groups[category+1].append(entry)
        if art == 58856:
            groups[6].append(entry)
        pos = end
    assert pos == len(data)
    for group, rows in enumerate(groups):
        for start in range(0, max(1, len(rows)), 10):
            batch = rows[start:start+10]
            name = f'v1/p{group}-{start//10}'
            header = b'PODPAGE1' + bytes([group, start, len(rows), len(batch)]) + revision
            yield name+'.pod', header + b''.join(record for record, _ in batch)
            page = dict(group=group, start=start, total=len(rows), revision=revision.hex(),
                        items=[{k:item[k] for k in ('id','name','category','description','size')}
                               for _, item in batch])
            yield name+'.json', json.dumps(page, ensure_ascii=False).encode()

if __name__ == '__main__':
    root = Path(sys.argv[1])
    for name, content in pages((root/'v1/illustrated2.pod').read_bytes(),
                               json.loads((root/'v1/catalog.json').read_bytes())):
        (root/name).write_bytes(content)
