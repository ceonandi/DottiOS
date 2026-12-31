# DottiOS image maker. Runs on a PC with Python 3, or on a phone in Pydroid 3. No extra packages needed.
#
# It takes the STOCK recovery from your own Samsung firmware, keeps Samsung's kernel and device files as they are,
# and swaps only the small start-up part for DottiOS. It writes files next to itself. It never flashes anything
# and never touches the phone's partitions.
#
# Put the AP_A135F... .tar.md5 file from the SAME firmware version that your phone runs next to this script.
# If the script asks for it, put the BL_... file of that firmware there too. It is only read, for one small file.
#
# UNTESTED: no image made by this script has been started on a real phone yet.
import base64, gzip, hashlib, io, json, os, struct, sys, tarfile, time, zlib

DEVICE = json.loads('''@@DEVICE@@''')
VERSION = 'DottiOS 0.3'
INIT_SHA = '@@SHA@@'
INIT = '''
@@INIT@@
'''


class Stop(Exception):
    """what happened | what it means | what to do"""
    def __init__(self, what, means='', do=''):
        super().__init__(what); self.means, self.do = means, do


def init_program():
    data = zlib.decompress(base64.b85decode(''.join(INIT.split())))
    if hashlib.sha256(data).hexdigest() != INIT_SHA:
        raise Stop('This script is damaged.', 'Part of the file was lost or changed while it was saved.', 'Download the script again and run the new copy.')
    return data


