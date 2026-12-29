#!/usr/bin/env python3
# Makes src/rt/PlatIcon.inc (the 64x64 RGBA picture of the window icon) from the icon of Peter (Peter250src/Res/Peter4.ico)
# and the PNG icons for the Android app (android/res/...), when asked.
#   python3 tools/mkicon.py
import os, sys
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(os.path.dirname(here))
ico = Image.open(os.path.join(root, 'Peter250src', 'Res', 'Peter4.ico'))
ico.size = (64, 64)
im = ico.convert('RGBA')
data = im.tobytes()

out = os.path.join(here, '..', 'src', 'rt', 'PlatIcon.inc')
with open(out, 'w', newline='\n') as f:
	f.write('// The window icon (64x64, R,G,B,A), made by tools/mkicon.py from Peter250src/Res/Peter4.ico.  Do not edit.\n')
	f.write('static const unsigned char PlatIconRGBA[64 * 64 * 4] =\n{\n')
	for i in range(0, len(data), 32):
		f.write('\t' + ','.join(str(b) for b in data[i:i + 32]) + ',\n')
	f.write('};\n')
print('written', out, len(data))
