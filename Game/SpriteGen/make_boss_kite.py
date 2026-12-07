# -*- coding: utf-8 -*-
"""
ボスの凧(赤と白 + 「龍」の文字)のモデルと絵を作る。
「神業」のボス(金色 + 「神」の文字)も、いっしょに作る。

使い方(Game フォルダで):
    python SpriteGen/make_boss_kite.py
    python SpriteGen/make_boss_kite.py --preview boss_preview.png   # 確認用の画像も出す

  ・できるファイル(Assets/tako_model/):
      boss.tkm … タンクの凧(tank.tkm)と同じ形。紙の部分の絵を boss.DDS にして、
                 文字が上下さかさま・左右反対にならないように UV を付けなおしたもの
      boss.DDS … 白い紙 + 赤いふち + 筆文字の「龍」
      boss_god.tkm / boss_god.DDS … 「神業」のボス。形は同じで、金色のふち + 筆文字の「神」
  ・Enemy.cpp の BOSS_MODEL_PATH が boss.tkm を、GOD_BOSS_MODEL_PATH が boss_god.tkm を使う
"""
import argparse
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.dirname(HERE)
KITE_DIR = os.path.join(GAME_DIR, "Assets", "tako_model")
FONT_PATH = os.path.join(GAME_DIR, "FontGen", "YujiBoku-Regular.ttf")   # 筆文字

SRC_TKM = os.path.join(KITE_DIR, "tank.tkm")

# 作るボスの種類: (モデルのファイル, 絵のファイル, 文字, ふちと文字の色)
BOSS_KINDS = [
    ("boss.tkm", "boss.DDS", "龍", (200, 26, 32)),            # ふつう: 赤
    ("boss_god.tkm", "boss_god.DDS", "神", (196, 140, 16)),   # 神業: 金色
]

TEX_W, TEX_H = 768, 1024      # 凧の紙は 横100.8 × 縦135.1 なので、だいたい同じ縦横の割合

RED = (200, 26, 32)
DARK_RED = (150, 14, 20)
PAPER = (250, 247, 238)
INK = (22, 18, 18)


# ---------------------------------------------------------------------------
# 絵
# ---------------------------------------------------------------------------
def make_texture(text, color):
    rng = np.random.default_rng(3)
    # 白い和紙(少しムラ)
    noise = rng.normal(0, 4, (TEX_H, TEX_W, 1))
    base = np.clip(np.array(PAPER, float)[None, None, :] + noise, 0, 255).astype(np.uint8)
    img = Image.fromarray(base, "RGB")
    d = ImageDraw.Draw(img)

    # 赤いふち(太い帯 + 内がわの細い線)
    b = int(TEX_W * 0.075)
    d.rectangle([0, 0, TEX_W - 1, TEX_H - 1], outline=color, width=b)
    g = b + 14
    d.rectangle([g, g, TEX_W - 1 - g, TEX_H - 1 - g], outline=color, width=6)

    # 四すみの赤い三角(和凧っぽく)
    c = int(TEX_W * 0.2)
    for (x0, y0, sx, sy) in ((0, 0, 1, 1), (TEX_W, 0, -1, 1), (0, TEX_H, 1, -1), (TEX_W, TEX_H, -1, -1)):
        d.polygon([(x0, y0), (x0 + sx * c, y0), (x0, y0 + sy * c)], fill=color)

    # 「龍」(赤い筆文字 + 墨のふち。遠くからでも読めるように太く)
    f = ImageFont.truetype(FONT_PATH, int(TEX_H * 0.62))
    bb = d.textbbox((0, 0), text, font=f, stroke_width=10)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    x = (TEX_W - tw) / 2 - bb[0]
    y = (TEX_H - th) / 2 - bb[1]
    # うすい影(紙ににじんだ感じ)
    shadow = Image.new("L", img.size, 0)
    ImageDraw.Draw(shadow).text((x + 8, y + 10), text, font=f, fill=110, stroke_width=10, stroke_fill=110)
    shadow = shadow.filter(ImageFilter.GaussianBlur(8))
    img = Image.composite(Image.new("RGB", img.size, (205, 195, 180)), img, shadow)
    d = ImageDraw.Draw(img)
    d.text((x, y), text, font=f, fill=color, stroke_width=10, stroke_fill=INK)
    return img


# ---------------------------------------------------------------------------
# モデル(tank.tkm をコピーして、紙の部分の絵の名前と UV を変える)
# ---------------------------------------------------------------------------
VERT_SIZE = 56   # pos(3f) normal(3f) uv(2f) weights(4f) indices(4h)


