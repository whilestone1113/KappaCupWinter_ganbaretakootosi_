# -*- coding: utf-8 -*-
"""
タイトル画面の「神業」がまだえらべない時に出す、鍵(錠前)のアイコンを作る。

使い方(Game フォルダで):
    python SpriteGen/make_lock_icon.py

  ・できるファイル: Assets/sprite/icon_lock.DDS (128x128、非圧縮 BGRA、ミップマップなし)
                    SpriteGen/icon_lock_preview.png (確認用)
  ・タイトルの文字と同じ、墨色 + クリーム色のふち(背景の空や雪の上でも見えるように)
  ・Title.cpp の LOCK_ICON_TEXTURE が使う
"""
import os
import struct

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "Assets", "sprite", "icon_lock.DDS")
PREVIEW = os.path.join(HERE, "icon_lock_preview.png")

SIZE = 128
SS = 4                                  # なめらかにするため、大きく描いてから縮める
INK = (22, 22, 28, 255)                 # 墨(Title.cpp の INK_COLOR と同じくらい)
EDGE = (250, 242, 219, 255)             # クリーム色のふち(Title.cpp の TEXT_EDGE_COLOR)
EDGE_W = 7                              # ふちの太さ(縮める前の 1/SS)


def draw_lock(d, color, grow):
    """錠前(上のつる + 下の箱)。grow だけ太らせて描く(ふち用)"""
    s = SS
    # つる(U の字)
    sx0, sx1 = 34, 94
    sy0, sy1 = 14, 72
    w = 13 + grow * 2
    d.arc([(sx0 - grow) * s, (sy0 - grow) * s, (sx1 + grow) * s, (sy1 + 30 + grow) * s],
          180, 360, fill=color, width=w * s)
    d.rectangle([(sx0 - grow) * s, (sy0 + 30) * s, (sx0 + 13 + grow) * s, (sy1 + 2) * s], fill=color)
    d.rectangle([(sx1 - 13 - grow) * s, (sy0 + 30) * s, (sx1 + grow) * s, (sy1 + 2) * s], fill=color)
    # 箱
    d.rounded_rectangle([(18 - grow) * s, (60 - grow) * s, (110 + grow) * s, (118 + grow) * s],
                        radius=(10 + grow) * s, fill=color)


def save_dds(img, path):
    w, h = img.size
    header = b"DDS " + struct.pack("<7I44x", 124, 0x1 | 0x2 | 0x4 | 0x8 | 0x1000, h, w, w * 4, 0, 1)
    header += struct.pack("<2I4s5I", 32, 0x41, b"\0\0\0\0", 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    header += struct.pack("<5I", 0x1000, 0, 0, 0, 0)
    r, g, b, a = img.split()
    with open(path, "wb") as f:
        f.write(header + Image.merge("RGBA", (b, g, r, a)).tobytes())


def main():
    img = Image.new("RGBA", (SIZE * SS, SIZE * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    draw_lock(d, EDGE, EDGE_W // 2)     # ふち
    draw_lock(d, INK, 0)                # 本体
    # かぎ穴(クリーム色)
    s = SS
    d.ellipse([56 * s, 76 * s, 72 * s, 92 * s], fill=EDGE)
    d.polygon([(59 * s, 88 * s), (69 * s, 88 * s), (72 * s, 106 * s), (56 * s, 106 * s)], fill=EDGE)
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    save_dds(img, OUT)
    img.save(PREVIEW)
    print("saved", OUT)


if __name__ == "__main__":
    main()
