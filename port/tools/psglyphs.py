"""Draws the port's PlayStation button prompts and writes them as a C table (port/src/sdk/png_shim.c).

The game's prompts are small PNGs in the front-end archives (art/gui/?fe1.rcf,
gui\\Resource\\Images\\CtrlIcon\\*.png, the same bytes in every language). The PNG shim hashes each
PNG the game decodes (FNV-1a over the file) and, for these, decodes a replacement drawn here at
the same size instead. The glyphs are drawn from simple shapes, so no art ships with the port and
no disc data is needed to build.

Buttons by position, as the controls map them (port/src/vita/input_vita.c): A = Cross,
B = Circle, X = Square, Y = Triangle, Z = Select, L / R = the shoulder buttons.

    python port/tools/psglyphs.py <out.c> [--png <dir>]   (--png also writes the PNGs to look at)
"""
import io
import os
import sys

from PIL import Image, ImageDraw, ImageFont

SS = 8  # supersampling

# (GameCube file, FNV-1a of its bytes, size, glyph)
ICONS = [
    ("abut.png", 0x7FEEAD11, (20, 20), "cross"),     # also smabut.png (same bytes)
    ("bbut.png", 0xDAFFB35A, (20, 20), "circle"),    # also smbbut.png
    ("xbut.png", 0x49790CE5, (17, 28), "square"),
    ("smxbut.png", 0x59006816, (17, 28), "square"),
    ("ybut.png", 0x4ACACC3E, (29, 20), "triangle"),  # also smybut.png
    ("zbut.png", 0x9843D487, (29, 15), "select"),
    ("smzbut.png", 0x9A6681E8, (29, 15), "select"),
    ("ltrig.png", 0x37D5E93F, (29, 15), "L"),
    ("smltrig.png", 0xBCE7797E, (29, 15), "L"),
    ("rtrig.png", 0x195A2055, (29, 15), "R"),
    ("smrtrig.png", 0x439783B4, (29, 15), "R"),
]

BODY = (34, 34, 38, 255)
RIM = (150, 150, 158, 255)
WHITE = (236, 236, 240, 255)
COLOURS = {
    "cross": (124, 178, 232, 255),
    "circle": (233, 104, 108, 255),
    "square": (226, 150, 200, 255),
    "triangle": (64, 200, 160, 255),
}


def font(px):
    try:
        return ImageFont.load_default(size=px)
    except TypeError:  # Pillow without FreeType sizes
        return ImageFont.load_default()


def face_button(size, kind):
    """A round dark button, centred in the box, with the symbol in its colour."""
    w, h = size
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    dia = min(w, h) * SS
    x0, y0 = (w * SS - dia) // 2, (h * SS - dia) // 2
    d.ellipse([x0, y0, x0 + dia - 1, y0 + dia - 1], fill=RIM)
    rim = max(SS, dia // 14)
    d.ellipse([x0 + rim, y0 + rim, x0 + dia - 1 - rim, y0 + dia - 1 - rim], fill=BODY)
    cx, cy = x0 + dia / 2, y0 + dia / 2
    r = dia * 0.27
    lw = max(SS, int(dia * 0.095))
    c = COLOURS[kind]
    if kind == "cross":
        d.line([cx - r, cy - r, cx + r, cy + r], fill=c, width=lw)
        d.line([cx - r, cy + r, cx + r, cy - r], fill=c, width=lw)
    elif kind == "circle":
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=c, width=lw)
    elif kind == "square":
        q = r * 0.88
        d.rectangle([cx - q, cy - q, cx + q, cy + q], outline=c, width=lw)
    elif kind == "triangle":
        t = r * 1.12
        pts = [(cx, cy - t), (cx + t * 0.94, cy + t * 0.62), (cx - t * 0.94, cy + t * 0.62)]
        d.line(pts + [pts[0], pts[1]], fill=c, width=lw, joint="curve")
    return im


def select_button(size):
    """A dark capsule with SELECT under it, as the Vita's face."""
    w, h = size
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    W, H = w * SS, h * SS
    cap_h = H * 0.42
    cap_w = W * 0.62
    x0, y0 = (W - cap_w) / 2, SS * 0.5
    d.rounded_rectangle([x0, y0, x0 + cap_w, y0 + cap_h], radius=cap_h / 2, fill=RIM)
    b = SS * 0.9
    d.rounded_rectangle([x0 + b, y0 + b, x0 + cap_w - b, y0 + cap_h - b], radius=cap_h / 2 - b, fill=BODY)
    f = font(int(H * 0.40))
    text = "SELECT"
    tw = d.textlength(text, font=f)
    # outlined text, so it reads on any background
    tx, ty = (W - tw) / 2, y0 + cap_h + SS * 0.6
    d.text((tx, ty), text, font=f, fill=WHITE, stroke_width=int(SS * 0.9), stroke_fill=BODY)
    return im


def shoulder_button(size, letter):
    """A shoulder tab: a dark shape rounded on top, with the letter."""
    w, h = size
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    W, H = w * SS, h * SS
    bw = W * 0.80
    x0 = (W - bw) / 2
    y0, y1 = SS * 0.5, H - SS * 0.5
    rad = (y1 - y0) * 0.55
    d.rounded_rectangle([x0, y0, x0 + bw, y1], radius=rad, fill=RIM)
    b = SS * 1.0
    d.rounded_rectangle([x0 + b, y0 + b, x0 + bw - b, y1 - b], radius=rad - b, fill=BODY)
    f = font(int(H * 0.72))
    tw = d.textlength(letter, font=f)
    bbox = d.textbbox((0, 0), letter, font=f)
    th = bbox[3] - bbox[1]
    d.text(((W - tw) / 2, (H - th) / 2 - bbox[1]), letter, font=f, fill=WHITE)
    return im


def draw(size, kind):
    if kind in COLOURS:
        im = face_button(size, kind)
    elif kind == "select":
        im = select_button(size)
    else:
        im = shoulder_button(size, kind)
    return im.resize(size, Image.LANCZOS)


def png_bytes(im):
    b = io.BytesIO()
    im.save(b, "PNG", optimize=True)
    return b.getvalue()


def main():
    out = sys.argv[1]
    png_dir = sys.argv[sys.argv.index("--png") + 1] if "--png" in sys.argv else None
    if png_dir:
        os.makedirs(png_dir, exist_ok=True)
    lines = [
        "// Generated by port/tools/psglyphs.py: PlayStation prompts that replace the game's",
        "// GameCube ones (see port/src/sdk/png_shim.c).",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]
    table = []
    for i, (name, h, size, kind) in enumerate(ICONS):
        data = png_bytes(draw(size, kind))
        if png_dir:
            open(os.path.join(png_dir, name), "wb").write(data)
        lines.append(f"static const uint8_t glyph{i}[{len(data)}] = {{  // {name} -> {kind}")
        for k in range(0, len(data), 24):
            lines.append("    " + ", ".join(f"0x{c:02X}" for c in data[k:k + 24]) + ",")
        lines.append("};")
        table.append(f"    {{0x{h:08X}u, glyph{i}, sizeof(glyph{i})}},")
    lines += [
        "",
        "typedef struct PortGlyph { uint32_t gc_hash; const uint8_t* png; size_t size; } PortGlyph;",
        "const PortGlyph port_glyphs[] = {",
        *table,
        "};",
        f"const int port_glyph_count = {len(table)};",
        "",
    ]
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "w", newline="\n") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
