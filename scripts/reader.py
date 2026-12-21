"""Move a sanitized history page into one LVGL display without blocking frames."""
import asyncio
import struct
from chat_history import read_history
import cloud_client


async def combined_history(service):
    jobs = [asyncio.to_thread(cloud_client.call, 'history', {'all': True})]
    if service and service._routable():
        jobs.append(read_history(service, {'chat': 'pod'}))
    results = await asyncio.gather(*jobs, return_exceptions=True)
    pages = [r['messages'] for r in results if isinstance(r, dict) and 'messages' in r]
    if not pages:
        return {}
    return {'messages': sorted((m for page in pages for m in page), key=lambda m: m.get('at') or 0)}


class Reader:
    def __init__(self):
        self.active = self.job = None
        self.demo = []

    def close(self):
        if self.job:
            self.job.cancel()
        self.active = self.job = None

    @staticmethod
    def send(pipe, ticket, rows):
        if isinstance(rows, int):
            pipe.write(f'pod_history {ticket} {rows}\n'.encode())
            return
        rows = rows[-20:]
        pipe.write(f'pod_history {ticket} {len(rows)}\n'.encode())
        for row in reversed(rows):
            text = row['text'].replace('\0', '').encode('utf-8')
            provider = row.get('model','').replace('\0','').encode()[:27].decode('utf8','ignore').encode()
            prefix = provider+b'\0' if provider else b''
            limit = 4095-len(prefix)
            if len(text) > limit:
                text = text[:limit-3].decode('utf-8', 'ignore').encode('utf-8') + b'...'
            flags = int(row['role']=='user') | (128 if provider else 0)
            pipe.write(struct.pack('>BH', flags, len(prefix)+len(text)) + prefix + text)

    def poll(self, pipe, state, live, mode):
        ticket, chat, _, _ = state
        if not ticket:
            self.close()
            return
        connected = mode=='live' or mode.startswith('ai-')
        owner = live.service._routable() if connected and live.service else None
        key = (ticket, chat, mode, owner)
        if self.active != key:
            self.close()
            self.active = key
            if mode == 'demo':
                return self.send(pipe, ticket, self.demo if chat == 'pod' and self.demo else -3)
            if not connected or (chat!='pod' and not owner):
                return self.send(pipe, ticket, -2)
            job = combined_history(live.service) if chat=='pod' else read_history(live.service, {'chat': chat})
            task = asyncio.wait_for(job, 18)
            self.job = asyncio.run_coroutine_threadsafe(task, live.loop)
        if self.job and self.job.done():
            try:
                rows = self.job.result().get('messages', -1)
            except Exception:
                rows = -1
            self.job = None
            if (live.service._routable() if live.service else None) is owner:
                self.send(pipe, ticket, rows)
