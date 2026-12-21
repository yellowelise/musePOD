"""Restore a pinned TriviaPOD application over USB, preserving the other partitions."""
from pathlib import Path
import hashlib
import json
import sys
import struct
import time

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root / 'lib'))
from serial.tools.list_ports import comports
from esptool.cmds import attach_flash, connect_esp, detect_flash_size, read_flash, reset_chip, run_stub, write_flash

def check(ok, message):
    if not ok:
        raise RuntimeError(message)

def restore(digest, check_only):
    mac = (root / 'board.txt').read_text().strip()
    manifest = 'lua-manifest.json' if '--lua' in sys.argv else 'manifest.json'
    if '--store' in sys.argv:
        manifest = 'store-manifest.json'
    parts = json.loads((root / manifest).read_text())['builds'][0]['parts']
    check([part['offset'] for part in parts] == [0, 65536, 118784, 131072], 'Layout non riconosciuto')
    images = []
    for part in parts:
        data = (root / Path(part['path']).name).read_bytes()
        check(hashlib.sha256(data).hexdigest() == part['sha256'], 'Backup danneggiato')
        images.append(data)
    app = images[-1]
    check(0 < len(app) <= 4194304 and hashlib.sha256(app).hexdigest() == digest, 'Versione errata')
    print('Chiudi la console USB. Collega il POD originale e tienilo collegato.')
    for _ in range(40):
        ports = [p.device for p in comports() if (p.vid,p.pid)==(0x303a,0x1001) and (p.serial_number or '').lower()==mac]
        if len(ports)==1:
            break
        time.sleep(.5)
    check(len(ports)==1, 'POD non trovato')
    with connect_esp(port=ports[0],connect_attempts=5) as rom:
        esp = rom
        try:
            check(esp.CHIP_NAME=='ESP32-S3' and bytes(esp.read_mac()).hex(':')==mac, 'POD diverso')
            check(not esp.get_secure_boot_enabled() and not esp.get_flash_encryption_enabled(), 'Configurazione cambiata')
            esp=run_stub(rom)
            attach_flash(esp)
            check(detect_flash_size(esp)=='32MB', 'Flash diversa')
            for offset,buf in zip((0,65536),images[:2]):
                check(read_flash(esp,offset,len(buf),no_progress=True)==buf, 'Bootloader o partizioni cambiati')
            ota=read_flash(esp,0x1d000,8192,no_progress=True)
            check([struct.unpack_from('<I',ota,i)[0] for i in (0,4096)]==[1,0xffffffff],
                  'Slot OTA cambiato. Nessuna scrittura.')
            if esp.flash_md5sum(0x20000,len(app))==hashlib.md5(app).hexdigest():
                print('La versione scelta e gia presente.')
            elif check_only:
                print('Controlli superati. Ripristino disponibile.')
                return
            else:
                print('Ripristino della sola applicazione. Attendi la verifica...')
                write_flash(esp,[(0x20000,app)],erase_all=False,compress=True,no_progress=True)
            check(read_flash(esp,0x20000,len(app),no_progress=True)==app, 'Verifica non riuscita. Riprova.')
            print('Firmware verificato. Il POD si riavvia.')
        finally:
            reset_chip(esp,'hard-reset')

if __name__=='__main__':
    restore(sys.argv[1], '--check' in sys.argv)
