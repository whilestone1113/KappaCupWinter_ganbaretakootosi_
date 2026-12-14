# -*- coding: utf-8 -*-
"""
紫の凧(「神業」だけに出る、当てると減点の凧)のモデルと絵を作る。

使い方(Game フォルダで):
    python SpriteGen/make_purple_kite.py

  ・できるファイル(Assets/tako_model/):
      purple.tkm … 金の凧(gold.tkm)と同じ形。紙の部分の絵を purple.DDS にしたもの
      purple.DDS … 金の凧の絵(kin.png)の色を、紫に変えたもの
  ・Enemy.cpp の PURPLE_MODEL_PATH が purple.tkm を使う
  ・ロード画面(make_loading.py)と屋台の得点表(MapGen/gen_stage.py)の紫の凧の絵も、
    下の to_purple() で同じ色にそろえる
"""
import os
import struct
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.dirname(HERE)
KITE_DIR = os.path.join(GAME_DIR, "Assets", "tako_model")

SRC_TKM = os.path.join(KITE_DIR, "gold.tkm")
SRC_PNG = os.path.join(KITE_DIR, "kin.png")
OUT_TKM = os.path.join(KITE_DIR, "purple.tkm")
OUT_TEX = "purple.DDS"

PURPLE_HUE = 282.0   # 紫の色合い(度)


def to_purple(img, sat_rate=1.0, value_rate=0.78):
    """絵の色を紫にする(明るさのちがいは残す)。黒い線や灰色は、そのまま"""
    img = img.convert("RGBA")
    alpha = img.getchannel("A")
    hsv = np.asarray(img.convert("RGB").convert("HSV")).astype(np.float32)
    colored = hsv[:, :, 1] > 40          # 色のついた所だけ変える(線や紙の色はそのまま)
    hsv[:, :, 0] = np.where(colored, PURPLE_HUE / 360.0 * 255.0, hsv[:, :, 0])
    hsv[:, :, 1] = np.where(colored, np.clip(hsv[:, :, 1] * sat_rate, 0, 255), hsv[:, :, 1])
    hsv[:, :, 2] = np.where(colored, hsv[:, :, 2] * value_rate, hsv[:, :, 2])
    out = Image.fromarray(hsv.astype(np.uint8), "HSV").convert("RGB").convert("RGBA")
    out.putalpha(alpha)
    return out


def make_tkm():
    """gold.tkm をコピーして、紙の部分の絵の名前(kin.DDS)だけ purple.DDS に変える"""
    src = open(SRC_TKM, "rb").read()
    out = bytearray()
    o = 0
    ver, flat, nparts = struct.unpack_from("<BBH", src, o)
    out += src[o:o + 4]; o += 4
    vert_size = 56   # pos(3f) normal(3f) uv(2f) weights(4f) indices(4h)
    replaced = 0
    for part in range(nparts):
        nmat, nvert, isz = struct.unpack_from("<IIB3x", src, o)
        out += src[o:o + 12]; o += 12
        for m in range(nmat):
            for k in range(5):     # albedo, normal, specular, reflection, refraction
                L = struct.unpack_from("<I", src, o)[0]
                if L > 0:
                    name = src[o + 4:o + 4 + L]
                    o += 4 + L + 1
                else:
                    name = b""
                    o += 4
                if k == 0 and name.lower() == b"kin.dds":
                    name = OUT_TEX.encode("ascii")
                    replaced += 1
                if name:
                    out += struct.pack("<I", len(name)) + name + b"\0"
                else:
                    out += struct.pack("<I", 0)
        out += src[o:o + nvert * vert_size]; o += nvert * vert_size
        for m in range(nmat):
            nt = struct.unpack_from("<i", src, o)[0]
            size = 4 + nt * 3 * isz
            out += src[o:o + size]
            o += size
    assert o == len(src), (o, len(src))
    assert replaced > 0, "kin.DDS が見つからない"
    with open(OUT_TKM, "wb") as f:
        f.write(out)


def main():
    sys.path.insert(0, os.path.join(GAME_DIR, "MapGen"))
    import gen_stage   # ミップマップつきの DDS 書き出しを使う
    gen_stage.OUT = KITE_DIR

    tex = to_purple(Image.open(SRC_PNG))
    gen_stage.save_dds(tex, OUT_TEX)
    tex.save(os.path.join(HERE, "purple_kite_preview.png"))
    make_tkm()
    print("作成:", OUT_TKM)
    print("作成:", os.path.join(KITE_DIR, OUT_TEX))
    return 0


if __name__ == "__main__":
    sys.exit(main())