def make_tkm(out_tkm, out_tex):
    src = open(SRC_TKM, "rb").read()
    out = bytearray()
    o = 0
    ver, flat, nparts = struct.unpack_from("<BBH", src, o)
    out += src[o:o + 4]; o += 4
    for part in range(nparts):
        nmat, nvert, isz = struct.unpack_from("<IIB3x", src, o)
        out += src[o:o + 12]; o += 12
        names = []
        for m in range(nmat):
            for k in range(5):     # albedo, normal, specular, reflection, refraction
                L = struct.unpack_from("<I", src, o)[0]
                if L > 0:
                    name = src[o + 4:o + 4 + L]
                    o += 4 + L + 1
                else:
                    name = b""
                    o += 4
                if k == 0:
                    names.append(name)
                    if name.lower() == b"tn.dds":     # 紙の部分の絵を、ボス用にする
                        name = out_tex.encode("ascii")
                if name:
                    out += struct.pack("<I", len(name)) + name + b"\0"
                else:
                    out += struct.pack("<I", 0)
        verts = bytearray(src[o:o + nvert * VERT_SIZE]); o += nvert * VERT_SIZE
        tris = []
        tri_bytes = bytearray()
        for m in range(nmat):
            nt = struct.unpack_from("<i", src, o)[0]
            size = 4 + nt * 3 * isz
            tri_bytes += src[o:o + size]
            dt = "<u2" if isz == 2 else "<u4"
            tris.append(np.frombuffer(src, dtype=dt, count=nt * 3, offset=o + 4).astype(np.int64) - 1)
            o += size
        if any(n.lower() == b"tn.dds" for n in names):
            fix_uv(verts, nvert)
        out += verts + tri_bytes
    assert o == len(src), (o, len(src))
    with open(out_tkm, "wb") as f:
        f.write(out)


def fix_uv(verts, nvert):
    """紙の表と裏に、絵がまっすぐ(さかさま・左右反対でなく)見えるように UV を付ける。
    ゲームの座標で、紙は x がうすい向き(表 +X・裏 -X)、y が上、z が横。
    tkm の中は 3ds Max の座標なので、ゲームの (x, y, z) = Max の (x, z, -y)。
    エンジンは v=0 を絵の上はしとして使う。"""
    f = np.frombuffer(bytes(verts), dtype="<f4").reshape(nvert, VERT_SIZE // 4).copy()
    gx, gy, gz = f[:, 0], f[:, 2], -f[:, 1]
    y0, y1 = gy.min(), gy.max()
    z0, z1 = gz.min(), gz.max()
    mid_x = (gx.min() + gx.max()) / 2
    for i in range(nvert):
        v = (y1 - gy[i]) / (y1 - y0)                     # 上はし = 0
        # ※エンジン(DirectX)は左手系なので、+X から見ると右が +Z。
        #   (前は右手系のつもりで逆にしていて、ゲームの中で「龍」が左右反対に見えていた)
        if gx[i] > mid_x:
            u = (gz[i] - z0) / (z1 - z0)                 # +X から見ると、右が +Z
        else:
            u = (z1 - gz[i]) / (z1 - z0)                 # -X から見ると、右が -Z
        f[i, 6], f[i, 7] = u, v
    # 横のうすい面(x がまざっている所)は、上の計算でも、ふちの赤い所になるので、そのままでよい
    raw = bytearray(verts)
    for i in range(nvert):
        struct.pack_into("<2f", raw, i * VERT_SIZE + 24, float(f[i, 6]), float(f[i, 7]))
    verts[:] = raw


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--preview", default="", help="確認用の画像を書き出す(.png)")
    args = parser.parse_args()

    sys.path.insert(0, os.path.join(GAME_DIR, "MapGen"))
    import gen_stage   # ミップマップつきの DDS 書き出しを使う
    gen_stage.OUT = KITE_DIR

    for tkm_name, tex_name, text, color in BOSS_KINDS:
        tex = make_texture(text, color)
        gen_stage.save_dds(tex, tex_name)
        make_tkm(os.path.join(KITE_DIR, tkm_name), tex_name)
        print("作成:", os.path.join(KITE_DIR, tkm_name))
        print("作成:", os.path.join(KITE_DIR, tex_name))
        if args.preview:
            # boss_preview.png → boss_preview.png(龍) / boss_preview_god.png(神)
            root, ext = os.path.splitext(args.preview)
            tex.save(args.preview if tex_name == "boss.DDS" else root + "_god" + ext)
    return 0


if __name__ == "__main__":
    sys.exit(main())
