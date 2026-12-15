# -*- coding: utf-8 -*-
"""
筆文字フォント(TTF/OTF)から、k2Engine(DirectXTK)で使える .spritefont を作る。

使い方(Game フォルダで):
    python FontGen/make_brush_font.py
    python FontGen/make_brush_font.py --ttf FontGen/別のフォント.ttf

  ・できるファイル: Assets/font/brush.spritefont
  ・入れる文字: 半角英数字・記号、ひらがな、カタカナ、よく使う記号、
                それと Result.cpp / Enemy.cpp の L"..." に書いてある漢字など(自動で集める)
    → リザルト画面に新しい漢字を書いたら、このスクリプトをもう一度実行する
  ・フォントに無い文字は「?」になる

文字の幅は、全角 = 1マス、半角 = 半マス にそろえる(等幅)。
こうすると、今までの文字と同じように、表の列がそろう。
"""
import argparse
import os
import re
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.dirname(HERE)

DXGI_FORMAT_R8G8B8A8_UNORM = 28
TEXTURE_WIDTH = 2048
PADDING = 2

# 文字を集めるソース
SOURCE_FILES = ["Result.cpp", "Enemy.cpp", "Title.cpp", "Loading.cpp", "Game.cpp", "Bgm.cpp"]

EXTRA_CHARS = "　、。！？・「」（）〜ー：＋－×＝点体撃破能力付与出現合格不結果得墜数押残時間"


def collect_chars():
    chars = set(chr(c) for c in range(0x20, 0x7F))          # 半角
    chars |= set(chr(c) for c in range(0x3041, 0x3097))     # ひらがな
    chars |= set(chr(c) for c in range(0x30A1, 0x30FB))     # カタカナ
    chars |= set(EXTRA_CHARS)
    for name in SOURCE_FILES:
        path = os.path.join(GAME_DIR, name)
        if not os.path.exists(path):
            continue
        with open(path, encoding="utf-8-sig") as f:
            src = f.read()
        for literal in re.findall(r'L"((?:[^"\\]|\\.)*)"', src):
            for ch in literal:
                if ord(ch) >= 0x80:
                    chars.add(ch)
    return sorted(chars, key=ord)


