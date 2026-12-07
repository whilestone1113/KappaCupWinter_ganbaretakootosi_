# 能力付与(金の凧)でもらえる能力のアイコンを作る
#   python Game/SpriteGen/make_ability_icons.py
# 出力: Game/Assets/sprite/icon_ability_rapid.DDS    連射(羽根が3つ、つづけて飛ぶ)
#       Game/Assets/sprite/icon_ability_shotgun.DDS  散弾(羽根が5つに広がる)
#       Game/Assets/sprite/icon_ability_hitscan.DDS  即着弾(羽根がビュンと一直線に飛ぶ)
#       Game/SpriteGen/icon_ability_*_preview.png (確認用)
#  どれも 256x256。
#
# 見た目: 能力の色1色だけの、線のアイコン(即着弾のラフ画に合わせた)
#  ・うすく黒い丸(明るい空の上でも見えるように) + 細い円 + まん中の絵
#  ・円はゲームの中で、残り時間の円ゲージの「下じき」になる(PowerUpEffect が同じ半径に点をならべる)
#  ・名前と秒数は、ゲームの中で文字で出す(絵には入れない)
# 能力の色は Player.cpp の GetAbilityColor と合わせる。
import math
import os
import struct

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", "Assets", "sprite")

SIZE = 256
C = SIZE / 2               # まん中
RING_R = 120               # 円の半径(PowerUpEffect の ICON_RING_RATE と合わせる: 120 / 256)
SS = 4                     # なめらかにするため、4倍の大きさでかいてから縮める

# (ファイルの名前, 能力の色)
ABILITIES = [
    ("rapid", (255, 204, 51)),     # 金色
    ("shotgun", (255, 115, 51)),   # だいだい色
    ("hitscan", (102, 230, 255)),  # 水色
]


def P(x, y):
    # まん中からの位置(右・下がプラス)を、4倍の絵の座標に
    return ((C + x) * SS, (C + y) * SS)


def stroke(d, pts, color, width):
    # 角と端が丸い線
    pts = [P(x, y) for x, y in pts]
    d.line(pts, fill=color, width=int(width * SS), joint="curve")
    r = width * SS / 2
    for x, y in (pts[0], pts[-1]):
        d.ellipse([x - r, y - r, x + r, y + r], fill=color)


def dot(d, x, y, r, color):
    cx, cy = P(x, y)
    d.ellipse([cx - r * SS, cy - r * SS, cx + r * SS, cy + r * SS], fill=color)


def shuttle(d, x, y, size, travel_deg, color):
    """羽根つきの羽根(玉 + うしろに広がる3枚の羽)。travel_deg = 飛んでいく向き(0 = 右、90 = 上)"""
    a = math.radians(travel_deg)
    fx, fy = math.cos(a), -math.sin(a)      # 飛ぶ向き(絵は下がプラス)
    dot(d, x, y, size * 0.62, color)        # 玉
    for side in (-1, 0, 1):
        ang = math.atan2(-fy, -fx) + side * math.radians(17)   # うしろ向き ± 17度
        x0 = x + math.cos(ang) * size * 0.95
        y0 = y + math.sin(ang) * size * 0.95
        x1 = x + math.cos(ang) * size * 2.7
        y1 = y + math.sin(ang) * size * 2.7
        stroke(d, [(x0, y0), (x1, y1)], color, size * 0.62)


def speed_line(d, x0, y0, x1, y1, color):
    stroke(d, [(x0, y0), (x1, y1)], color, 6)


def draw_hitscan(d, color):
    # ラフ画のとおり: 羽根が左上へビュンと飛び、右下へスピードの線がのびる
    shuttle(d, -44, -34, 22, 148, color)
    speed_line(d, 0, -62, 88, 4, color)
    speed_line(d, 50, -48, 100, -10, color)
    speed_line(d, -30, 22, 50, 82, color)
    speed_line(d, 30, 34, 76, 70, color)
    speed_line(d, 58, 20, 94, 48, color)


def draw_rapid(d, color):
    # 羽根が3つ、ならんで左上へ(つづけて撃っている感じ)。後ろの羽根ほど小さい
    shuttle(d, -50, -44, 13, 148, color)
    shuttle(d, -6, -6, 11, 148, color)
    shuttle(d, 34, 30, 9, 148, color)
    speed_line(d, 4, -66, 78, -12, color)
    speed_line(d, -76, 8, -20, 52, color)


def draw_shotgun(d, color):
    # 右下の玉から、羽根の玉が5つ、左上へ扇形に広がる
    ox, oy = 34, 32
    for k in range(5):
        ang = math.radians(150 + (k - 2) * 22)          # 左上(150度)を中心に ±44度
        dx, dy = math.cos(ang), -math.sin(ang)
        stroke(d, [(ox + dx * 24, oy + dy * 24), (ox + dx * 92, oy + dy * 92)], color, 6)
        dot(d, ox + dx * 106, oy + dy * 106, 10, color)
    shuttle(d, ox, oy, 14, 150, color)


DRAW = {"rapid": draw_rapid, "shotgun": draw_shotgun, "hitscan": draw_hitscan}


def save_dds(img, path):
    w, h = img.size
    header = b"DDS " + struct.pack("<7I44x", 124, 0x1 | 0x2 | 0x4 | 0x8 | 0x1000, h, w, w * 4, 0, 1)
    header += struct.pack("<2I4s5I", 32, 0x41, b"\0\0\0\0", 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    header += struct.pack("<5I", 0x1000, 0, 0, 0, 0)
    r, g, b, a = img.split()
    with open(path, "wb") as f:
        f.write(header + Image.merge("RGBA", (b, g, r, a)).tobytes())


def main():
    for key, rgb in ABILITIES:
        color = rgb + (255,)
        img = Image.new("RGBA", (SIZE * SS, SIZE * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        # うすく黒い丸(明るい空や雪の上でも、絵が見えるように)と、細い円
        dot(d, 0, 0, RING_R, (0, 0, 0, 90))
        cx, cy = P(0, 0)
        d.ellipse([cx - RING_R * SS, cy - RING_R * SS, cx + RING_R * SS, cy + RING_R * SS],
                  outline=rgb + (110,), width=int(5 * SS))
        DRAW[key](d, color)
        img = img.resize((SIZE, SIZE), Image.LANCZOS)
        save_dds(img, os.path.join(OUT_DIR, "icon_ability_%s.DDS" % key))
        img.save(os.path.join(HERE, "icon_ability_%s_preview.png" % key))
        print("saved", key)


if __name__ == "__main__":
    main()
