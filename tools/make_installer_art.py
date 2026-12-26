# EPINOX VOID FX - imagens dos instaladores (Windows: BMP do Inno Setup; Mac: fundo do .pkg).
# Usa o logo original (assets/epinox-logo.png) sem redesenhar; so fundo escuro, brilho verde e textos.
# Rode: python3 tools/make_installer_art.py
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, "installer", "branding")
os.makedirs(OUT, exist_ok=True)
logo = Image.open(os.path.join(ROOT, "assets", "epinox-logo.png")).convert("RGBA")
NEON = (57, 255, 106)

def font(size, bold=False):
    for p in ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
              "/usr/share/fonts/dejavu/DejaVuSans.ttf"]:
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()

def background(w, h):
    img = Image.new("RGB", (w, h), (5, 8, 8))
    glow = Image.new("RGB", (w, h), (0, 0, 0))
    d = ImageDraw.Draw(glow)
    d.ellipse([-w * 0.3, h * 0.35, w * 1.3, h * 1.3], fill=(10, 60, 26))
    glow = glow.filter(ImageFilter.GaussianBlur(max(w, h) * 0.12))
    return Image.blend(img, glow, 0.8)

def spaced(d, xy, text, f, fill, spacing, anchor_center_w=None):
    widths = [d.textlength(c, font=f) for c in text]
    total = sum(widths) + spacing * (len(text) - 1)
    x, y = xy
    if anchor_center_w is not None:
        x = (anchor_center_w - total) / 2
    for c, cw in zip(text, widths):
        d.text((x, y), c, font=f, fill=fill)
        x += cw + spacing

def paste_logo(img, width, y):
    lw = int(width)
    lh = int(logo.height * lw / logo.width)
    l = logo.resize((lw, lh), Image.LANCZOS)
    img.paste(l, ((img.width - lw) // 2, y), l)
    return y + lh

def wizard(scale):
    w, h = 164 * scale // 100, 314 * scale // 100
    img = background(w, h)
    y = paste_logo(img, w * 0.86, int(h * 0.16))
    d = ImageDraw.Draw(img)
    spaced(d, (0, y + int(h * 0.03)), "VOID FX", font(int(h * 0.05)), (236, 242, 238), int(w * 0.05), w)
    d.line([w * 0.2, y + h * 0.13, w * 0.8, y + h * 0.13], fill=NEON, width=max(1, scale // 100))
    spaced(d, (0, h * 0.80), "BEYOND THE SPACE", font(int(h * 0.026)), (180, 192, 186), int(w * 0.012), w)
    spaced(d, (0, h * 0.86), "EPINOX MUSIC", font(int(h * 0.03), True), NEON, int(w * 0.02), w)
    img.save(os.path.join(OUT, "wizard-%d.bmp" % scale))

def small(scale):
    s = 55 * scale // 100
    img = background(s, s)
    paste_logo(img, s * 0.92, int(s * 0.36))
    img.save(os.path.join(OUT, "wizard-small-%d.bmp" % scale))

for sc in (100, 125, 150, 175, 200, 250):
    wizard(sc)
    small(sc)

# Mac: fundo do instalador (canto inferior esquerdo; o texto do instalador fica a direita)
w, h = 620, 418
img = background(w, h)
L = logo.resize((190, int(logo.height * 190 / logo.width)), Image.LANCZOS)
img.paste(L, (16, h - 150), L)
d = ImageDraw.Draw(img)
spaced(d, (24, h - 150 + L.height + 8), "VOID FX", font(20), (236, 242, 238), 9)
spaced(d, (24, h - 150 + L.height + 38), "EPINOX MUSIC", font(11, True), NEON, 3)
img.save(os.path.join(OUT, "mac-background.png"))
print("imagens em", OUT)
