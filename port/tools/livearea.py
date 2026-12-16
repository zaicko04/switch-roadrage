"""Builds the Vita package's sce_sys folder from the LiveArea art in img/.

The Vita wants 8-bit palette PNGs at fixed sizes; img/ holds the art as drawn (RGB/RGBA), so this
converts each one (art with an alpha channel keeps its transparency in the palette):
    img/icon0.png       128x128 -> sce_sys/icon0.png                    (the home-screen bubble)
    img/boot_splash.png 960x544 -> sce_sys/pic0.png                     (shown while starting)
    img/bg.png          840x500 -> sce_sys/livearea/contents/bg.png
    img/starticon.png   280x158 -> sce_sys/livearea/contents/startup.png

Usage: python port/tools/livearea.py <img dir> <out sce_sys dir>
"""
import os, sys
from PIL import Image

ART = [
    ("icon0.png", "icon0.png", (128, 128)),
    ("boot_splash.png", "pic0.png", (960, 544)),
    ("bg.png", "livearea/contents/bg.png", (840, 500)),
    ("starticon.png", "livearea/contents/startup.png", (280, 158)),
]

TEMPLATE = """<?xml version="1.0" encoding="utf-8"?>

<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background>
    <image>bg.png</image>
  </livearea-background>

  <gate>
    <startup-image>startup.png</startup-image>
  </gate>
</livearea>
"""


def main():
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(os.path.join(out, "livearea", "contents"), exist_ok=True)
    for name, dst, size in ART:
        im = Image.open(os.path.join(src, name))
        if im.size != size:
            sys.exit("livearea: %s is %dx%d, the Vita needs %dx%d" % ((name,) + im.size + size))
        if "A" in im.getbands() and im.getchannel("A").getextrema()[0] < 255:
            # Art with transparency (the start button's soft edges) keeps it: a palette PNG whose
            # entries carry alpha (tRNS), which the LiveArea honours. Median cut can't do RGBA,
            # so fast octree, which can.
            pal = im.convert("RGBA").quantize(colors=256, method=Image.Quantize.FASTOCTREE,
                                              dither=Image.Dither.FLOYDSTEINBERG)
        else:
            pal = im.convert("RGB").quantize(colors=256, method=Image.Quantize.MEDIANCUT,
                                             dither=Image.Dither.FLOYDSTEINBERG)
        pal.save(os.path.join(out, dst), optimize=True)
    with open(os.path.join(out, "livearea", "contents", "template.xml"), "w", newline="\n") as f:
        f.write(TEMPLATE)


if __name__ == "__main__":
    main()
