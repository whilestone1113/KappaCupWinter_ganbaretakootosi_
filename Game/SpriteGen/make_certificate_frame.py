# -*- coding: utf-8 -*-
"""
リザルト画面の「賞状」の飾りわくの画像を作る(半紙の上に重ねる、すけた画像)。

使い方(Game フォルダで):
    python SpriteGen/make_certificate_frame.py
    python SpriteGen/make_certificate_frame.py --preview frame_preview.png   # 確認用の画像も出す

  ・できるファイル: Assets/sprite/certificate_frame.DDS (1920x1080、まん中はすけている)
  ・朱色の細い線が何本も重なった、角の丸いわく
  ・左上と右下に、梅の花・水引の結び・房のついたひも・模様入りのリボン(のし)
  ・右下の飾りは、スコア票の文字と「合格」のハンコ(Result.cpp)にかからない所に置いている
    (ハンコや文字の位置を動かしたら、ここの位置も見直す)
"""
import argparse
import math
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from make_hanshi import save_dds, make_paper  # noqa: E402

WIDTH, HEIGHT = 1920, 1080   # 画面と同じ大きさ
SS = 2                       # 2倍の大きさで描いてから縮める(ふちをなめらかにする)

# 色
SHU = (222, 62, 50)          # わくの線
RED = (214, 32, 40)          # 梅(赤)・ひも
WHITE = (255, 253, 248)      # 梅(白)
OUTLINE = (110, 40, 25)      # 梅のふち
GOLD = (212, 172, 96)        # しべ
ORANGE = (236, 108, 56)      # リボンの模様
BEIGE = (238, 196, 170)      # 麻の葉の地
ASANOHA = (196, 62, 52)      # 麻の葉の線


def S(v):
    return v * SS


def Wd(v):
    """線の太さ(整数のピクセル)"""
    return max(1, int(round(v * SS)))


def P(x, y):
    return (x * SS, y * SS)


# ---------------------------------------------------------------------------
# わく(角の丸い線を何本も)
# ---------------------------------------------------------------------------
def draw_border(d):
    for k in range(4):
        inset = 64 + k * 10
        r = 52 - k * 10
        d.rounded_rectangle([P(inset, inset), P(WIDTH - inset, HEIGHT - inset)],
                            radius=Wd(r), outline=SHU, width=Wd(3))


# ---------------------------------------------------------------------------
# 梅の花
# ---------------------------------------------------------------------------
def circle(d, cx, cy, r, fill):
    d.ellipse([P(cx - r, cy - r), P(cx + r, cy + r)], fill=fill)


def ume(d, cx, cy, r, petal, center, rot=-90.0):
    """5まいの丸い花びら + まん中の丸 + しべ"""
    pr = r * 0.5
    ow = max(1.5, r * 0.025)
    pts = []
    for k in range(5):
        a = math.radians(rot + 72 * k)
        pts.append((cx + math.cos(a) * r * 0.5, cy + math.sin(a) * r * 0.5))
    for (x, y) in pts:            # ふち
        circle(d, x, y, pr + ow, OUTLINE)
    circle(d, cx, cy, r * 0.5 + ow, OUTLINE)
    for (x, y) in pts:            # 花びら
        circle(d, x, y, pr, petal)
    circle(d, cx, cy, r * 0.52, petal)
    # 花びらの間の、うすい切れこみ
    for k in range(5):
        a = math.radians(rot + 72 * k + 36)
        d.line([P(cx + math.cos(a) * r * 0.3, cy + math.sin(a) * r * 0.3),
                P(cx + math.cos(a) * r * 0.62, cy + math.sin(a) * r * 0.62)],
               fill=OUTLINE, width=Wd(max(1.0, r * 0.018)))
    # まん中の丸
    circle(d, cx, cy, r * 0.3, center)
    # しべ(金の線と点)
    n = 12
    for k in range(n):
        a = math.radians(rot + 360 * k / n)
        d.line([P(cx, cy), P(cx + math.cos(a) * r * 0.3, cy + math.sin(a) * r * 0.3)],
               fill=GOLD, width=Wd(max(1.0, r * 0.02)))
        circle(d, cx + math.cos(a) * r * 0.4, cy + math.sin(a) * r * 0.4, r * 0.055, GOLD)
    circle(d, cx, cy, r * 0.05, GOLD)


