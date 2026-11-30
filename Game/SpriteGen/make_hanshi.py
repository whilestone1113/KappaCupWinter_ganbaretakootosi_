# -*- coding: utf-8 -*-
"""
リザルト画面の背景(習字の半紙)の画像を作る。

使い方(Game フォルダで):
    python SpriteGen/make_hanshi.py

  ・できるファイル: Assets/sprite/hanshi.DDS
  ・うすいクリーム色の紙に、紙の繊維(すじ)と、まん中の折り目を描く
  ・--seed を変えると、繊維の模様が変わる
"""
import argparse
import math
import os
import random
import struct
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.dirname(HERE)

WIDTH, HEIGHT = 1280, 720     # 画面(1920x1080)いっぱいに広げて使う
PAPER_MARGIN = 28             # 下敷き(黒いフェルト)が見える幅。画面では 1.5倍になる


def make_paper(seed):
    rnd = random.Random(seed)

    # 紙の色(少し黄色がかった白)
    base = (246, 242, 230)
    img = Image.new("RGB", (WIDTH, HEIGHT), base)

    # ムラ(大きくぼかしたノイズ)
    noise = Image.effect_noise((WIDTH // 8, HEIGHT // 8), 30).resize((WIDTH, HEIGHT), Image.BICUBIC)
    noise = noise.filter(ImageFilter.GaussianBlur(6))
    shade = Image.merge("RGB", [noise] * 3)
    img = Image.blend(img, ImageChops.multiply(img, shade.point(lambda v: 200 + v // 5)), 0.35)

    # 繊維(細い曲がったすじ)
    fiber = Image.new("L", (WIDTH, HEIGHT), 0)
    d = ImageDraw.Draw(fiber)
    for _ in range(2600):
        x, y = rnd.uniform(0, WIDTH), rnd.uniform(0, HEIGHT)
        length = rnd.uniform(6, 40)
        angle = rnd.uniform(0, math.pi * 2)
        points = []
        for i in range(6):
            angle += rnd.uniform(-0.4, 0.4)
            x += math.cos(angle) * length / 6
            y += math.sin(angle) * length / 6
            points.append((x, y))
        d.line(points, fill=rnd.randint(25, 70), width=1)
    fiber = fiber.filter(ImageFilter.GaussianBlur(0.6))
    dark = Image.new("RGB", (WIDTH, HEIGHT), (200, 192, 172))
    img = Image.composite(dark, img, fiber)

    # こまかいザラザラ
    grain = Image.effect_noise((WIDTH, HEIGHT), 12).point(lambda v: 128 + (v - 128) // 2)
    img = ImageChops.add(img, Image.merge("RGB", [grain] * 3), scale=1.0, offset=-128)

    # まん中の縦の折り目(左が少し暗く、右が少し明るい)
    fold = Image.new("L", (WIDTH, HEIGHT), 0)
    fd = ImageDraw.Draw(fold)
    cx = WIDTH // 2
    fd.rectangle([cx - 3, 0, cx, HEIGHT], fill=40)
    fold = fold.filter(ImageFilter.GaussianBlur(3))
    img = Image.composite(Image.new("RGB", (WIDTH, HEIGHT), (190, 184, 166)), img, fold)
    light = Image.new("L", (WIDTH, HEIGHT), 0)
    ImageDraw.Draw(light).rectangle([cx + 1, 0, cx + 3, HEIGHT], fill=60)
    light = light.filter(ImageFilter.GaussianBlur(2))
    img = Image.composite(Image.new("RGB", (WIDTH, HEIGHT), (255, 255, 250)), img, light)

    # 紙のふちを少し暗く
    vignette = Image.new("L", (WIDTH, HEIGHT), 0)
    ImageDraw.Draw(vignette).rectangle([PAPER_MARGIN + 30, PAPER_MARGIN + 30,
                                        WIDTH - PAPER_MARGIN - 30, HEIGHT - PAPER_MARGIN - 30], fill=255)
    vignette = vignette.filter(ImageFilter.GaussianBlur(50))
    edge = Image.new("RGB", (WIDTH, HEIGHT), (222, 214, 194))
    img = Image.composite(img, edge, vignette)

    # 下敷き(黒いフェルト)の上に置く
    felt_noise = Image.effect_noise((WIDTH, HEIGHT), 18).filter(ImageFilter.GaussianBlur(0.8))
    felt = Image.merge("RGB", [felt_noise.point(lambda v, k=k: max(0, min(255, k + (v - 128) // 4)))
                               for k in (34, 36, 44)])
    paper_mask = Image.new("L", (WIDTH, HEIGHT), 0)
    ImageDraw.Draw(paper_mask).rectangle([PAPER_MARGIN, PAPER_MARGIN,
                                          WIDTH - PAPER_MARGIN - 1, HEIGHT - PAPER_MARGIN - 1], fill=255)
    # 紙の影(右下に少し)
    shadow = Image.new("L", (WIDTH, HEIGHT), 0)
    ImageDraw.Draw(shadow).rectangle([PAPER_MARGIN + 6, PAPER_MARGIN + 8,
                                      WIDTH - PAPER_MARGIN + 5, HEIGHT - PAPER_MARGIN + 7], fill=150)
    shadow = shadow.filter(ImageFilter.GaussianBlur(6))
    felt = Image.composite(Image.new("RGB", (WIDTH, HEIGHT), (8, 8, 10)), felt, shadow)
    return Image.composite(img, felt, paper_mask)


def save_dds(img, path):
    """圧縮しない DDS(B8G8R8A8)で保存する"""
    w, h = img.size
    rgba = img.convert("RGBA")
    r, g, b, a = rgba.split()
    data = Image.merge("RGBA", (b, g, r, a)).tobytes()   # BGRA の順

    DDSD_CAPS, DDSD_HEIGHT, DDSD_WIDTH, DDSD_PITCH, DDSD_PIXELFORMAT = 0x1, 0x2, 0x4, 0x8, 0x1000
    DDPF_ALPHAPIXELS, DDPF_RGB = 0x1, 0x40
    DDSCAPS_TEXTURE = 0x1000
    header = struct.pack(
        "<4s7I44x" "2I4s5I" "4I4x",
        b"DDS ", 124, DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_PIXELFORMAT,
        h, w, w * 4, 0, 0,
        32, DDPF_RGB | DDPF_ALPHAPIXELS, b"\0\0\0\0", 32,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000,
        DDSCAPS_TEXTURE, 0, 0, 0,
    )
    assert len(header) == 128
    with open(path, "wb") as f:
        f.write(header)
        f.write(data)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default=os.path.join(GAME_DIR, "Assets", "sprite", "hanshi.DDS"))
    parser.add_argument("--seed", type=int, default=7)
    parser.add_argument("--preview", default="", help="確認用の画像を書き出す(.png)")
    args = parser.parse_args()

    img = make_paper(args.seed)
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    save_dds(img, args.out)
    print(f"作成: {args.out} ({WIDTH}x{HEIGHT})")
    if args.preview:
        img.save(args.preview)
    return 0


if __name__ == "__main__":
    sys.exit(main())
