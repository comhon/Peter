#!/usr/bin/env python3
# Makes the file src/winshim/loader/PeterLoaderStub.exe: the "loader" that the editor puts in front of the data of a program.
# The editor of Windows takes the loader from its resources (the program Peter.exe built from the sources of the loader); the editor
# for Linux and Android has no Windows program to take, so a minimal valid Windows program (32 bits, ends at once) is used: the editor
# checks and changes its headers (the section .data with the mark DATAsize, the section .rsrc with the 256-color icon of 32x32 points)
# and adds the section .petprg with the data of the program.  The runtime of this port reads the data from that section.
#   usage: genloader.py out.exe
import struct, sys
out = sys.argv[1]
FA = 0x200; HDR = 0x400
def pad(b, n): return b + b'\0' * (n - len(b))
text = pad(b'\x31\xc0\xc3', FA)								# xor eax,eax ; ret
data = pad(b'DATAsize\0\0\0\0\0\0\0\0', FA)
# resources: type RT_ICON (3) -> name 1 -> language 0x409 -> data
bih = struct.pack('<IiiHHIIiiII', 40, 32, 64, 1, 8, 0, 32 * 32 + 32 * 32 // 8, 0, 0, 256, 0)
pal = bytes(1024)
bits = bytes(1024) + bytes(128)
icon = bih + pal + bits
RVA = 0x3000
def dirhdr(named, ids): return struct.pack('<IIHHHH', 0, 0, 0, 0, named, ids)
root = dirhdr(0, 1) + struct.pack('<II', 3, 0x80000000 | 0x18)							# at 0x00 ; the name directory at 0x18
names = dirhdr(0, 1) + struct.pack('<II', 1, 0x80000000 | 0x30)							# at 0x18 ; the language directory at 0x30
langs = dirhdr(0, 1) + struct.pack('<II', 0x409, 0x48)									# at 0x30 ; the data entry at 0x48
entry = struct.pack("<IIII", RVA + 0x60, len(icon), 0, 0)								# at 0x48
rsrc = root + names + langs + entry + b'\0' * 8 + icon
assert len(root) == 0x18 and len(names) == 0x18 and len(langs) == 0x18 and len(entry) == 0x10
rsrc_raw = (len(rsrc) + FA - 1) // FA * FA
rsrc = pad(rsrc, rsrc_raw)
dos = b'MZ' + bytes(0x3a) + struct.pack('<I', 0x80)
dos = pad(dos, 0x80)
nsec = 3
opt = struct.pack('<HBB' + 'IIIIIII' + 'II' + 'HHHHHH' + 'I' + 'II' + 'I' + 'HH' + 'IIII' + 'II',
	0x10b, 6, 0,
	FA, FA, 0, 0x1000, 0x1000, 0x2000, 0x400000,
	0x1000, FA,
	4, 0, 0, 0, 4, 0,
	0,
	0x4000, HDR,
	0,
	2, 0,
	0x100000, 0x1000, 0x100000, 0x1000,
	0, 16)
dd = bytearray(16 * 8)
struct.pack_into('<II', dd, 2 * 8, RVA, len(rsrc))
filehdr = struct.pack('<HHIIIHH', 0x14c, nsec, 0, 0, 0, len(opt) + len(dd), 0x0102)
nt = b'PE\0\0' + filehdr + opt + bytes(dd)
def sec(name, vs, va, raw, ptr, flags): return struct.pack('<8sIIIIIIHHI', name, vs, va, raw, ptr, 0, 0, 0, 0, flags)
secs = sec(b'.text', 3, 0x1000, FA, HDR, 0x60000020) + sec(b'.data', 16, 0x2000, FA, HDR + FA, 0xC0000040) + sec(b'.rsrc', len(rsrc), RVA, rsrc_raw, HDR + 2 * FA, 0x40000040)
hdrs = pad(dos + nt + secs, HDR)
open(out, 'wb').write(hdrs + text + data + rsrc)
print(out, len(hdrs + text + data + rsrc), 'bytes')