# ---------------------------------------------------------------------------
# 水引(あわじ結びっぽく、しま模様の輪を3つからめる)
# ---------------------------------------------------------------------------
def band_arc(d, cx, cy, rad, bw, start, end, stripes=4):
    """しま模様の帯を、円の start〜end 度(時計回り)だけ描く"""
    def arc(r, w, col):
        d.arc([P(cx - r - w / 2, cy - r - w / 2), P(cx + r + w / 2, cy + r + w / 2)],
              start, end, fill=col, width=max(1, int(round(S(w)))))
    arc(rad, bw + 2.0, RED)                         # 帯のふち
    arc(rad, bw, WHITE)                             # 白い地
    step = bw / stripes
    for i in range(stripes):
        arc(rad - bw / 2 + step * (i + 0.5), step * 0.55, RED)   # 赤いすじ


def mizuhiki(d, cx, cy, R):
    lr = R * 0.5                 # 輪の半径
    off = R * 0.4                # 結び目のまん中から、輪のまん中まで
    bw = R * 0.26                # 帯のはば
    centers = []
    for k in range(3):
        a = math.radians(-90 + 120 * k)
        centers.append((cx + math.cos(a) * off, cy + math.sin(a) * off))
    for (x, y) in centers:
        band_arc(d, x, y, lr, bw, 0, 360)
    # からんで見えるように、最初の輪の一部を、最後の輪の上にもう一度描く
    (x0, y0), (x2, y2) = centers[0], centers[2]
    a = math.degrees(math.atan2(y2 - y0, x2 - x0))
    band_arc(d, x0, y0, lr, bw, a - 40, a + 40)
    # 2番目の輪も、最初の輪の上に一部だけ
    (x1, y1) = centers[1]
    a = math.degrees(math.atan2(y0 - y1, x0 - x1))
    band_arc(d, x1, y1, lr, bw, a - 40, a + 40)


# ---------------------------------------------------------------------------
# 房のついたひも
# ---------------------------------------------------------------------------
def catmull_rom(points, n=24):
    pts = [points[0]] + list(points) + [points[-1]]
    out = []
    for i in range(1, len(pts) - 2):
        p0, p1, p2, p3 = pts[i - 1], pts[i], pts[i + 1], pts[i + 2]
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t +
                                    (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2 +
                                    (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3) for j in range(2)))
    out.append(points[-1])
    return out


def cord(d, points, width=6.0):
    """ひも。最後に、小さな結び目と房をつける"""
    curve = catmull_rom(points)
    d.line([P(*p) for p in curve], fill=RED, width=Wd(width), joint="curve")
    (x1, y1), (x0, y0) = curve[-1], curve[-3]
    ang = math.atan2(y1 - y0, x1 - x0)
    ux, uy = math.cos(ang), math.sin(ang)
    vx, vy = -uy, ux
    circle(d, x1, y1, width * 1.2, RED)
    # 房(先が少し細い、しずくの形)
    L, W = width * 7.5, width * 3.6
    bx, by = x1 + ux * width * 1.0, y1 + uy * width * 1.0
    poly = []
    for k in range(41):
        t = math.pi * 2 * k / 40
        along = L * (1 - math.cos(t)) / 2
        side = W / 2 * math.sin(t) * (1.0 - 0.25 * along / L)
        poly.append(P(bx + ux * along + vx * side, by + uy * along + vy * side))
    d.polygon(poly, fill=RED)
    # 房のすじ(少し暗い線)
    for s in (-0.22, 0.0, 0.22):
        d.line([P(bx + ux * L * 0.25 + vx * W * s, by + uy * L * 0.25 + vy * W * s),
                P(bx + ux * L * 0.9 + vx * W * s * 0.7, by + uy * L * 0.9 + vy * W * s * 0.7)],
               fill=(170, 22, 28), width=Wd(1))


