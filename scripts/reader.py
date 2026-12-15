"""Move a sanitized history page into one LVGL display without blocking frames."""
import asyncio
import struct
from chat_history import read_history
import cloud_client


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
            if len(text) > 4095:
                text = text[:4092].decode('utf-8', 'ignore').encode('utf-8') + b'...'
            pipe.write(struct.pack('>BH', row['role'] == 'user', len(text)) + text)

    def poll(self, pipe, state, live, mode):
        ticket, chat, _, _ = state
        if not ticket:
            self.close()
            return
        ai = mode.startswith('ai-') and chat == 'pod'
        owner = live.service._routable() if (mode=='live' or mode.startswith('ai-')) and not ai and live.service else None
        key = (ticket, chat, mode, owner)
        if self.active != key:
            self.close()
            self.active = key
            if mode == 'demo':
                return self.send(pipe, ticket, self.demo if chat == 'pod' and self.demo else -3)
            if not ai and not owner:
                return self.send(pipe, ticket, -2)
            job = asyncio.to_thread(cloud_client.call,'history') if ai else read_history(live.service, {'chat': chat})
            task = asyncio.wait_for(job, 18)
            self.job = asyncio.run_coroutine_threadsafe(task, live.loop)
        if self.job and self.job.done():
            try:
                rows = self.job.result().get('messages', -1)
            except Exception:
                rows = -1
            self.job = None
            if ai or (live.service and live.service._routable() is owner):
                self.send(pipe, ticket, rows)
