"""Transfer the paired Muse's own clips to a TriviaPOD over USB."""
import argparse
from contextlib import nullcontext
import json
from pathlib import Path
import shutil
import sys
import tempfile
import time
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'sdk/esp32/tools/muse'))
import avatar_clips
import chat


def encoder():
    if path := shutil.which('ffmpeg'):
        return path
    import imageio_ffmpeg
    return imageio_ffmpeg.get_ffmpeg_exe()


def ready(board):
    deadline = time.monotonic() + 90
    while time.monotonic() < deadline:
        status = board.status()
        if not status:
            continue
        if status.get('board') != 'M5Stack TriviaPOD':
            raise RuntimeError('La porta non corrisponde a un TriviaPOD.')
        link = status['device'].get('link', {})
        if link.get('state') != 'Online' or not link.get('paired'):
            board.drain(1)
            continue
        board.write(b'w')
        board.write_line('avatar')
        state = json.loads(avatar_clips.receive(board, '@avatar ', 5))
        if state['source'] != 'personal':
            raise RuntimeError('Seleziona Settings > Avatar > My Muse sul POD.')
        if state['status'].startswith('Up to date') and state['width']:
            return
        board.drain(1)
    raise RuntimeError('Verifica che il POD sia online e il ritratto aggiornato.')


def playback(board, size):
    deadline = time.monotonic() + 20
    previous = None
    while time.monotonic() < deadline:
        board.write_line('avatar.motion')
        state = json.loads(avatar_clips.receive(board, '@avatar_motion ', 4))
        if state['running'] and state['pack_bytes'] == size:
            if previous is not None and state['ui_frames'] > previous:
                print('Riproduzione sul POD verificata.')
                return
            previous = state['ui_frames']
        board.drain(1)
    raise RuntimeError('Clip trasferite. Riproduzione non verificata. Torna al quadrante e controlla My Muse.')


def sync(port, directory, edge, fps):
    ffmpeg = encoder()
    # Windows can pulse the USB reset lines between SDK operations. Keep
    # the same open handle through the export and the final identity check.
    with chat.Board(port) as board, patch.object(chat, 'Board', lambda _: nullcontext(board)):
        ready(board)
        kinds = ['idle', 'working', 'waking']
        avatar_clips.export_clips(port, directory, kinds)
        pack = directory / 'personal.mav'
        avatar_clips.convert(directory, pack, kinds, edge, fps, ffmpeg, crf=21)
        ready(board)
        avatar_clips.install(port, pack)
        playback(board, pack.stat().st_size)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', required=True)
    parser.add_argument('--edge', type=int, choices=[160,192,224,240], default=192)
    parser.add_argument('--fps', type=int, choices=range(1,25), default=16)
    parser.add_argument('--cache', type=Path, help='Cartella privata in cui conservare le clip per un nuovo tentativo.')
    args = parser.parse_args()
    if args.cache:
        sync(args.port, args.cache, args.edge, args.fps)
    else:
        with tempfile.TemporaryDirectory(prefix='musepod-') as tmp:
            sync(args.port, Path(tmp), args.edge, args.fps)