# ---------------------------------------------------------------------------
# 模様入りのリボン(のし)
# ---------------------------------------------------------------------------
def pattern_hanabishi():
    """赤い地に、だいだい色の角の丸い四角(まん中に点)を、互いちがいに並べる"""
    img = Image.new("RGB", (S(WIDTH), S(HEIGHT)), RED)
    d = ImageDraw.Draw(img)
    cell = 46
    s = cell * 0.36
    for j in range(-1, int(HEIGHT / (cell * 0.86)) + 2):
        for i in range(-1, WIDTH // cell + 2):
            x = i * cell + (cell / 2 if j % 2 else 0)
            y = j * cell * 0.86
            d.rounded_rectangle([P(x - s, y - s), P(x + s, y + s)], radius=Wd(s * 0.45), fill=ORANGE)
            circle(d, x, y, s * 0.28, (205, 72, 42))
    return img


def pattern_asanoha():
    """麻の葉(三角の格子 + 三角のまん中から角への線)"""
    img = Image.new("RGB", (S(WIDTH), S(HEIGHT)), BEIGE)
    d = ImageDraw.Draw(img)
    a = 40.0
    h = a * math.sqrt(3) / 2
    w = Wd(1.2)

    def v(i, j):
        return (i * a + j * a / 2 - HEIGHT, j * h)

    for j in range(-1, int(HEIGHT / h) + 2):
        for i in range(-1, int((WIDTH + HEIGHT * 1.5) / a) + 2):
            for tri in ((v(i, j), v(i + 1, j), v(i, j + 1)), (v(i + 1, j), v(i + 1, j + 1), v(i, j + 1))):
                gx = sum(p[0] for p in tri) / 3
                gy = sum(p[1] for p in tri) / 3
                if gx < -a or gx > WIDTH + a:
                    continue
                d.polygon([P(*p) for p in tri], outline=ASANOHA)
                for p in tri:
                    d.line([P(gx, gy), P(*p)], fill=ASANOHA, width=w)
    return img


def ribbon(canvas, pattern, poly):
    mask = Image.new("L", canvas.size, 0)
    ImageDraw.Draw(mask).polygon([P(*p) for p in poly], fill=255)
    canvas.paste(pattern, (0, 0), mask)


# ---------------------------------------------------------------------------
def make_frame():
    canvas = Image.new("RGBA", (S(WIDTH), S(HEIGHT)), SHU + (0,))
    d = ImageDraw.Draw(canvas)
    draw_border(d)

    hana = pattern_hanabishi().convert("RGBA")
    asa = pattern_asanoha().convert("RGBA")

    # ---- 左上 ----
    #  (半紙は 画面のはしから 42px の内がわ。飾りは紙の上に収める)
    cord(d, [(108, 300), (80, 380), (124, 470), (90, 560), (98, 610)])
    cord(d, [(100, 302), (142, 400), (78, 520), (114, 620), (110, 680)])
    mizuhiki(d, 262, 102, 58)
    ume(d, 118, 118, 74, RED, WHITE)
    mizuhiki(d, 100, 264, 52)
    ume(d, 218, 218, 54, WHITE, RED, rot=-60)

    # ---- 右下 ----
    #  ハンコ(Result.cpp。まん中 x=590, y=-170、少し左に回っている)は、画面の画像で
    #  右はし (1792, 773)、左下 (1368, 881) くらいまで来るので、それより右・下に置く
    rib = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    ribbon(rib, asa, [(1752, 1080), (1826, 1080), (1842, 790), (1800, 812)])      # たての麻の葉
    ribbon(rib, hana, [(1800, 1080), (1920, 1080), (1920, 540), (1856, 500)])     # たての赤
    ribbon(rib, asa, [(1340, 1004), (1700, 920), (1722, 968), (1362, 1036)])      # 横の麻の葉
    ribbon(rib, hana, [(1300, 1080), (1920, 1080), (1920, 958), (1336, 1022)])    # 横の赤
    # 紙からはみ出た所は切る
    paper = Image.new("L", canvas.size, 0)
    ImageDraw.Draw(paper).rectangle([P(PAPER_IN, PAPER_IN), P(WIDTH - PAPER_IN, HEIGHT - PAPER_IN)], fill=255)
    rib.putalpha(Image.composite(rib.getchannel("A"), paper, paper))
    canvas.alpha_composite(rib)
    d = ImageDraw.Draw(canvas)
    cord(d, [(1560, 958), (1470, 992), (1390, 968), (1300, 982)])
    cord(d, [(1566, 966), (1450, 1012), (1330, 1016), (1240, 1006)])
    mizuhiki(d, 1592, 930, 48)
    ume(d, 1668, 982, 54, WHITE, RED, rot=-70)
    ume(d, 1794, 930, 78, RED, WHITE, rot=-100)

    return canvas.resize((WIDTH, HEIGHT), Image.LANCZOS)


PAPER_IN = 42   # 半紙のふち(make_hanshi.py の PAPER_MARGIN 28 を 1.5倍)


def make_preview(frame):
    """半紙 + わく + 文字の置き場所(灰色の四角)の確認用"""
    paper = make_paper(7).resize((WIDTH, HEIGHT), Image.BICUBIC).convert("RGBA")
    img = Image.alpha_composite(paper, frame)
    d = ImageDraw.Draw(img)

    def box(cx, cy, hw, hh, col=(60, 60, 200)):
        # ゲームの座標(まん中が 0,0。上がプラス) → 画像の座標
        x, y = WIDTH / 2 + cx, HEIGHT / 2 - cy
        d.rectangle([x - hw, y - hh, x + hw, y + hh], outline=col, width=2)

    # (Result.cpp の SetupText の y は、文字のまん中)
    box(0, 360, 2 * 44 * 3.1 / 2, 22 * 3.1)                            # 賞状
    for i in range(5):                                                 # 内訳
        box(-340 + 720 / 2 * 1.15, 240 - 62 * i, 720 / 2 * 1.15, 22 * 1.15)
    box(0, -75, 8 * 44 * 1.55 / 2, 22 * 1.55)                          # 撃破数
    box(-90, -195, 832 / 2, 22 * 2.7)                                  # 得点(5けた)
    box(-90, -305, 5 * 44 * 1.6 / 2, 22 * 1.6)                         # 称号
    box(0, -380, 716 / 2, 22 * 1.05)                                   # 案内
    # ハンコのわく(ななめ。上が+の座標で、左回りに 0.25)
    cx, cy, hw, hh, rot = STAMP_X, -170.0, 189 + 30, 95 + 26, 0.25
    pts = []
    for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        x, y = sx * hw, sy * hh
        gx = cx + x * math.cos(rot) - y * math.sin(rot)
        gy = cy + x * math.sin(rot) + y * math.cos(rot)
        pts.append((WIDTH / 2 + gx, HEIGHT / 2 - gy))
    d.polygon(pts, outline=(200, 0, 0), width=3)
    return img


STAMP_X = 590.0   # Result.cpp のハンコの x


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default=os.path.join(GAME_DIR, "Assets", "sprite", "certificate_frame.DDS"))
    parser.add_argument("--preview", default="", help="確認用の画像を書き出す(.png)")
    args = parser.parse_args()

    frame = make_frame()
    save_dds(frame, args.out)
    print(f"作成: {args.out} ({WIDTH}x{HEIGHT})")
    if args.preview:
        make_preview(frame).save(args.preview)
        print(f"確認用: {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
