"""Move a sanitized history page into one LVGL display without blocking frames."""
import asyncio
import struct
from chat_history import read_history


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
        owner = live.service._routable() if mode == 'live' and live.service else None
        key = (ticket, chat, mode, owner)
        if self.active != key:
            self.close()
            self.active = key
            if mode == 'demo':
                return self.send(pipe, ticket, self.demo if chat == 'pod' and self.demo else -3)
            if not owner:
                return self.send(pipe, ticket, -2)
            task = asyncio.wait_for(read_history(live.service, {'chat': chat}), 18)
            self.job = asyncio.run_coroutine_threadsafe(task, live.loop)
        if self.job and self.job.done():
            try:
                rows = self.job.result().get('messages', -1)
            except Exception:
                rows = -1
            self.job = None
            if live.service and live.service._routable() is owner:
                self.send(pipe, ticket, rows)
