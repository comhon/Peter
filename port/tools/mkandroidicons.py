#!/usr/bin/env python3
# Makes the icons of the Android app from the official icon of Peter (Peter250src/Res/Peter4.ico, 64x64):
#   android/res/mipmap-*/ic_launcher.png (the old, not adaptive icons), android/res/drawable-nodpi/ic_launcher_foreground.png (adaptive icon),
#   android/res/drawable-nodpi/rabbit.png (the rabbit for the screens of the app)
# Usage: python3 tools/mkandroidicons.py [path of Peter4.ico]
import os, sys
from PIL import Image, ImageDraw

here = os.path.dirname(os.path.abspath(__file__))
port = os.path.dirname(here)
ico = sys.argv[1] if len(sys.argv) > 1 else os.path.join(port, '..', 'Peter250src', 'Res', 'Peter4.ico')
res = os.path.join(port, 'android', 'res')
BACK = (221, 242, 208, 255)

rabbit = Image.open(ico).convert('RGBA')
assert rabbit.size == (64, 64)

def scaled(px):
    return rabbit.resize((px, px), Image.NEAREST)

os.makedirs(os.path.join(res, 'drawable-nodpi'), exist_ok=True)
scaled(256).save(os.path.join(res, 'drawable-nodpi', 'rabbit.png'))

# adaptive icon: 108 dp, of which the launcher shows the middle 72 dp through its mask (a circle, a squircle ...); the square picture is 50 dp,
# so that even its corners are inside a circular mask (their distance from the middle is 35 dp, the radius of the mask 36 dp); at xxxhdpi 1 dp = 4 px
fg = Image.new('RGBA', (432, 432), (0, 0, 0, 0))
small = scaled(256).resize((200, 200), Image.LANCZOS)
fg.alpha_composite(small, (116, 116))
fg.save(os.path.join(res, 'drawable-nodpi', 'ic_launcher_foreground.png'))

# the old icons: a rounded square with the rabbit
for dens, size in (('mdpi', 48), ('hdpi', 72), ('xhdpi', 96), ('xxhdpi', 144), ('xxxhdpi', 192)):
    big = Image.new('RGBA', (size * 4, size * 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.rounded_rectangle((0, 0, size * 4 - 1, size * 4 - 1), radius=size, fill=BACK)
    inner = int(size * 4 * 0.70)
    inner -= inner % 64 or 0
    r = rabbit.resize((inner, inner), Image.NEAREST)
    big.alpha_composite(r, ((size * 4 - inner) // 2, (size * 4 - inner) // 2))
    out = big.resize((size, size), Image.LANCZOS)
    p = os.path.join(res, 'mipmap-' + dens)
    os.makedirs(p, exist_ok=True)
    out.save(os.path.join(p, 'ic_launcher.png'))

os.makedirs(os.path.join(res, 'mipmap-anydpi-v26'), exist_ok=True)
open(os.path.join(res, 'mipmap-anydpi-v26', 'ic_launcher.xml'), 'w').write('''<?xml version="1.0" encoding="utf-8"?>
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@color/ic_launcher_background" />
    <foreground android:drawable="@drawable/ic_launcher_foreground" />
</adaptive-icon>
''')
os.makedirs(os.path.join(res, 'values'), exist_ok=True)
open(os.path.join(res, 'values', 'colors.xml'), 'w').write('''<?xml version="1.0" encoding="utf-8"?>
<resources>
    <color name="ic_launcher_background">#DDF2D0</color>
</resources>
''')
print('icons written to', res)
