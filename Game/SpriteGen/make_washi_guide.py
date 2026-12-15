# 和紙色のわくの中に出す、操作案内の画像を作る(墨の線でかいたキー + 筆文字。帯は付けない)
#   python Game/SpriteGen/make_washi_guide.py
# 出力: Game/Assets/sprite/confirm_guide.DDS  … タイトルの「はじめますか？」(えらぶ + 決定 + 戻る)
#       Game/Assets/sprite/back_guide.DDS     … ギャラリー(戻る)
#       Game/SpriteGen/washi_guide_preview.png (確認用)
# (黒い帯 + 白いキーの絵(make_title_guide.py)だと、和紙の上で目立ちすぎるので、別の見た目にした)
#  ※大きさが変わったら、Title.cpp の CONFIRM_GUIDE_WIDTH・GALLERY_GUIDE_WIDTH・WASHI_GUIDE_HEIGHT も合わせる
import math
import os
import random

from PIL import Image, ImageDraw, ImageFont

from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", "Assets", "sprite")
BRUSH_FONT = os.path.join(HERE, "..", "FontGen", "YujiBoku-Regular.ttf")              # 説明
ASCII_FONT = os.path.join(HERE, "..", "FontGen", "ShipporiMinchoB1-ExtraBold.ttf")    # キーの英字(明朝)

SS = 4                           # 4倍でかいてから縮める
H = 44                           # 画像の高さ
CY = H / 2
INK = (92, 80, 70, 255)          # うすめの墨色
SHU = (178, 74, 56, 255)         # くすんだ朱色(使う向き・押すボタン)
KEY_H = 27
LINE = 1.7                       # 線の太さ
GAP_KEY = 6
GAP_LABEL = 11
GAP_ITEM = 52

rand = random.Random(7)


def stroke(d, pts, color=INK, closed=True):
    """筆でかいたように、太さが少しゆれる線"""
    if closed:
        pts = pts + [pts[0]]
    phase = rand.uniform(0, 6.28)
    dist = 0.0
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        length = math.hypot(x1 - x0, y1 - y0)
        n = max(1, int(length * SS))
        for i in range(n + 1):
            t = i / n
            r = LINE / 2 * (1.0 + 0.28 * math.sin((dist + length * t) * 0.11 + phase))
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            d.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], fill=color)
        dist += length


def round_rect(x, y, w, h, r):
    pts = []
    for cx, cy, a0 in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        for i in range(9):
            a = math.radians(a0 + i * 90 / 8)
            pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    return pts


def text_center(d, x, text, size, color=INK):
    f = ImageFont.truetype(ASCII_FONT, int(size * SS))
    b = d.textbbox((0, 0), text, font=f)
    d.text((x * SS - (b[0] + b[2]) / 2, CY * SS - (b[1] + b[3]) / 2), text, font=f, fill=color)


def key(d, x, text):
    size = 17 if len(text) == 1 else 14
    f = ImageFont.truetype(ASCII_FONT, int(size * SS))
    w = max(KEY_H, d.textlength(text, font=f) / SS + 16)
    stroke(d, round_rect(x, CY - KEY_H / 2, w, KEY_H, 5))
    text_center(d, x + w / 2, text, size)
    return x + w


def button(d, x, text):
    r = KEY_H / 2 + 0.5
    stroke(d, [(x + r + math.cos(i * math.pi / 24) * r, CY + math.sin(i * math.pi / 24) * r) for i in range(48)], SHU)
    text_center(d, x + r, text, 16)
    return x + r * 2


def pad(d, x):
    a, t = KEY_H / 2 + 1, 4.6
    cx = x + a
    for sx in (-1, 1):           # 使う向き(左右)だけ朱色でぬる
        x0, x1 = sorted((cx + sx * (t + 1), cx + sx * (a - 2)))
        d.rectangle([x0 * SS, (CY - t + 2) * SS, x1 * SS, (CY + t - 2) * SS], fill=SHU)
    stroke(d, [(cx + px, CY + py) for px, py in (
        (-t, -a), (t, -a), (t, -t), (a, -t), (a, t), (t, t), (t, a), (-t, a), (-t, t), (-a, t), (-a, -t), (-t, -t))])
    return x + a * 2


def mouse(d, x):
    w, h = 20, KEY_H + 2
    y = CY - h / 2
    split = y + h * 0.42
    d.rounded_rectangle([(x + 2.5) * SS, (y + 3) * SS, (x + w / 2 - 1.5) * SS, (split - 1.5) * SS], radius=4 * SS, fill=SHU)
    stroke(d, round_rect(x, y, w, h, 9.5))
    stroke(d, [(x, split), (x + w, split)], closed=False)
    stroke(d, [(x + w / 2, y), (x + w / 2, split)], closed=False)
    return x + w


def label(d, x, text):
    f = ImageFont.truetype(BRUSH_FONT, 25 * SS)
    b = d.textbbox((0, 0), text, font=f)
    d.text((x * SS - b[0], CY * SS - (b[1] + b[3]) / 2), text, font=f, fill=INK, stroke_width=1, stroke_fill=INK)
    return x + (b[2] - b[0]) / SS


def build(items):
    def run(d):
        x = 4
        for n, (parts, text) in enumerate(items):
            if n > 0:
                x += GAP_ITEM
            for i, (func, *args) in enumerate(parts):
                if i > 0:
                    x += GAP_KEY
                x = func(d, x, *args)
            x = label(d, x + GAP_LABEL, text)
        return x + 4

    width = math.ceil(run(ImageDraw.Draw(Image.new("RGBA", (2000 * SS, H * SS)))))
    img = Image.new("RGBA", (width * SS, H * SS), INK[:3] + (0,))
    run(ImageDraw.Draw(img))
    return img.resize((width, H), Image.LANCZOS)


def main():
    select = ([(key, "A"), (key, "D"), (pad,)], "えらぶ")
    decide = ([(mouse,), (key, "Enter"), (button, "A")], "決定")
    back = ([(key, "Esc"), (button, "B")], "戻る")
    guides = [("confirm_guide", build([select, decide, back])), ("back_guide", build([back]))]

    prev = Image.new("RGBA", (guides[0][1].size[0] + 60, 150), (240, 232, 212, 255))
    for i, (name, img) in enumerate(guides):
        save_dds(img, os.path.join(OUT_DIR, name + ".DDS"))
        print(name, img.size)
        prev.alpha_composite(img, (30, 20 + 64 * i))
    prev.convert("RGB").save(os.path.join(HERE, "washi_guide_preview.png"))


if __name__ == "__main__":
    main()
