"""Synchronize the profile over the paired Muse's existing Gadget session."""
import asyncio
import io
import re
import time
import uuid

from PIL import Image, ImageOps
from musegadget.link_client import HttpStream
from motion import EDGE, KINDS, av, check_clip, display_rgb

LIMIT = 4 * 1024 * 1024
IDENTITY = '/api/gadget/identity'


def media_path(images, theme):
    if not isinstance(images, dict): return None
    for mode in (theme, 'light' if theme == 'dark' else 'dark'):
        path = images.get(mode)
        if (isinstance(path, str) and len(path) < 512 and
                re.fullmatch(r'/api/gadget/identity/avatar\?[!-~]+', path)
                and not any(c in path for c in '"\\#')):
            return path
    return None


def still_path(avatar, theme='dark'):
    images = avatar.get('image')
    if images is None: return None
    path = media_path(images, theme)
    if not path: raise ValueError('Invalid avatar path')
    options = avatar.get('still_renditions') or {}
    sizes = [n for n in options.get('sizes', []) if type(n) is int and 1 <= n <= 2048]
    for fmt in ('webp', 'jpeg'):
        if sizes and fmt in options.get('formats', []):
            size = min((n for n in sizes if n >= EDGE), default=max(sizes))
            return f'{path}&size={size}&format={fmt}'
    return path


async def picture(link, path):
    # request() decodes JSON. Use the SDK's binary reader on the Gadget service.
    stream = HttpStream(LIMIT)
    stream_id = None

    def open_stream():
        nonlocal stream_id
        message = link._transport.encrypt_http_request(
            'GET', path, b'', service='gadget', headers=link._http_headers())
        stream_id = message.stream_id
        link._streams[stream_id] = stream
        return message

    try:
        await link._send_complete(open_stream)
        await stream.ready
        if stream.status != 200:
            return stream.status, None
        data = bytearray()
        async for part in stream:
            if len(data) + len(part) > LIMIT:
                raise ValueError('Avatar too large')
            data.extend(part)
        return stream.status, data
    finally:
        stream.close()
        if stream_id is not None:
            link._streams.pop(stream_id, None)
            if not stream.ended and not stream.reset_requested and link._running:
                await link._send_complete(lambda: link._transport.encrypt_reset(
                    stream_id, service='gadget', reason='avatar closed'))


def panel(data):
    with Image.open(io.BytesIO(data), formats=('JPEG', 'PNG', 'WEBP')) as src:
        if max(src.size) > 4096 or getattr(src, 'is_animated', False):
            raise ValueError('Unsupported avatar')
        image = ImageOps.contain(ImageOps.exif_transpose(src).convert('RGBA'),
                                 (EDGE, EDGE), Image.Resampling.LANCZOS)
    canvas = Image.new('RGB', (EDGE, EDGE))
    canvas.paste(image, ((EDGE-image.width)//2, (EDGE-image.height)//2), image)
    return display_rgb(canvas)


class Avatar:
    def __init__(self):
        self.owner = self.loader = None
        self.lock = asyncio.Lock()
        self.clear()

    def clear(self):
        if self.loader: self.loader.cancel()
        self.loader = self.ppm = self.revision = None
        self.name = self.color = ''
        self.crop = None
        self.generation = uuid.uuid4().hex
        self.clips, self.paths = {}, {}
        self.state = 'loading'
        self.next_check = 0
        self.theme = 'dark'

    async def load_clips(self, service, link, generation):
        by_path = {}
        for kind, path in self.paths.items():
            if generation != self.generation or service._routable() is not link: return
            if kind in self.clips: continue
            try:
                if path not in by_path:
                    status, data = await asyncio.wait_for(picture(link, path), 16)
                    if status != 200: continue
                    await asyncio.to_thread(check_clip, data)
                    by_path[path] = bytes(data)
                if generation != self.generation or service._routable() is not link: return
                self.clips = {**self.clips, kind: by_path[path]}
            except Exception:
                continue  # Keep the still and any other usable clips.

    async def sync(self, service, force=False, theme='dark', animate=True):
        async with self.lock:
            link = service._routable() if service else None
            if link is not self.owner:
                self.clear()
                self.owner = link
            if not link:
                return dict(avatar='offline')
            check = force or self.theme != theme or time.monotonic() >= self.next_check
            if check:
                try:
                    state = await asyncio.wait_for(self.fetch(link, force, theme), 18)
                except Exception:
                    state = 'error'
                if link is not service._routable():
                    self.clear()
                    self.owner = None
                    return dict(avatar='offline')
                self.state = state
                self.next_check = time.monotonic() + {'pending':6, 'error':30}.get(state, 60)
            if (animate and av and self.state == 'ready' and len(self.clips)<len(self.paths)
                    and (not self.loader or (check and self.loader.done()))):
                self.loader = asyncio.create_task(self.load_clips(service, link, self.generation))
            return dict(avatar=self.state, available=self.ppm is not None, name=self.name,
                        color=self.color, theme=self.theme, generation=self.generation,
                        clips=list(self.clips), total=len(self.paths),
                        loading=bool(self.loader and not self.loader.done()))

    async def fetch(self, link, force, theme):
        reply = await link.request('GET', IDENTITY, headers=link._http_headers(), service='gadget')
        if reply['status'] in (403, 404):
            self.clear()
            return 'unsupported'
        if not reply['ok'] or reply['response'].get('ok') is not True:
            return 'error'
        info = reply['response']['result']
        avatar = info.get('avatar') or {}
        path = still_path(avatar, theme)
        name, color = info.get('name'), avatar.get('chat_theme_color')
        videos = avatar.get('video_variants') or {}
        paths = {}
        for kind in KINDS:
            source = avatar.get('call_idle_videos') if kind=='call_idle' else videos.get(kind)
            if url := media_path(source, theme):
                paths[kind] = url
        if not path:
            self.clear()
            return 'missing'
        key = (info.get('updated_ms'), path, theme, paths)
        if not force and key[0] and key == self.revision and self.ppm:
            return 'ready'
        status, data = await picture(link, path)
        if status == 202:
            return 'pending'
        if status != 200:
            return 'error'
        rgb = await asyncio.to_thread(panel, data)
        self.clear()
        self.ppm, self.paths, self.theme = rgb, paths, theme
        self.crop = (avatar.get('call_idle_videos') or {}).get(theme+'_display_crop')
        self.name = ''.join(c for c in name if c.isprintable()).strip()[:64] if isinstance(name,str) else ''
        self.color = color if isinstance(color,str) and re.fullmatch('#[0-9a-fA-F]{6}', color) else ''
        self.revision = key
        return 'ready'