# ---------- LZ4, written from the public format description ----------
def unlz4(d, say=None):
    if d[:4] != b'\x04\x22\x4d\x18':
        raise Stop('The firmware file is damaged.', 'One of the packed files inside it cannot be opened.', 'Download the firmware again. Check that the download finished.')
    flg, p = d[4], 6
    if flg >> 6 != 1:
        raise Stop('The firmware is packed in an unknown way.', 'Samsung may have changed its file format.', 'Do not flash anything. Send me the name of the file.')
    size = None
    if flg & 8:
        size = struct.unpack_from('<Q', d, p)[0]; p += 8
    if flg & 1:
        p += 4
    p += 1
    out, shown = bytearray(), 0
    while True:
        n = struct.unpack_from('<I', d, p)[0]; p += 4
        if n == 0:
            break
        raw, n = n >> 31, n & 0x7fffffff
        if p + n > len(d):
            raise Stop('The firmware file is cut off.', 'The download stopped before it was complete.', 'Download it again and compare the file size with the website.')
        if raw:
            out += d[p:p + n]
        else:
            i, end = p, p + n
            while i < end:
                t = d[i]; i += 1
                k = t >> 4
                if k == 15:
                    while True:
                        b = d[i]; i += 1; k += b
                        if b != 255: break
                out += d[i:i + k]; i += k
                if i >= end:
                    break
                off = d[i] | d[i + 1] << 8; i += 2
                k = (t & 15) + 4
                if k == 19:
                    while True:
                        b = d[i]; i += 1; k += b
                        if b != 255: break
                s = len(out) - off
                if off == 0 or s < 0:
                    raise Stop('The firmware file is damaged.', 'One of the packed files inside it cannot be opened.', 'Download the firmware again. Check that the download finished.')
                if off >= k:
                    out += out[s:s + k]
                else:
                    out += (bytes(out[s:]) * (k // off + 1))[:k]
        p += n
        if flg & 16:
            p += 4
        if say and len(out) - shown > 8 << 20:
            shown = len(out); say('  unpacked %d MB' % (shown >> 20))
    if size is not None and size != len(out):
        raise Stop('The firmware file did not unpack fully.', 'Some of it is missing or damaged.', 'Download the firmware again.')
    return bytes(out)


# ---------- the small file archive the kernel starts from ----------
def cpio(files):
    o = io.BytesIO()
    def one(i, name, mode, data=b'', rmaj=0, rmin=0):
        nm = name.encode() + b'\0'
        o.write(b'070701' + b''.join(b'%08X' % v for v in (i, mode, 0, 0, 1, 0, len(data), 0, 0, rmaj, rmin, len(nm), 0)) + nm)
        o.write(b'\0' * (-o.tell() % 4)); o.write(data); o.write(b'\0' * (-o.tell() % 4))
    for i, f in enumerate(files):
        one(i + 1, *f)
    one(0, 'TRAILER!!!', 0)
    o.write(b'\0' * (-o.tell() % 512))
    return o.getvalue()


def ramdisk():
    b = io.BytesIO()
    with gzip.GzipFile(fileobj=b, mode='wb', compresslevel=9, mtime=0) as g:
        g.write(cpio([('dev', 0o40755), ('proc', 0o40755), ('sys', 0o40755), ('sd', 0o40755),
                      ('dev/console', 0o20600, b'', 5, 1), ('init', 0o100755, init_program())]))
    return b.getvalue()


# ---------- Android boot image, header version 2 ----------
HEAD = '<8s10I16s512s32s1024sIQIIQ'      # 1660 bytes

def parse(img):
    if img[:8] != b'ANDROID!':
        raise Stop('The recovery inside this firmware is not in the normal format.', 'The file is from another kind of phone, or it is damaged.', 'Check that the file name contains A135F, then download it again.')
    f = struct.unpack_from(HEAD, img)
    k = dict(zip('magic ksize kaddr rsize raddr ssize saddr tags page version osver name cmd id extra dosize dooff hsize dsize daddr'.split(), f))
    if k['version'] != 2:
        raise Stop('This recovery uses format %d, and I only know format 2.' % k['version'], 'The firmware is from another phone or a different Android version.', 'Do not flash anything. Use the firmware with the same build number as your phone.')
    page = k['page']
    if page not in (2048, 4096):
        raise Stop('This recovery has an unexpected layout.', 'It is probably from another phone.', 'Check that the file name contains A135F.')
    at, parts = page, {}
    for name, n in (('kernel', k['ksize']), ('ramdisk', k['rsize']), ('second', k['ssize']), ('dtbo', k['dosize']), ('dtb', k['dsize'])):
        if at + n > len(img):
            raise Stop('The recovery is cut off.', 'Part of the firmware file is missing.', 'Download the firmware again.')
        parts[name] = img[at:at + n]
        at += (n + page - 1) // page * page
    return k, parts


def build(k, parts, tail):
    page, names = k['page'], ('kernel', 'ramdisk', 'second', 'dtbo', 'dtb')
    h = hashlib.sha1()
    for n in names:
        if n in ('dtbo', 'dtb') and not parts[n]:
            continue
        h.update(parts[n]); h.update(struct.pack('<I', len(parts[n])))
    pages = lambda b: (len(b) + page - 1) // page
    dooff = (1 + pages(parts['kernel']) + pages(parts['ramdisk']) + pages(parts['second'])) * page if parts['dtbo'] else 0
    head = struct.pack(HEAD, b'ANDROID!', len(parts['kernel']), k['kaddr'], len(parts['ramdisk']), k['raddr'], len(parts['second']), k['saddr'], k['tags'], page, 2,
                       k['osver'], k['name'], k['cmd'], h.digest().ljust(32, b'\0'), k['extra'], len(parts['dtbo']), dooff, 1660, len(parts['dtb']), k['daddr'])
    o = bytearray(head.ljust(page, b'\0'))
    for n in names:
        o += parts[n]; o += b'\0' * (-len(o) % page)
    return bytes(o) + tail.encode()


def check_model(kernel):
    word = DEVICE['must_contain'].encode()
    if word not in kernel:
        found = kernel.find(b'-ab')
        extra = kernel[found + 3:found + 20].split(b'\0')[0].decode('ascii', 'replace') if found > 0 else 'unknown'
        raise Stop('STOP. This firmware is not for the %s. It looks like it is for: %s' % (DEVICE['name'], extra), 'Flashing files for another model can stop the phone from starting.', 'Look at Settings > About phone. Only SM-A135F works. Nothing was made.')


def dotti_recovery(stock):
    k, parts = parse(stock)
    check_model(parts['kernel'])
    if not parts['dtb'] or not parts['dtbo']:
        raise Stop('The device description is missing.', 'Without it the kernel does not know which screen and touch layer the phone has.', 'Do not flash anything. Download the firmware again.')
    parts['ramdisk'] = ramdisk()
    img = build(k, parts, DEVICE['tail'])
    if len(img) > DEVICE['partition_size']:
        raise Stop('The new file is too big for the recovery partition.', 'Flashing it would fail or overwrite something else.', 'Nothing was made. Send me the name of your firmware file.')
    k2, p2 = parse(img)                       # read it back and compare every part
    for n in ('kernel', 'dtb', 'dtbo', 'second'):
        if p2[n] != parts[n]:
            raise Stop('The self-check failed.', 'The new file did not match what I meant to write.', 'Nothing was made. Send me this message and the name of your firmware file.')
    for n in ('kaddr', 'raddr', 'tags', 'page', 'osver', 'cmd', 'extra', 'daddr'):
        if k2[n] != k[n]:
            raise Stop('The self-check failed.', 'The new file did not match what I meant to write.', 'Nothing was made. Send me this message and the name of your firmware file.')
    return img


def open_vbmeta(v):
    if v[:4] != b'AVB0':
        raise Stop('The vbmeta file is not in the normal format.', 'I will not change a file I do not understand.', 'Download the firmware again.')
    b = bytearray(v); struct.pack_into('>I', b, 120, 3)      # 3 = do not refuse changed partitions
    return bytes(b)


def write_tar(path, files):
    with tarfile.open(path, 'w', format=tarfile.USTAR_FORMAT) as t:
        for name, data in files:
            i = tarfile.TarInfo(name); i.size = len(data); i.mode = 0o644; i.mtime = 1735689600
            t.addfile(i, io.BytesIO(data))


def load(path, say):
    """returns {'recovery': bytes, 'vbmeta': bytes or missing}"""
    got = {}
    def take(name, data):
        base = os.path.basename(name).lower()
        for want in ('recovery', 'vbmeta'):
            if base == want + '.img':
                got[want] = data
            elif base == want + '.img.lz4':
                say('Unpacking %s. This can take a minute.' % base); got[want] = unlz4(data, say)
    if path.lower().endswith(('.img', '.lz4')):
        raise Stop('One image is not enough.', 'The recovery and vbmeta files must come from the same firmware, or the phone may not start.', 'Pick the big file whose name starts with AP_ and ends with .tar.md5.')
    say('Looking inside %s. Large firmware files take a while.' % os.path.basename(path))
    with tarfile.open(path, 'r|') as t:                        # read once from start to end, without unpacking the rest
        for m in t:
            if os.path.basename(m.name).lower() in ('recovery.img', 'recovery.img.lz4', 'vbmeta.img', 'vbmeta.img.lz4'):
                say('Found %s' % m.name); take(m.name, t.extractfile(m).read())
            if len(got) == 2:
                break
    return got


def find(folder):
    r = []
    for n in sorted(os.listdir(folder)):
        l = n.lower()
        if l.startswith('dottios') or l.startswith('stock-'):
            continue
        if (l.startswith('ap_') and (l.endswith('.tar.md5') or l.endswith('.tar'))):
            r.append(os.path.join(folder, n))
    return r


def make(path, out, say=print):
    got = load(path, say)
    if 'recovery' not in got:
        raise Stop('There is no recovery in that file.', 'You probably picked the BL, CP or CSC file.', 'Pick the big file whose name starts with AP_.')
    img = dotti_recovery(got['recovery'])
    if 'vbmeta' not in got:                      # some firmware keeps it in the BL file
        d, tag = os.path.dirname(os.path.abspath(path)), os.path.basename(path).split('_')[1][:13]
        for n in sorted(os.listdir(d)):
            if n.startswith('BL_' + tag) and n.lower().endswith(('.tar', '.tar.md5')) and 'vbmeta' not in got:
                got.update({k: v for k, v in load(os.path.join(d, n), say).items() if k == 'vbmeta'})
    if 'vbmeta' not in got:
        raise Stop('The vbmeta file is missing.', 'It is the list of software the phone accepts. Without a changed copy, the phone may not start after flashing.', 'Put the BL_ file from the same firmware next to the AP file and run this again.')
    new = [('recovery.img', img), ('vbmeta.img', open_vbmeta(got['vbmeta']))]
    old = [('recovery.img', got['recovery']), ('vbmeta.img', got['vbmeta'])]
    a, b = os.path.join(out, 'DottiOS-A13-recovery.tar'), os.path.join(out, 'stock-A13-recovery.tar')
    write_tar(a, new); write_tar(b, old)
    say('')
    say('Made: ' + a); say('  sha256 ' + hashlib.sha256(open(a, 'rb').read()).hexdigest())
    say('Made: ' + b + '   <- puts the original recovery and vbmeta back')
    say('')
    say('UNTESTED on a real phone. Read the guide before you flash anything.')
    return a, b


def main():
    print(VERSION + ' image maker for the ' + DEVICE['name'])
    here = os.path.dirname(os.path.abspath(__file__))
    places, found = [here, os.path.join(os.path.expanduser('~'), 'Downloads'), '/storage/emulated/0/Download', '/sdcard/Download'], []
    for p in places:
        try:
            for f in find(p):
                if os.path.realpath(f) not in [os.path.realpath(x) for x in found]:
                    found.append(f)
        except OSError:
            pass
    if len(sys.argv) > 1:
        path = sys.argv[1]
    elif len(found) == 1:
        path = found[0]
    else:
        for i, f in enumerate(found):
            print('  %d: %s' % (i + 1, f))
        a = input('Type a number, or the full path of your AP file: ').strip().strip('"')
        path = found[int(a) - 1] if a.isdigit() and 0 < int(a) <= len(found) else a
    if not os.path.isfile(path):
        raise Stop('File not found: ' + path, 'The name or folder is wrong, or the file is still zipped.', 'Unzip the firmware first. Then put the AP_ file next to this script.')
    print('Using ' + path)
    make(path, os.path.dirname(os.path.abspath(path)))


if __name__ == '__main__':
    try:
        main()
    except Stop as e:
        print('\nPROBLEM: ' + str(e))
        if e.means: print('What it means: ' + e.means)
        if e.do: print('What to do: ' + e.do)
        print('Your phone was not touched.')
    except (OSError, EOFError, tarfile.TarError, struct.error, IndexError, MemoryError) as e:
        no = getattr(e, 'errno', None)
        if isinstance(e, MemoryError): t = ('Not enough memory.', 'Close other programs, or run this on a PC.')
        elif no == 28: t = ('The disk is full.', 'Free up about 200 MB and run this again.')
        elif isinstance(e, PermissionError): t = ('This program may not read or write in this folder.', 'On a phone, give Pydroid 3 storage permission. On a PC, move everything to a normal folder such as Documents.')
        elif isinstance(e, EOFError): t = ('No file was chosen.', 'Run it again and type a number or a path.')
        else: t = ('The firmware file is damaged or was not fully downloaded.', 'Download it again and compare the size with the website.')
        print('\nPROBLEM: %s\nWhat to do: %s\nYour phone was not touched.\n(Details for me: %s: %s)' % (t[0], t[1], type(e).__name__, e))
    if os.name == 'nt':
        input('\nPress Enter to close this window.')
