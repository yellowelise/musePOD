"""Play the profile's original MP4 clips on the simulator display."""
import asyncio
import io
import time
from functools import lru_cache

from PIL import Image, ImageDraw, ImageFilter

try:
    import av
except ImportError:
    av = None

EDGE = 466
KINDS = ('idle', 'waking', 'working', 'making_something', 'waiting_for_subagents',
         'milestone_level_up', 'connecting', 'call_idle')


def activity(event, main=False):
    payload = event.get('payload')
    if event.get('event') != 'agent.status' or not isinstance(payload, dict):
        return None
    if main and payload.get('is_thread') is not False:
        return None
    code = payload.get('activity_code')
    if not isinstance(code, str): return None
    if code in KINDS: return code
    if code in ('', 'online', 'needs_approval', 'out_of_credits'): return 'idle'
    return 'working'


def approval_pending(event, previous=False, main=False):
    payload = event.get('payload')
    if not isinstance(payload,dict) or (main and payload.get('is_thread') is not False):
        return previous
    kind = event.get('event')
    if kind == 'agent.status' and payload.get('activity_code'):
        return payload['activity_code'] == 'needs_approval'
    if kind == 'task.status':
        status = payload.get('status')
        if status == 'pending_user_confirmation': return True
        if status in ('user_confirmed','user_denied','user_rejected','completed','failed','cancelled'):
            return False
    return previous


class TurnUpdates:
    """Observe the side chat subscription already opened by send_and_wait."""
    def __init__(self, link):
        self.link, self.pose = link, 'working'
        self.approval = False

    async def subscribe_chat(self, session_id, *, opened):
        async for event in self.link.subscribe_chat(session_id, opened=opened):
            self.pose = activity(event) or self.pose
            self.approval = approval_pending(event,self.approval)
            yield event


class Presence:
    """Opt-in main chat activity. Never forward text or retain chat events."""
    def __init__(self):
        self.task = self.link = self.expiry = None
        self.pose = 'idle'
        self.approval = False
        self.connected = False

    def stop(self):
        if self.expiry: self.expiry.cancel()
        if self.task: self.task.cancel()
        self.__init__()

    def follow(self, link):
        if not link:
            self.stop()
            return
        if self.link is not link or not self.task or self.task.done():
            self.stop()
            self.link = link
            self.task = asyncio.create_task(self.listen(link))
        if self.expiry: self.expiry.cancel()
        self.expiry = asyncio.get_running_loop().call_later(50, self.stop)

    async def listen(self, link):
        try:
            async for event in link.subscribe_chat():
                if self.task is not asyncio.current_task(): return
                pose = activity(event, main=True)
                self.approval = approval_pending(event,self.approval,main=True)
                del event
                if pose:
                    self.connected, self.pose = True, pose
        except Exception:
            pass
        finally:
            if self.task is asyncio.current_task():
                self.connected, self.pose = False, 'idle'

# Leave room for the watch's white indicators, on both light and dark themes.
_shade = Image.new('L', (1, EDGE))
_shade.putdata([round(160 * max(0, 1-min(y, EDGE-1-y)/100)**2) for y in range(EDGE)])
_shade = _shade.resize((EDGE, EDGE))


def display_rgb(image):
    image.paste('black', (0, 0, EDGE, EDGE), _shade)
    return image.tobytes()


