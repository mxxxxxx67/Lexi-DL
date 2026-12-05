"""Read-only static verification of the exact Lexi 0.5.1 client profile.
No third-party modules; never loads or executes the DLL.
"""
import argparse
import hashlib
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROFILE = (ROOT / 'src/client_profile.hpp').read_text(encoding='utf-8')
EXPECTED = re.search(r'sha256\[\]="([0-9a-f]{64})"', PROFILE).group(1)
SIGNATURES = [(name, int(rva, 16), bytes(int(x, 16) for x in payload.split(',')))
              for name, rva, count, payload in re.findall(r'\{"(\w+)",(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', PROFILE)]
GLOBALS = {'RefChat':0x2ACA10, 'RefInputBox':0x2ACA14, 'RefDialog':0x2AC9E0,
           'RefScoreboard':0x2AC9DC, 'RefGame':0x2ACA3C}

def verify(path):
    data = path.read_bytes()
    checks = []
    def check(label, condition):
        checks.append(bool(condition))
        print(('PASS' if condition else 'FAIL') + '  ' + label)
    def unpack(fmt, offset):
        return struct.unpack_from(fmt, data, offset)
    actual = hashlib.sha256(data).hexdigest()
    print('SHA-256:', actual)
    check('Exact client SHA-256', actual == EXPECTED)
    if data[:2] != b'MZ':
        raise ValueError('Missing MZ header')
    pe, = unpack('<I', 0x3c)
    if data[pe:pe+4] != b'PE\0\0':
        raise ValueError('Missing PE header')
    machine, n, stamp, _, _, optional_size, flags = unpack('<HHIIIHH', pe+4)
    opt = pe+24
    magic, = unpack('<H', opt)
    entry, = unpack('<I', opt+16)
    base, = unpack('<I', opt+28)
    image_size, = unpack('<I', opt+56)
    check('PE32 x86 DLL', machine == 0x14c and magic == 0x10b and bool(flags & 0x2000))
    check('PE timestamp, image size, and entry point', (stamp, image_size, entry)==(0x5a6a3130,0x2be000,0xfdb60))
    sections=[]
    for i in range(n):
        at=opt+optional_size+40*i
        name=data[at:at+8].split(b'\0')[0].decode('ascii')
        virtual_size, address, raw_size, raw_offset=unpack('<IIII',at+8)
        attrs,=unpack('<I',at+36)
        sections.append((name,virtual_size,address,raw_size,raw_offset,attrs))
    def section(rva, count):
        return next((s for s in sections if s[2]<=rva and rva+count<=s[2]+max(s[1],s[3])),None)
    def raw(rva,count):
        s=section(rva,count)
        if not s or rva+count>s[2]+s[3]: return b''
        offset=s[4]+rva-s[2]
        return data[offset:offset+count]
    for name,rva,sig in SIGNATURES:
        s=section(rva,len(sig))
        check(f'{name} RVA 0x{rva:X} executable + exact prefix',bool(s and s[5]&0x20000000 and raw(rva,len(sig))==sig))
    text=next(s for s in sections if s[0]=='.text')
    code=data[text[4]:text[4]+text[3]]
    for name,rva in GLOBALS.items():
        s=section(rva,4)
        refs=code.count(struct.pack('<I',base+rva))
        check(f'{name} RVA 0x{rva:X} writable mapped data; {refs} address occurrences in .text',bool(s and s[5]&0x80000000 and refs))
    print(f'\n{sum(checks)}/{len(checks)} static checks passed.')
    print('Static evidence only: no Windows compilation, live object layout or in-game runtime validation.')
    return all(checks)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dll',type=Path)
    args=parser.parse_args()
    try:
        raise SystemExit(0 if verify(args.dll) else 1)
    except (OSError, ValueError, struct.error, StopIteration) as error:
        print('Verification failed:',error)
        raise SystemExit(1)