def is_half(ch):
    return ord(ch) < 0x100


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ttf", default=os.path.join(HERE, "YujiBoku-Regular.ttf"),
                        help="筆文字のフォント(漢字・かな)")
    parser.add_argument("--ascii-ttf", default=os.path.join(HERE, "ShipporiMinchoB1-ExtraBold.ttf"),
                        help="半角(英数字・記号)のフォント。筆文字フォントの数字が読みにくいため")
    parser.add_argument("--ascii-bold", type=int, default=0)
    parser.add_argument("--out", default=os.path.join(GAME_DIR, "Assets", "font", "brush.spritefont"))
    parser.add_argument("--size", type=int, default=96, help="1マス(全角1文字)の大きさ(ピクセル)")
    parser.add_argument("--bold", type=int, default=2, help="太くする量(ピクセル)。0で元のまま")
    parser.add_argument("--preview", default="", help="確認用の画像を書き出す(.png)")
    args = parser.parse_args()

    size = args.size
    bold = args.bold
    font = ImageFont.truetype(args.ttf, size)
    ascent, descent = font.getmetrics()
    line_height = ascent + descent + bold * 2
    ascii_font = ImageFont.truetype(args.ascii_ttf, size)
    ascii_bold = args.ascii_bold

    # 上下の位置あわせ: 全角の文字(「田」で調べる)の真ん中が、マスの真ん中(size/2)に来るようにする
    #  (ゲーム側は、文字の真ん中 = マスの真ん中 として、回転・拡大の中心を決めているため)
    ref_l, ref_t, ref_r, ref_b = font.getbbox("田", anchor="ls", stroke_width=bold)
    y_shift = (ascent + bold + (ref_t + ref_b) * 0.5) - size * 0.5

    chars = collect_chars()

    glyphs = []   # (char, image, xoffset, yoffset, xadvance)
    missing = []
    for ch in chars:
        cell_w = size // 2 if is_half(ch) else size

        if ch == " " or ch == "　":
            img = Image.new("L", (1, 1), 0)
            glyphs.append((ch, img, 0.0, 0.0, float(cell_w - 1)))
            continue

        # 半角(英数字・記号)は、読みやすいフォントで描く
        use_font, use_bold = (ascii_font, ascii_bold) if is_half(ch) else (font, bold)

        # フォントに文字があるか(無いと豆腐になるので外す)
        if use_font.getmask(ch).getbbox() is None:
            missing.append(ch)
            continue

        # 大きめの絵に、ベースライン(文字の下のそろえる線)をそろえて描く
        canvas = Image.new("L", (size * 3, line_height), 0)
        draw = ImageDraw.Draw(canvas)
        draw.text((size, ascent + bold), ch, font=use_font, fill=255, anchor="ls",
                  stroke_width=use_bold, stroke_fill=255)
        bbox = canvas.getbbox()
        if bbox is None:
            missing.append(ch)
            continue
        left, top, right, bottom = bbox
        img = canvas.crop((left, 0, right, line_height))

        # マスより広い文字(M や W など)は、横だけ縮めて入れる
        max_w = cell_w - 2
        if img.size[0] > max_w:
            img = img.resize((max_w, line_height), Image.LANCZOS)

        # 上下の空白を切り取って、マスの真ん中に置く
        vbox = img.getbbox()
        img = img.crop((0, vbox[1], img.size[0], vbox[3]))
        w = img.size[0]
        xoffset = (cell_w - w) * 0.5
        xadvance = cell_w - xoffset - w
        glyphs.append((ch, img, float(xoffset), float(vbox[1]) - y_shift, float(xadvance)))

    if "?" not in [g[0] for g in glyphs]:
        print("エラー: フォントに「?」がありません", file=sys.stderr)
        return 1

    # ---- 1枚の画像にならべる(棚づめ) ----
    placements = []
    x, y, row_h = PADDING, PADDING, 0
    for g in glyphs:
        w, h = g[1].size
        if x + w + PADDING > TEXTURE_WIDTH:
            x = PADDING
            y += row_h + PADDING
            row_h = 0
        placements.append((x, y))
        x += w + PADDING
        row_h = max(row_h, h)
    tex_h = y + row_h + PADDING

    atlas = Image.new("L", (TEXTURE_WIDTH, tex_h), 0)
    for g, (px, py) in zip(glyphs, placements):
        atlas.paste(g[1], (px, py))

    # ---- .spritefont に書き出す ----
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "wb") as f:
        f.write(b"DXTKfont")
        f.write(struct.pack("<I", len(glyphs)))
        for g, (px, py) in zip(glyphs, placements):
            ch, img, xoff, yoff, xadv = g
            w, h = img.size
            f.write(struct.pack("<I4i3f", ord(ch), px, py, px + w, py + h, xoff, yoff, xadv))
        f.write(struct.pack("<f", float(line_height)))
        f.write(struct.pack("<I", ord("?")))
        stride = TEXTURE_WIDTH * 4
        f.write(struct.pack("<5I", TEXTURE_WIDTH, tex_h, DXGI_FORMAT_R8G8B8A8_UNORM, stride, tex_h))
        # 白い文字で、アルファをかけた形(premultiplied)にする
        a = atlas.tobytes()
        rgba = bytearray(len(a) * 4)
        rgba[0::4] = a
        rgba[1::4] = a
        rgba[2::4] = a
        rgba[3::4] = a
        f.write(bytes(rgba))

    print(f"作成: {args.out}")
    print(f"  文字数 {len(glyphs)} / 画像 {TEXTURE_WIDTH}x{tex_h} / ファイル {os.path.getsize(args.out) // 1024} KB")
    if missing:
        print(f"  フォントに無い文字({len(missing)}): {''.join(missing)}")

    if args.preview:
        sample = ["結果　得点 1700点　撃墜数 12", "ノーマル　 3体 x 100点 =   300点",
                  "ボス　　　 撃破!       =  3000点", "合格 不合格 PRESS A BUTTON / CLICK"]
        prev = Image.new("RGB", (size * 18, line_height * len(sample) + 20), (244, 240, 228))
        d = ImageDraw.Draw(prev)
        lookup = {g[0]: (g, p) for g, p in zip(glyphs, placements)}
        for row, text in enumerate(sample):
            cx = 10.0
            for ch in text:
                g, _ = lookup.get(ch, lookup["?"])
                cx += g[2]
                prev.paste((20, 20, 20), (int(cx), int(10 + y_shift + row * line_height + g[3])), g[1])
                cx += g[1].size[0] + g[4]
        prev.save(args.preview)
        print(f"  確認用: {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