@lru_cache(maxsize=12)
def _round_mask(edge):
    # Keep the portrait's corners out of view even inside the round display.
    mask = Image.new('L', (edge, edge))
    margin = max(2, edge//50)
    ImageDraw.Draw(mask).ellipse((margin, margin, edge-1-margin, edge-1-margin), fill=255)
    return mask.filter(ImageFilter.GaussianBlur(margin/2))


def fit_avatar(rgb, percent):
    if percent == 100:
        return rgb
    edge = 2*round(EDGE*percent/200)
    inset = (EDGE-edge)//2
    portrait = Image.frombytes('RGB', (EDGE, EDGE), rgb).resize((edge, edge), Image.Resampling.BILINEAR)
    screen = Image.new('RGB', (EDGE, EDGE))
    screen.paste(portrait, (inset, inset), _round_mask(edge))
    return screen.tobytes()


def open_clip(data):
    if not av or data[4:8] != b'ftyp':
        raise ValueError('Expected MP4')
    container = av.open(io.BytesIO(data), format='mp4', options={'enable_drefs': '0'})
    try:
        stream = container.streams.video[0]
        codec = stream.codec_context
        if (codec.name not in ('h264', 'hevc', 'av1', 'vp9') or
                not 0 < min(codec.width,codec.height) <= max(codec.width,codec.height) <= 1536 or
                not 1 <= stream.frames <= 900 or not 1 <= float(stream.average_rate) <= 60):
            raise ValueError('Unsupported avatar video')
        codec.thread_count = 2
        return container, stream
    except Exception:
        container.close()
        raise


def check_clip(data):
    container, stream = open_clip(data)
    with container:
        next(container.decode(stream))


def video_image(frame, crop):
    w, h = frame.width, frame.height
    if w == h:
        frame = frame.reformat(width=EDGE, height=EDGE, format='rgb24')
    else:
        frame = frame.reformat(format='rgb24')
    plane = frame.planes[0]
    image = Image.frombytes('RGB', (frame.width, frame.height), bytes(plane), 'raw', 'RGB', plane.line_size, 1)
    if w == h: return image
    edge = min(w, h)
    x, y = (w-edge)//2, (h-edge)//2
    if isinstance(crop, dict):
        cx, cy, size = (crop.get(k) for k in ('x','y','size'))
        if all(isinstance(v,(float,int)) and 0 <= v <= 1536 for v in (cx,cy,size)):
            if size <= 1:
                size *= edge
                cx, cy = cx*w-size/2, cy*h-size/2
            if size >= 32 and cx+size <= w and cy+size <= h:
                x, y, edge = round(cx), round(cy), round(size)
    return image.crop((x,y,x+edge,y+edge)).resize((EDGE,EDGE), Image.Resampling.BILINEAR)


class Player:
    """Only one decoder and one displayed RGB frame, protected by the frame lock."""
    def __init__(self):
        self.container = self.source = self.rgb = None
        self.kind = 'still'
        self.failed = set()
        self.generation = None

    def close(self):
        if self.container is not None:
            self.container.close()
        self.container = self.source = self.rgb = self.frames = None
        self.kind = 'still'

    def frame(self, avatar, requested, now=None):
        if self.generation != avatar.generation:
            self.close()
            self.failed.clear()
            self.generation = avatar.generation
        clips = avatar.clips
        if requested not in clips or requested in self.failed:
            requested = 'idle' if requested != 'still' else 'still'
        data = clips.get(requested)
        if not data or requested in self.failed:
            self.close()
            return avatar.ppm
        now = time.monotonic() if now is None else now
        try:
            if self.source is not data or self.kind != requested:
                self.close()
                self.container, self.stream = open_clip(data)
                self.frames = self.container.decode(self.stream)
                self.kind, self.source, self.start, self.index = requested, data, now, -1
            rate = float(self.stream.average_rate)
            target = int((now-self.start)*rate) % self.stream.frames
            if target == self.index:
                return self.rgb
            if target < self.index:
                self.container.seek(0)
                self.frames = self.container.decode(self.stream)
                self.index = -1
            # Resume smoothly after a hidden tab or a slow renderer.
            if target-self.index > 6:
                target = self.index+1
                self.start = now-target/rate
            while self.index < target:
                frame = next(self.frames)
                self.index += 1
            image = video_image(frame, avatar.crop if requested=='call_idle' else None)
            self.rgb = display_rgb(image)
            return self.rgb
        except Exception:
            self.failed.add(requested)
            self.close()
            return avatar.ppm
