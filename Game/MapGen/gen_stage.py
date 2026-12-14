# -*- coding: utf-8 -*-
"""
仮ステージ生成スクリプト（3ds Max なしで tkm を作る）

  python Game/MapGen/gen_stage.py

出力先: Game/Assets/modelData/
  stage.tkm  … 崖上の広場 + 崖 + 谷 + 周りを囲む山
  yatai.tkm  … 屋台3軒（真ん中がプレイヤーの「凧落とし」屋）
               + 広場の後ろの道の飾り(鳥居・提灯)
               + 広場の飾り(門松・縁台と野点傘・幟)
  road_wall.tkm … 道の入口の見えない壁(当たり判定だけに使う。描かない)
  st_*.dds   … 上で使うテクスチャ（看板・紅白幕・提灯など）

座標はゲーム内座標(Y が上)で作って、書き出す時に 3ds Max 座標(Z が上)へ直す。
  ゲーム: +X が奥(山側) / -X が谷側。カメラは最初 -X を向いている。
  崖のふち: x = EDGE_X。広場の高さは y = 0。谷底は y = VALLEY_Y。
"""
import math
import os
import struct

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "Assets", "modelData"))

# ---------------------------------------------------------------------------
# ステージのパラメータ(ここをいじって再生成)
# ---------------------------------------------------------------------------
EDGE_X = -250.0          # 崖のふち(これより -X 側が谷)
PLATEAU_BACK_X = 1400.0  # 広場の奥行き
PLATEAU_HALF_Z = 1300.0  # 広場の横幅の半分
VALLEY_Y = -2500.0       # 谷底の高さ
BASIN_CENTER = (-4300.0, 0.0)  # 谷(盆地)の中心
BASIN_FLOOR_R = 3700.0   # この半径までは平らな谷底
MOUNTAIN_R = 7500.0      # この半径で山の高さが最大
MOUNTAIN_H = 5200.0      # 谷底から山頂までの高さ
SNOW_Y = 2600.0          # これより高い所は雪
GRASS_MAX_Y = 600.0      # 草が生えるのはこの高さまで(それより上の山は岩)
GRASS_MIN_NY = 0.85      # 面の上向きの強さ(法線のy)がこれより大きい、ゆるい地面だけ草(約32度まで)
WORLD = 12000.0          # 地形の端(スカイの半径20000の内側に収める)

# 広場の後ろ(+X側)の山に切りこんだ道(張りぼて。入口は見えない壁でふさぐ)
#  広場の奥のふち(PLATEAU_BACK_X)から +X へまっすぐ進み、途中から右(+Z)へ曲がって山の中に消える
ROAD_HALF_W = 230.0         # 道のはばの半分
ROAD_SHOULDER = 300.0       # 道のわきの、山の斜面になるまでのはば
ROAD_SLOPE = 0.05           # 道の上り坂(1cm進むと何cm上がるか)
ROAD_CURVE_START = 2600.0   # ここから曲がりはじめる(x)
ROAD_CURVE_END = 5200.0     # ここで曲がりおわる(x)
ROAD_CURVE_Z = 1600.0       # 曲がって横にずれる量(+Z)
ROAD_END_X = 6200.0         # 道がここで山にうもれて終わる(x)
ROAD_WALL_X = PLATEAU_BACK_X + 40.0    # 見えない壁の位置(x)
ROAD_WALL_HEIGHT = 1000.0              # 見えない壁の高さ

# プレイヤーの屋台(凧落とし屋)の置き場所
#  広場の右(+Z)がわの、まん中あたり。カウンター(お客さん側)は広場のまん中(-Z)を向く
#  ★動かしたら、Player.cpp の最初の位置と、GameCamera.cpp の最初の向きも合わせる
YATAI_CENTER_X = 690.0      # 屋台のまん中(x)
YATAI_CENTER_Z = 950.0      # 屋台のまん中(z)


# ---------------------------------------------------------------------------
# テクスチャ(非圧縮 BGRA + ミップマップの DDS)
# ---------------------------------------------------------------------------
def save_dds(img: Image.Image, name: str):
    img = img.convert("RGBA")
    w, h = img.size
    mips = []
    cur = img
    while True:
        mips.append(cur)
        if cur.size == (1, 1):
            break
        cur = cur.resize((max(1, cur.size[0] // 2), max(1, cur.size[1] // 2)), Image.BOX)
    hdr = bytearray(128)
    hdr[0:4] = b"DDS "
    struct.pack_into("<7I", hdr, 4, 124, 0x1 | 0x2 | 0x4 | 0x8 | 0x1000 | 0x20000, h, w, w * 4, 0, len(mips))
    # pixel format
    struct.pack_into("<8I", hdr, 76, 32, 0x41, 0, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    struct.pack_into("<I", hdr, 108, 0x1000 | 0x8 | 0x400000)
    body = bytearray()
    for m in mips:
        a = np.asarray(m, dtype=np.uint8)
        body += a[:, :, [2, 1, 0, 3]].tobytes()  # RGBA -> BGRA
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(hdr)
        f.write(body)


def font(size):
    for p in ("C:/Windows/Fonts/HGRGY.TTC", "C:/Windows/Fonts/BIZ-UDGothicB.ttc", "C:/Windows/Fonts/msgothic.ttc"):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def make_textures():
    rng = np.random.default_rng(1)

    def stripes(c1, c2, n, size=256):
        im = Image.new("RGB", (size, size), c1)
        d = ImageDraw.Draw(im)
        sw = size // n
        for i in range(0, n, 2):
            d.rectangle([i * sw, 0, (i + 1) * sw - 1, size], fill=c2)
        return im

    # 屋根(のき先テント)の縞
    save_dds(stripes((235, 235, 225), (200, 30, 35), 8), "st_stripe_red.dds")
    save_dds(stripes((235, 235, 225), (30, 70, 170), 8), "st_stripe_blue.dds")
    save_dds(stripes((235, 235, 225), (230, 120, 20), 8), "st_stripe_orange.dds")
    # 紅白幕(カウンター前)
    save_dds(stripes((245, 245, 240), (210, 25, 40), 16), "st_kohaku.dds")

    # のれん(藍色 + 白いふち)
    im = Image.new("RGB", (256, 256), (25, 45, 110))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 255, 20], fill=(230, 230, 220))
    for x in range(0, 256, 64):
        d.line([x, 20, x, 255], fill=(15, 30, 80), width=3)
    save_dds(im, "st_noren.dds")

    # 看板
    def sign(text, bg, fg, name):
        im = Image.new("RGB", (1024, 256), bg)
        d = ImageDraw.Draw(im)
        d.rectangle([6, 6, 1017, 249], outline=(150, 20, 20), width=14)
        f = font(180)
        bb = d.textbbox((0, 0), text, font=f)
        tw, th = bb[2] - bb[0], bb[3] - bb[1]
        d.text(((1024 - tw) / 2 - bb[0], (256 - th) / 2 - bb[1]), text, font=f, fill=fg)
        save_dds(im, name)

    sign("凧落とし", (245, 230, 190), (20, 20, 20), "st_sign_tako.dds")
    sign("たこ焼き", (250, 240, 200), (170, 20, 20), "st_sign_yaki.dds")
    sign("わたあめ", (255, 225, 235), (200, 40, 110), "st_sign_wata.dds")

    # カウンターに飾る得点表(凧の種類ごとのポイント)
    #  ★ポイントを変えたら、ここも Enemy.cpp の POINT_〇〇 に合わせて作りなおす
    make_scoreboard_texture()

    # 木(屋台・縁台・門松の台など)
    #  前は wood.dds(こい縞もよう)を使っていたが、縞が目立ちすぎるので、うすい木目の絵を作って使う
    #  ・木目はゆるく波打つ線を少しだけ。色の差は小さく、細かいむらを足して、くり返しを目立たなくする
    n = 256
    yy, xx = np.mgrid[0:n, 0:n].astype(float)
    wobble = 6.0 * np.sin(xx / n * 2 * np.pi * 2 + 1.3) + 3.0 * np.sin(xx / n * 2 * np.pi * 5 + 0.4)
    grain = np.sin((yy + wobble) / n * 2 * np.pi * 3)                 # 1枚に3本だけ、ゆるい木目
    fine = np.random.default_rng(31).normal(0.0, 1.0, (n, n))   # ほかの絵の乱数を変えないよう、別の乱数
    fine = (fine + np.roll(fine, 1, 1) + np.roll(fine, -1, 1) + np.roll(fine, 2, 1)) / 4.0   # 横に少しのばしたむら
    shade = 1.0 + 0.045 * grain + 0.035 * fine
    base = np.array([168, 122, 78], dtype=float)
    rgb = np.clip(base[None, None, :] * shade[..., None], 0, 255).astype(np.uint8)
    save_dds(Image.fromarray(rgb, "RGB"), "st_wood.dds")

    # 提灯(赤 + 上下の黒帯 + 祭)
    im = Image.new("RGB", (512, 256), (215, 35, 30))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 511, 28], fill=(25, 20, 20))
    d.rectangle([0, 227, 511, 255], fill=(25, 20, 20))
    for y in range(40, 227, 22):
        d.line([0, y, 511, y], fill=(185, 25, 25), width=2)
    f = font(150)
    for cx in (128, 384):
        bb = d.textbbox((0, 0), "祭", font=f)
        d.text((cx - (bb[2] - bb[0]) / 2 - bb[0], 128 - (bb[3] - bb[1]) / 2 - bb[1]), "祭", font=f, fill=(20, 15, 15))
    save_dds(im, "st_chochin.dds")

    # 松の葉(こい緑 + ざらざら)
    a = np.random.default_rng(5).normal(0, 9, (128, 128))   # (rng は使わない。ほかの絵の模様が変わらないように)
    im = Image.fromarray(np.stack([np.clip(34 + a, 0, 255), np.clip(82 + a * 1.2, 0, 255),
                                   np.clip(52 + a, 0, 255)], -1).astype(np.uint8), "RGB")
    save_dds(im, "st_pine.dds")
    # 竹(緑 + ふし)
    im = Image.new("RGB", (64, 256), (96, 150, 68))
    d = ImageDraw.Draw(im)
    for x in range(0, 64, 8):
        d.line([x, 0, x, 255], fill=(108, 164, 78), width=2)
    for y in (60, 180):
        d.rectangle([0, y, 63, y + 5], fill=(70, 112, 48))
    save_dds(im, "st_take.dds")
    # 幟(白地に朱色のふち。文字はなし)
    im = Image.new("RGB", (128, 512), (246, 240, 228))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 127, 511], outline=(200, 40, 35), width=10)
    d.rectangle([0, 0, 127, 46], fill=(200, 40, 35))
    save_dds(im, "st_nobori.dds")

    # 雪
    a = 235 + rng.integers(-12, 12, (256, 256))
    a = np.clip(a, 0, 255).astype(np.uint8)
    im = Image.fromarray(np.stack([a, a, np.clip(a.astype(int) + 8, 0, 255).astype(np.uint8)], -1), "RGB")
    save_dds(im, "st_snow.dds")

    # 道(土 + 小石 + まん中が少し明るい、ふまれた所)
    size = 512
    base = rng.normal(0, 10, (size, size))
    yy = np.arange(size)[:, None] * np.ones((1, size))
    trod = np.exp(-((yy - size / 2) / (size * 0.22)) ** 2) * 18      # まん中ほど明るい
    r = np.clip(138 + base + trod, 0, 255)
    g = np.clip(112 + base * 0.9 + trod, 0, 255)
    b = np.clip(80 + base * 0.8 + trod * 0.8, 0, 255)
    im = Image.fromarray(np.stack([r, g, b], -1).astype(np.uint8), "RGB")
    d = ImageDraw.Draw(im)
    for _ in range(900):
        x, y = rng.integers(0, size, 2)
        s = int(rng.integers(2, 6))
        c = int(rng.integers(95, 175))
        d.ellipse([x, y, x + s, y + s], fill=(c, c - 8, c - 18))
    save_dds(im, "st_road.dds")

    # 朱色(鳥居)と、墨色(鳥居の上の笠木)
    a = rng.integers(-8, 8, (64, 64))
    im = Image.fromarray(np.stack([np.clip(205 + a, 0, 255), np.clip(58 + a, 0, 255),
                                   np.clip(38 + a, 0, 255)], -1).astype(np.uint8), "RGB")
    save_dds(im, "st_shu.dds")
    im = Image.fromarray(np.stack([np.clip(38 + a, 0, 255), np.clip(34 + a, 0, 255),
                                   np.clip(34 + a, 0, 255)], -1).astype(np.uint8), "RGB")
    save_dds(im, "st_sumi.dds")


SCOREBOARD_ROWS = [      # (凧の種類, ポイント, ロード画面の凧の絵の切り抜き(左, 上, 右, 下))
    #  ※ポイントは Enemy.cpp の POINT_〇〇 と同じにする
    #  ※切り抜きは「ロード画面 1920×1080@2x.png」(3840×2160)の上の座標。カードの凧(四角い所)だけ
    ("ノーマル", 100, (294, 390, 684, 780)),
    ("スピード", 150, (1008, 390, 1398, 780)),
    ("タンク", 200, (1722, 390, 2112, 780)),
    ("能力付与", 100, (2433, 390, 2823, 780)),
    ("ペナルティ", -300, (2433, 390, 2823, 780)),   # 紫の凧。「神業」だけ。当てると減点(絵は能力付与の凧を紫にする)
    ("？？？", 3000, (3060, 384, 3630, 992)),    # ボス。正体はひみつにして、絵もシルエット(影)だけ見せる
]
BOSS_ROW = len(SCOREBOARD_ROWS) - 1           # ボスの行(いちばん下)
LOADING_IMAGE = os.path.join(OUT, "ロード画面 1920×1080@2x.png")
CARD_BG = (231, 218, 192)                     # カードの地の色(切り抜く時に消す)
BOSS_BADGE = (3045, 360, 3150, 470)           # ボスのカードの「伍」の札(凧の左上の角に重なっている)
BOSS_CORNER = (3086, 421)                     # ボスの凧の左上の角(札の下にかくれている所)
BOSS_CENTER = (3349, 698)                     # ボスの凧のまん中(バツの線が交わる所)
BOSS_TOP_SLOPE = -0.0456                      # ボスの凧の上の辺のかたむき(右へ1進むと何下がるか)
SCOREBOARD_ICON = 48                          # 得点表の凧のアイコンの大きさ(px)
PURPLE_ROW = 4                                # ペナルティタイプ(紫の凧)の行(当てると減点)


def kite_icon(src, box, size):
    """ロード画面の凧の絵を切り抜いて、カードの地の色を透明にした size×size の画像を返す"""
    a = np.asarray(src.crop(box)).astype(np.float32)
    dist = np.linalg.norm(a[:, :, :3] - np.array(CARD_BG, np.float32), axis=-1)
    a[:, :, 3] = np.minimum(a[:, :, 3], np.clip((dist - 18.0) / 30.0, 0, 1) * 255)
    h, w = a.shape[:2]
    if box == SCOREBOARD_ROWS[-1][2]:
        # ボス: 札の下にかくれた凧の左上の角を、まわりの色でかき足す
        full = np.asarray(src).astype(np.float32)
        cx, cy = BOSS_CORNER
        left_col = full[cy + 180, cx + 25].copy()      # 左の三角の色
        top_col = full[cy + 20, cx + 220].copy()       # 上の三角の色
        line_col = full[cy + 180, cx + 3].copy()       # ふちの線の色
        diag = (BOSS_CENTER[1] - cy) / (BOSS_CENTER[0] - cx)
        for yy in range(max(0, BOSS_BADGE[1] - box[1]), min(h, BOSS_BADGE[3] - box[1])):
            for xx in range(max(0, BOSS_BADGE[0] - box[0]), min(w, BOSS_BADGE[2] - box[0])):
                X, Y = xx + box[0], yy + box[1]
                top_y = cy + (X - cx) * BOSS_TOP_SLOPE        # 上の辺
                if X < cx or Y < top_y:
                    a[yy, xx, 3] = 0                          # 凧の外
                    continue
                if X - cx < 5 or Y - top_y < 5:
                    c = line_col                              # ふちの線
                elif abs((Y - cy) - (X - cx) * diag) < 3:
                    c = line_col                              # バツの線
                elif (Y - cy) > (X - cx) * diag:
                    c = left_col
                else:
                    c = top_col
                a[yy, xx, :3] = c[:3]
                a[yy, xx, 3] = 255
    else:
        # 凧の下の、足(灰色の棒)の上はしを消す(凧はどれも色つきなので、色のない灰色だけ消す)
        rgb = a[:, :, :3]
        gray = (rgb.max(-1) - rgb.min(-1) < 14) & (rgb.mean(-1) > 130)
        gray[: int(h * 0.8)] = False
        a[gray, 3] = 0
    ic = Image.fromarray(a.astype(np.uint8), "RGBA")
    # 縦横の比はそのままで、size の四角に入れる(透明なふちの色がにじまないよう RGBa で縮める)
    w, h = ic.size
    s = size / max(w, h)
    ic = ic.convert("RGBa").resize((max(1, round(w * s)), max(1, round(h * s))), Image.LANCZOS).convert("RGBA")
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.paste(ic, ((size - ic.size[0]) // 2, (size - ic.size[1]) // 2))
    return out


def make_scoreboard_texture():
    """得点表(和紙に筆文字。上に赤い「得点表」、下に凧の種類とポイント)"""
    import sys
    sys.path.insert(0, os.path.join(HERE, "..", "SpriteGen"))
    global purple_kite
    import make_purple_kite as purple_kite   # 紫の凧の色(ゲームの凧と同じにする)
    size = 512
    rng = np.random.default_rng(7)
    # 和紙(少しざらざら)
    a = 238 + rng.normal(0, 4, (size, size))
    paper = np.stack([np.clip(a + 6, 0, 255), np.clip(a + 1, 0, 255), np.clip(a - 14, 0, 255)], -1)
    im = Image.fromarray(paper.astype(np.uint8), "RGB")
    d = ImageDraw.Draw(im)
    ink = (25, 20, 20)
    red = (185, 25, 25)

    # 見出し「得点表」
    f = font(88)
    t = "得点表"
    bb = d.textbbox((0, 0), t, font=f)
    d.text(((size - (bb[2] - bb[0])) / 2 - bb[0], 34 - bb[1]), t, font=f, fill=red)
    # 見出しの下の赤い二重線
    d.rectangle([40, 140, size - 41, 145], fill=red)
    d.rectangle([40, 152, size - 41, 154], fill=red)

    # 凧の絵のアイコン(左) + 種類(左そろえ)と、ポイント(右そろえ)
    f = font(44)
    top, step = 172, 54
    src = Image.open(LOADING_IMAGE).convert("RGBA")
    name_x = 40 + SCOREBOARD_ICON + 12        # 名前の左はし(アイコンの右)
    for i, (name, pt, box) in enumerate(SCOREBOARD_ROWS):
        y = top + i * step
        bb = d.textbbox((0, 0), name, font=f)
        # アイコンは、文字の高さのまん中にそろえる
        cy = y + (bb[3] - bb[1]) / 2
        ic = kite_icon(src, box, SCOREBOARD_ICON)
        if i == PURPLE_ROW:
            # 紫の凧(能力付与の凧の絵を、ゲームの凧と同じ紫にする)
            ic = purple_kite.to_purple(ic, sat_rate=1.6, value_rate=0.9)
        if i == BOSS_ROW:
            # ボスはシルエットだけ(形はわかるが、色や顔はかくす)
            sil = np.asarray(ic).copy()
            sil[:, :, :3] = (45, 40, 40)
            ic = Image.fromarray(sil, "RGBA")
        base = im.convert("RGBA")
        base.alpha_composite(ic, (40, int(cy - SCOREBOARD_ICON / 2)))
        im.paste(base.convert("RGB"))
        d = ImageDraw.Draw(im)
        s = f"{pt}点" if pt >= 0 else f"-{-pt}点"
        pbb = d.textbbox((0, 0), s, font=f)
        # 名前が長くて点数にくっつく時は、名前の文字を小さくする(高さは下でそろえる)
        room = (size - 48 - (pbb[2] - pbb[0])) - name_x - 14
        nf = f
        while d.textlength(name, font=nf) > room and nf.size > 24:
            nf = font(nf.size - 2)
        nbb = d.textbbox((0, 0), name, font=nf)
        d.text((name_x - nbb[0], y + (bb[3] - bb[1]) - nbb[3]), name, font=nf, fill=ink)
        bb = pbb
        d.text((size - 48 - (bb[2] - bb[0]) - bb[0], y - bb[1]), s, font=f, fill=red if i in (BOSS_ROW, PURPLE_ROW) else ink)
        # 行の間の点線
        if i < len(SCOREBOARD_ROWS) - 1:
            for x in range(48, size - 48, 14):
                d.rectangle([x, y + step - 8, x + 6, y + step - 7], fill=(170, 155, 130))
    save_dds(im, "st_scoreboard.dds")


# ---------------------------------------------------------------------------
# tkm 書き出し
# ---------------------------------------------------------------------------
class Mesh:
    """1つのメッシュパーツ。マテリアルごとに三角形を持つ。"""

    def __init__(self, materials):
        self.materials = materials        # [albedo ファイル名, ...]
        self.verts = []                   # (gx, gy, gz, u, v)  ゲーム座標
        self.tris = [[] for _ in materials]

    def add_vert(self, p, uv):
        self.verts.append((p[0], p[1], p[2], uv[0], uv[1]))
        return len(self.verts) - 1

    def add_tri(self, mat, a, b, c):
        self.tris[mat].append((a, b, c))

    def quad(self, mat, p0, p1, p2, p3, uv0, uv1, uv2, uv3, outward=None):
        """p0→p1→p2→p3 の四角形。outward を渡すと表がそっちを向くよう自動で反転。"""
        if outward is not None:
            n = np.cross(np.subtract(p1, p0), np.subtract(p2, p0))
            if np.dot(n, outward) < 0:
                p1, p3 = p3, p1
                uv1, uv3 = uv3, uv1
        i0 = self.add_vert(p0, uv0)
        i1 = self.add_vert(p1, uv1)
        i2 = self.add_vert(p2, uv2)
        i3 = self.add_vert(p3, uv3)
        self.add_tri(mat, i0, i1, i2)
        self.add_tri(mat, i0, i2, i3)


def drop_unused_materials(m):
    """三角形が1つもないマテリアルを取りのぞく。
    (エンジンはマテリアルごとにインデックスバッファを作るが、大きさ0だと作れずに落ちるため)"""
    used = [i for i, tl in enumerate(m.tris) if len(tl) > 0]
    m.materials = [m.materials[i] for i in used]
    m.tris = [m.tris[i] for i in used]


def write_tkm(path, meshes, flat):
    for m in meshes:
        drop_unused_materials(m)
    with open(path, "wb") as f:
        f.write(struct.pack("<BBH", 100, 1 if flat else 0, len(meshes)))
        for m in meshes:
            f.write(struct.pack("<IIB3x", len(m.materials), len(m.verts), 4))
            for tex in m.materials:
                b = tex.encode("ascii")
                f.write(struct.pack("<I", len(b)) + b + b"\0")
                for _ in range(4):
                    f.write(struct.pack("<I", 0))
            for (gx, gy, gz, u, v) in m.verts:
                # ゲーム(x, y, z) → Max(x, -z, y)   ※エンジンが Max→ゲーム に X軸-90度回転する
                f.write(struct.pack("<12f4h", gx, -gz, gy, 0, 0, 1, u, v, 0, 0, 0, 0, -1, -1, -1, -1))
            for tl in m.tris:
                f.write(struct.pack("<i", len(tl)))
                f.write(np.asarray(tl, dtype=np.uint32).ravel().__add__(1).tobytes())  # インデックスは1始まり


# ---------------------------------------------------------------------------
# 地形
# ---------------------------------------------------------------------------
def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def fbm(x, z, seed=0):
    """sin を重ねた簡単なノイズ(-1〜1くらい)"""
    v = 0.0
    amp = 1.0
    freq = 1.0 / 2600.0
    total = 0.0
    for i in range(5):
        a = 1.7 * i + seed
        rx = x * math.cos(a) - z * math.sin(a)
        rz = x * math.sin(a) + z * math.cos(a)
        v = v + amp * np.sin(rx * freq + 1.3 * i) * np.cos(rz * freq * 1.31 + 0.7 * i)
        total += amp
        amp *= 0.5
        freq *= 2.03
    return v / total


def road_center_z(x):
    """道のまん中の z(途中から右へ曲がる)"""
    return ROAD_CURVE_Z * smoothstep(ROAD_CURVE_START, ROAD_CURVE_END, x)


def road_y(x):
    """道の高さ(広場の奥から、ゆるい上り坂)"""
    return np.maximum(0.0, x - PLATEAU_BACK_X) * ROAD_SLOPE


def road_cut(x, z):
    """道の切り通しの強さ。1.0 = 道の上、0.0 = もとの山"""
    off = np.abs(z - road_center_z(x))
    side = 1.0 - smoothstep(ROAD_HALF_W, ROAD_HALF_W + ROAD_SHOULDER, off)
    end = 1.0 - smoothstep(ROAD_END_X - 800.0, ROAD_END_X, x)
    return np.where(x > PLATEAU_BACK_X, side * end, 0.0)


def height(x, z):
    cx, cz = BASIN_CENTER
    d = np.hypot(x - cx, (z - cz) * 0.9)
    t = smoothstep(BASIN_FLOOR_R, MOUNTAIN_R, d)
    ridge = 1.0 - np.abs(fbm(x, z, 3.0))          # 尾根っぽく
    ring = VALLEY_Y + t * MOUNTAIN_H * (0.55 + 0.6 * ridge) + (1 - t) * fbm(x, z, 9.0) * 60.0

    # 広場の外側(崖より奥)は、広場から離れるほど高くなる山
    dx = np.maximum(0.0, x - PLATEAU_BACK_X)
    dz = np.maximum(0.0, np.abs(z) - PLATEAU_HALF_Z)
    dist = np.hypot(dx, dz)
    wall = 450.0 + dist * 1.1 + fbm(x, z, 5.0) * 400.0 * np.clip(dist / 900.0, 0, 1)
    wall = np.minimum(wall, 4800.0 + fbm(x, z, 7.0) * 500.0)
    behind = np.where(dist <= 0.0, 0.0, np.maximum(wall, ring))
    # 道の所だけ、山を道の高さまでけずる
    cut = road_cut(x, z)
    behind = behind + (road_y(x) - behind) * cut
    return np.where(x < EDGE_X, ring, behind)


def axis_lines(lo, hi, fine_lo, fine_hi, fine, coarse, extra):
    s = set()
    v = lo
    while v < fine_lo:
        s.add(round(v, 2)); v += coarse
    v = fine_lo
    while v < fine_hi:
        s.add(round(v, 2)); v += fine
    v = fine_hi
    while v <= hi:
        s.add(round(v, 2)); v += coarse
    s.update(extra)
    return np.array(sorted(s))


def build_stage():
    GRASS, ROCK, SNOW, STONE, ROAD = 0, 1, 2, 3, 4
    mesh = Mesh(["tex_grass.dds", "tex_rock.dds", "st_snow.dds", "tex_rock.dds", "st_road.dds"])

    xs = axis_lines(-WORLD, WORLD, -6500, ROAD_END_X + 300, 100, 300,
                    [EDGE_X - 8, EDGE_X, PLATEAU_BACK_X, PLATEAU_BACK_X + 8])
    zs = axis_lines(-WORLD, WORLD, -5000, 5000, 100, 300,
                    [-PLATEAU_HALF_Z - 8, -PLATEAU_HALF_Z, PLATEAU_HALF_Z, PLATEAU_HALF_Z + 8])
    X, Z = np.meshgrid(xs, zs, indexing="ij")
    H = height(X, Z)
    nx, nz = len(xs), len(zs)

    UVS = 300.0  # テクスチャ1枚の大きさ(cm)
    grass_idx = {}

    def grass_vert(i, j):
        k = (i, j)
        if k not in grass_idx:
            grass_idx[k] = mesh.add_vert((X[i, j], H[i, j], Z[i, j]), (X[i, j] / UVS, Z[i, j] / UVS))
        return grass_idx[k]

    # 同じ素材・同じ貼り方の三角形どうしは、頂点を共有する
    #  (エンジンは、共有している頂点の法線を平均するので、なめらかに見える。
    #   前は三角形ごとに頂点を分けて「スムーズシェーディング」で平均させていたが、
    #   12万頂点を読み込み時に探すので、とても重かった(Debug で 30秒以上止まっていた))
    #  貼り方(どの向きから絵を投影するか)は、頂点のところの坂の向きで決める
    #  (三角形ごとに決めると、同じ頂点が分かれて、山に筋が見えるため)
    shared_idx = {}
    GX, GZ = np.gradient(H, xs, zs)
    vert_axis = np.argmax(np.abs(np.stack([-GX, np.ones_like(H), -GZ], -1)), axis=-1)

    def shared_vert(k, mat, ax=None):
        key = (k, mat)
        if key not in shared_idx:
            i, j = k
            p = (X[i, j], H[i, j], Z[i, j])
            if ax is None:
                ax = int(vert_axis[i, j])
            if ax == 3:
                uv = (p[2] / UVS, p[0] / UVS)        # 道
            elif ax == 0:
                uv = (p[2] / UVS, -p[1] / UVS)
            elif ax == 2:
                uv = (p[0] / UVS, -p[1] / UVS)
            else:
                uv = (p[0] / UVS, p[2] / UVS)
            shared_idx[key] = mesh.add_vert(p, uv)
        return shared_idx[key]

    def tri(ia, ib, ic):
        P = [np.array((X[i, j], H[i, j], Z[i, j])) for (i, j) in (ia, ib, ic)]
        n = np.cross(P[1] - P[0], P[2] - P[0])
        n = n / (np.linalg.norm(n) + 1e-9)
        avg_y = (P[0][1] + P[1][1] + P[2][1]) / 3
        # 道の上(切り通しの底)は、土の道
        cx_ = (P[0][0] + P[1][0] + P[2][0]) / 3
        cz_ = (P[0][2] + P[1][2] + P[2][2]) / 3
        if n[1] > 0.8 and road_cut(cx_, cz_) > 0.95:
            mesh.add_tri(ROAD, *[shared_vert(k, ROAD, 3) for k in (ia, ib, ic)])
            return
        # 草はゆるい地面だけ(急な斜面まで草にすると、崖に緑の帯が出て浮くので岩にする)
        if n[1] > GRASS_MIN_NY and avg_y < GRASS_MAX_Y:
            mesh.add_tri(GRASS, grass_vert(*ia), grass_vert(*ib), grass_vert(*ic))
            return
        mat = SNOW if (avg_y >= SNOW_Y and n[1] > 0.35) else ROCK
        # 急な面は、向きに合わせて貼り方を変える(縦に伸びないように。向きは頂点ごとに決める)
        mesh.add_tri(mat, *[shared_vert(k, mat) for k in (ia, ib, ic)])

    for i in range(nx - 1):
        for j in range(nz - 1):
            a, b, c, d = (i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)
            # (x0,z0)→(x0,z1)→(x1,z0) の順で +Y が表
            tri(a, b, d)
            tri(b, c, d)

    # 崖のふちの石の柵(低いので弾は上を通る。プレイヤーの目の高さは地面+80くらい)
    box(mesh, STONE, (EDGE_X, 0, -PLATEAU_HALF_Z), (EDGE_X + 22, 28, PLATEAU_HALF_Z), tile=100)
    return mesh


# ---------------------------------------------------------------------------
# 箱・筒などの部品
# ---------------------------------------------------------------------------
FACES = {
    # 名前: (法線, u軸, v軸(下向き))
    "+x": ((1, 0, 0), (0, 0, 1), (0, -1, 0)),    # +X 側から見ると右が +Z
    "-x": ((-1, 0, 0), (0, 0, -1), (0, -1, 0)),
    "+z": ((0, 0, 1), (-1, 0, 0), (0, -1, 0)),
    "-z": ((0, 0, -1), (1, 0, 0), (0, -1, 0)),
    "+y": ((0, 1, 0), (1, 0, 0), (0, 0, 1)),
    "-y": ((0, -1, 0), (1, 0, 0), (0, 0, -1)),
}


def obox(mesh, mat, center, axes, half, face_mats=None, tile=None):
    """向きつきの箱。axes = (x軸, y軸, z軸) の単位ベクトル, half = 半分の大きさ。
    face_mats で面ごとにマテリアルを変えられる({'+x': 3})。
    tile=None なら各面に画像1枚、数値ならその大きさで繰り返す。"""
    c = np.array(center, float)
    A = [np.array(a, float) for a in axes]
    for name, (n, u, v) in FACES.items():
        n, u, v = np.array(n), np.array(u), np.array(v)
        m = (face_mats or {}).get(name, mat)
        # 面の中心と、面の上の u, v 方向(ワールド)と長さ
        fc = c + sum(A[k] * n[k] * half[k] for k in range(3))
        U = sum(A[k] * u[k] for k in range(3)); ul = sum(abs(u[k]) * half[k] for k in range(3))
        V = sum(A[k] * v[k] for k in range(3)); vl = sum(abs(v[k]) * half[k] for k in range(3))
        N = sum(A[k] * n[k] for k in range(3))
        if tile:
            su, sv = ul * 2 / tile, vl * 2 / tile
        else:
            su, sv = 1.0, 1.0
        p0 = fc - U * ul - V * vl
        p1 = fc + U * ul - V * vl
        p2 = fc + U * ul + V * vl
        p3 = fc - U * ul + V * vl
        mesh.quad(m, p0, p1, p2, p3, (0, 0), (su, 0), (su, sv), (0, sv), outward=N)


def box(mesh, mat, pmin, pmax, face_mats=None, tile=None):
    pmin, pmax = np.array(pmin, float), np.array(pmax, float)
    obox(mesh, mat, (pmin + pmax) / 2, ((1, 0, 0), (0, 1, 0), (0, 0, 1)), (pmax - pmin) / 2, face_mats, tile)


def lantern(mesh, mat, cap, center, r, h, seg=10):
    """提灯(ふくらんだ筒 + 上下のふた)"""
    cx, cy, cz = center
    rows = 6
    ring = []
    for k in range(rows + 1):
        t = k / rows
        y = cy + h / 2 - t * h
        rr = r * (0.75 + 0.25 * math.sin(math.pi * t))
        ring.append((y, rr, t))
    for k in range(rows):
        (y0, r0, t0), (y1, r1, t1) = ring[k], ring[k + 1]
        for s in range(seg):
            a0 = 2 * math.pi * s / seg
            a1 = 2 * math.pi * (s + 1) / seg
            p = lambda a, y, rr: (cx + math.cos(a) * rr, y, cz + math.sin(a) * rr)
            mid = (a0 + a1) / 2
            out = (math.cos(mid), 0, math.sin(mid))
            mesh.quad(mat, p(a0, y0, r0), p(a1, y0, r0), p(a1, y1, r1), p(a0, y1, r1),
                      (s / seg, t0), ((s + 1) / seg, t0), ((s + 1) / seg, t1), (s / seg, t1), outward=out)
    box(mesh, cap, (cx - r * 0.8, cy + h / 2, cz - r * 0.8), (cx + r * 0.8, cy + h / 2 + 5, cz + r * 0.8))
    box(mesh, cap, (cx - r * 0.8, cy - h / 2 - 5, cz - r * 0.8), (cx + r * 0.8, cy - h / 2, cz + r * 0.8))
    # つるすひも
    box(mesh, cap, (cx - 1, cy + h / 2 + 5, cz - 1), (cx + 1, cy + h / 2 + 30, cz + 1))


def build_road_wall():
    """道の入口をふさぐ見えない壁(ゲームでは当たり判定だけに使い、描かない)
    道 + わきの斜面まで、すき間なくふさぐ。"""
    mesh = Mesh(["st_wood.dds"])
    half = ROAD_HALF_W + ROAD_SHOULDER + 100.0
    box(mesh, 0, (ROAD_WALL_X - 10, -50, -half), (ROAD_WALL_X + 10, ROAD_WALL_HEIGHT, half))
    return mesh


def build_yatai():
    mats = ["st_wood.dds", "st_kohaku.dds", "st_noren.dds", "st_chochin.dds",
            "st_stripe_red.dds", "st_stripe_blue.dds", "st_stripe_orange.dds",
            "st_sign_tako.dds", "st_sign_yaki.dds", "st_sign_wata.dds",
            "st_shu.dds", "st_sumi.dds", "st_scoreboard.dds",
            "st_pine.dds", "st_take.dds", "st_nobori.dds"]
    WOOD, KOHAKU, NOREN, CHOCHIN, S_RED, S_BLUE, S_ORANGE, G_TAKO, G_YAKI, G_WATA = range(10)
    SHU = mats.index("st_shu.dds")
    SCORE = mats.index("st_scoreboard.dds")
    mesh = Mesh(mats)

    def stall(zc, stripe, sign, half_w=210.0):
        fx = EDGE_X + 35      # 前(谷側)
        bx = 150.0            # 後ろ
        z0, z1 = zc - half_w, zc + half_w
        # カウンター(高さ36。目の高さが80くらいなので、谷を見下ろせるよう低め)
        box(mesh, WOOD, (fx, 0, z0 + 10), (fx + 45, 31, z1 - 10), tile=80)
        box(mesh, WOOD, (fx - 8, 31, z0), (fx + 55, 36, z1), tile=80)
        # カウンターの紅白幕(プレイヤー側)
        box(mesh, KOHAKU, (fx + 45, 2, z0 + 12), (fx + 48, 29, z1 - 12), tile=None)
        # 柱4本
        for px in (fx, bx):
            for pz in (z0, z1):
                box(mesh, WOOD, (px - 5, 0, pz - 5), (px + 5, 280, pz + 5), tile=60)
        # 前の梁と看板(看板はお客さん側 = -X 面。前は +X 面(店の中側)だった)
        box(mesh, WOOD, (fx - 6, 262, z0), (fx + 6, 280, z1), tile=60)
        box(mesh, WOOD, (fx + 4, 205, zc - 160), (fx + 12, 262, zc + 160), face_mats={"-x": sign}, tile=None)
        # 後ろの梁
        box(mesh, WOOD, (bx - 6, 262, z0), (bx + 6, 300, z1), tile=60)
        # 屋根(谷側が低い、ななめのテント)
        p_front = np.array((fx - 50, 282.0, zc))
        p_back = np.array((bx + 25, 318.0, zc))
        along = p_back - p_front
        L = np.linalg.norm(along)
        ax_x = along / L
        ax_z = np.array((0, 0, 1.0))
        ax_y = np.cross(ax_z, ax_x)
        obox(mesh, stripe, (p_front + p_back) / 2, (ax_x, ax_y, ax_z), (L / 2, 2.0, half_w + 25))
        # のき先のたれ(ひらひら)
        box(mesh, stripe, (fx - 52, 250, z0 - 25), (fx - 48, 282, z1 + 25), tile=None)
        # 横の、のれん
        for pz in (z0, z1):
            box(mesh, NOREN, (fx + 6, 170, pz - 2), (bx - 6, 262, pz + 2), tile=None)
        # 提灯(左右のはしの2つだけ。前はまん中にも2つあった)
        for k in (0, 3):
            lz = zc - half_w * 0.75 + k * (half_w * 1.5 / 3)
            lantern(mesh, CHOCHIN, WOOD, (fx - 30, 215, lz), 14, 34)

        # ---- カウンターの上の飾り ----
        #  カウンターの上: x = fx-8 〜 fx+55、高さ y = 36。お客さん側は -X
        #  羽子板と羽根のモデルは、ここで作る台の上に MainMap.cpp で置く
        #  (屋台を回したあとの位置: ゲーム x = 690 - z、ゲーム z = 950 + x + 32.5)
        top = 36.0
        # 得点表(右がわ。お客さんのほうを向いて立てる)
        sz0, sz1 = zc + 116, zc + 184
        box(mesh, WOOD, (fx + 31, 42, sz0), (fx + 35, 108, sz1), tile=40)                      # わく
        box(mesh, WOOD, (fx + 30, 45, sz0 + 3), (fx + 31, 105, sz1 - 3), face_mats={"-x": SCORE}, tile=None)  # 紙
        for pz in (sz0 + 8, sz1 - 18):                                                         # 足
            box(mesh, WOOD, (fx + 15, top, pz), (fx + 49, 42, pz + 10), tile=40)
        # 羽子板を立てる台(まん中より少し右。羽子板2本)
        box(mesh, WOOD, (fx + 15, top, zc + 20), (fx + 35, top + 8, zc + 80), tile=40)
        # 羽根をのせる朱色のおぼん(まん中より少し左)
        box(mesh, SHU, (fx + 10, top, zc - 100), (fx + 40, top + 2.5, zc - 40), tile=None)
        for (a, b) in (((fx + 10, zc - 100), (fx + 12, zc - 40)), ((fx + 38, zc - 100), (fx + 40, zc - 40)),
                       ((fx + 10, zc - 100), (fx + 40, zc - 98)), ((fx + 10, zc - 42), (fx + 40, zc - 40))):
            box(mesh, SHU, (a[0], top, a[1]), (b[0], top + 5, b[1]), tile=None)                 # ふち

    # プレイヤーの屋台(凧落とし屋)だけを置く
    #  stall() は「崖のふちで谷(-X)を向く」形で作るので、別のメッシュで作ってから
    #  回して(カウンターが -Z を向くように)、YATAI_CENTER へ動かす
    #  (前は崖のふちに たこ焼き(z=-800)・凧落とし(z=0)・わたあめ(z=800) の3軒を並べていた)
    whole = mesh
    mesh = Mesh(mats)
    stall(0.0, S_RED, G_TAKO)
    local_cx = ((EDGE_X + 35) + 150.0) * 0.5     # 屋台の前(fx)と後ろ(bx)のまん中
    merge_rotated(whole, mesh, local_cx, YATAI_CENTER_X, YATAI_CENTER_Z)
    mesh = whole

    # 店主の後ろの、羽根の予備(台と木箱。羽根のモデルは MainMap.cpp で箱の中に立てる)
    spare_hane_stock(mesh, WOOD)

    road_props(mesh, WOOD, CHOCHIN, mats.index("st_shu.dds"), mats.index("st_sumi.dds"))
    plaza_props(mesh, mats)
    return mesh


# 店主の後ろの、羽根の予備を置く台と木箱(ゲーム座標。店主は (800, 0, 905) で -Z を向いている)
#  ★ここを動かしたら MainMap.cpp の SPARE_〇〇 も合わせる
SPARE_TABLE = (730.0, 1045.0, 890.0, 1100.0)    # 台の上の面 (x0, z0, x1, z1)
SPARE_TABLE_Y = 60.0                            # 台の高さ
SPARE_CRATES = [(745.0, 805.0), (815.0, 875.0)] # 台の上の木箱(x0, x1)。z は 1065〜1095
SPARE_CRATE_Z = (1065.0, 1095.0)
SPARE_CRATE_H = 15.0                            # 木箱の高さ(羽根が上に出るよう低め)
SPARE_CRATE_WALL = 2.0                          # 木箱の板の厚さ
SPARE_CRATE_FLOOR = 1.5                         # 木箱の底の板の厚さ


def spare_hane_stock(mesh, WOOD):
    x0, z0, x1, z1 = SPARE_TABLE
    y = SPARE_TABLE_Y
    # 台(天板 + 足4本)
    box(mesh, WOOD, (x0, y - 4, z0), (x1, y, z1), tile=60)
    for px in (x0 + 3, x1 - 7):
        for pz in (z0 + 3, z1 - 7):
            box(mesh, WOOD, (px, 0, pz), (px + 4, y - 4, pz + 4), tile=60)
    # 台の上の、ふたのない木箱(羽根を立てて入れる)
    cz0, cz1 = SPARE_CRATE_Z
    w, h = SPARE_CRATE_WALL, SPARE_CRATE_H
    for (cx0, cx1) in SPARE_CRATES:
        box(mesh, WOOD, (cx0, y, cz0), (cx1, y + SPARE_CRATE_FLOOR, cz1), tile=40)   # 底
        box(mesh, WOOD, (cx0, y, cz0), (cx1, y + h, cz0 + w), tile=40)               # 前
        box(mesh, WOOD, (cx0, y, cz1 - w), (cx1, y + h, cz1), tile=40)               # 後ろ
        box(mesh, WOOD, (cx0, y, cz0), (cx0 + w, y + h, cz1), tile=40)               # 左
        box(mesh, WOOD, (cx1 - w, y, cz0), (cx1, y + h, cz1), tile=40)               # 右
    # 台の下の、ふたをした在庫の箱(2つ + 上に1つ)
    box(mesh, WOOD, (745, 0, 1062), (805, 26, 1092), tile=40)
    box(mesh, WOOD, (815, 0, 1062), (875, 26, 1092), tile=40)
    box(mesh, WOOD, (770, 26, 1066), (840, 48, 1090), tile=40)


def merge_rotated(dst, src, local_cx, cx, cz):
    """src の屋台を Y軸で回して dst に足す。
    もとの前(-X、谷側)が -Z を向くように回し、まん中を (cx, cz) に置く。
      回し方: もとの (x, z) → (-z, x)   (+X → +Z、+Z → -X)"""
    base = len(dst.verts)
    for (gx, gy, gz, u, v) in src.verts:
        lx = gx - local_cx
        dst.verts.append((cx - gz, gy, cz + lx, u, v))
    for m, tl in enumerate(src.tris):
        for (a, b, c) in tl:
            dst.tris[m].append((a + base, b + base, c + base))


def road_props(mesh, WOOD, CHOCHIN, SHU, SUMI):
    """広場の後ろの道の飾り(鳥居・提灯)"""
    # ---- 鳥居(道をまたぐ) ----
    tx = PLATEAU_BACK_X + 700.0
    ty = float(road_y(tx))
    tzc = float(road_center_z(tx))
    pz = ROAD_HALF_W - 20.0
    for s in (-1, 1):
        box(mesh, SHU, (tx - 14, ty, tzc + s * pz - 14), (tx + 14, ty + 430, tzc + s * pz + 14), tile=None)
        box(mesh, SUMI, (tx - 20, ty, tzc + s * pz - 20), (tx + 20, ty + 30, tzc + s * pz + 20), tile=None)  # 根元
    box(mesh, SHU, (tx - 10, ty + 330, tzc - pz - 45), (tx + 10, ty + 355, tzc + pz + 45), tile=None)       # 貫
    box(mesh, SHU, (tx - 18, ty + 405, tzc - pz - 80), (tx + 18, ty + 430, tzc + pz + 80), tile=None)       # 島木
    box(mesh, SUMI, (tx - 24, ty + 430, tzc - pz - 100), (tx + 24, ty + 452, tzc + pz + 100), tile=None)    # 笠木
    box(mesh, SHU, (tx - 8, ty + 355, tzc - 18), (tx + 8, ty + 405, tzc + 18), tile=None)                    # 額束

    # ---- 提灯の柱(道の両わきに、山のほうまで続く) ----
    x = PLATEAU_BACK_X + 350.0
    while x < ROAD_END_X - 900.0:
        y0 = float(road_y(x))
        zc = float(road_center_z(x))
        for s in (-1, 1):
            pzz = zc + s * (ROAD_HALF_W - 15.0)
            box(mesh, WOOD, (x - 6, y0, pzz - 6), (x + 6, y0 + 260, pzz + 6), tile=60)            # 柱
            arm_end = pzz - s * 45.0
            box(mesh, WOOD, (x - 3, y0 + 250, min(pzz, arm_end)), (x + 3, y0 + 256, max(pzz, arm_end)), tile=60)  # うで
            lantern(mesh, CHOCHIN, WOOD, (x, y0 + 200, arm_end), 14, 34)
        x += 420.0


# ---------------------------------------------------------------------------
# 広場の飾り(門松・縁台と野点傘・幟)
#  (前は背景の山に提灯の列を立てていたが、不自然なのでやめた)
#  ・広場の飾りは yatai.tkm に入れる(当たり判定あり。描く回数を増やさないよう1つのモデルにまとめる)
#  ★置き場所は、プレイヤーの通り道(広場のまん中・屋台の前・崖の前)をふさがないようにする
# ---------------------------------------------------------------------------
KADOMATSU = [(430.0, 725.0), (950.0, 725.0)]          # 門松(屋台の前の左右)
BENCHES = [(210.0, 780.0, 0.0), (1110.0, 820.0, 0.4)]  # 縁台と野点傘 (x, z, 向き(ラジアン))
NOBORI = [   # 幟 (x, z, 向く方向x, 向く方向z)
    (250.0, -880.0, 0.0, 1.0), (650.0, -880.0, 0.0, 1.0), (1050.0, -880.0, 0.0, 1.0), (1340.0, -330.0, -1.0, 0.0), (1340.0, 330.0, -1.0, 0.0),
]


def tri_out(mesh, mat, p0, p1, p2, uv0, uv1, uv2, outward):
    """三角形1つ。outward のほうが表になるよう、自動で向きを決める"""
    n = np.cross(np.subtract(p1, p0), np.subtract(p2, p0))
    if np.dot(n, outward) < 0:
        p1, p2 = p2, p1
        uv1, uv2 = uv2, uv1
    a = mesh.add_vert(p0, uv0)
    b = mesh.add_vert(p1, uv1)
    c = mesh.add_vert(p2, uv2)
    mesh.add_tri(mat, a, b, c)


def frustum(mesh, mat, cx, cz, y0, r0, y1, r1, seg=8, cap_bottom=False, cap_top=False, phase=0.0):
    """円すい台(r1 = 0 なら円すい)。cap_bottom / cap_top で底・上にふたをする"""
    slope = (r0 - r1) / max(1e-3, (y1 - y0))
    for k in range(seg):
        a0 = phase + 2 * math.pi * k / seg
        a1 = phase + 2 * math.pi * (k + 1) / seg
        mid = (a0 + a1) / 2
        out = (math.cos(mid), slope, math.sin(mid))
        b0 = (cx + math.cos(a0) * r0, y0, cz + math.sin(a0) * r0)
        b1 = (cx + math.cos(a1) * r0, y0, cz + math.sin(a1) * r0)
        u0, u1 = k / seg, (k + 1) / seg
        if r1 < 1e-3:
            tri_out(mesh, mat, b0, b1, (cx, y1, cz), (u0, 1), (u1, 1), ((u0 + u1) / 2, 0), out)
        else:
            t0 = (cx + math.cos(a0) * r1, y1, cz + math.sin(a0) * r1)
            t1 = (cx + math.cos(a1) * r1, y1, cz + math.sin(a1) * r1)
            mesh.quad(mat, b0, b1, t1, t0, (u0, 1), (u1, 1), (u1, 0), (u0, 0), outward=out)
            if cap_top:
                tri_out(mesh, mat, (cx, y1, cz), t0, t1, (0.5, 0.5), (0, 0), (1, 0), (0, 1, 0))
        if cap_bottom:
            tri_out(mesh, mat, (cx, y0, cz), b0, b1, (0.5, 0.5), (0, 0), (1, 0), (0, -1, 0))


def kadomatsu(mesh, WOOD, TAKE, LEAF, x, z):
    """門松(わらの台 + 竹3本 + 松)"""
    frustum(mesh, WOOD, x, z, 0, 30, 48, 26, seg=10, cap_top=True)
    for (dx, dz, h) in ((-6, -4, 150), (7, -3, 125), (0, 8, 100)):
        frustum(mesh, TAKE, x + dx, z + dz, 40, 7, h, 7, seg=8, cap_top=True)
    frustum(mesh, LEAF, x, z, 40, 38, 85, 10, seg=9, cap_bottom=True)


def bench_with_parasol(mesh, WOOD, SHU, x, z, angle):
    """縁台(赤い毛せん)と、野点傘"""
    c, s_ = math.cos(angle), math.sin(angle)
    ax, az = (c, 0, s_), (-s_, 0, c)
    obox(mesh, SHU, (x, 40, z), (ax, (0, 1, 0), az), (95, 3, 32))             # 毛せんをしいた板
    for lx in (-80, 80):
        for lz in (-22, 22):
            px, pz = x + c * lx - s_ * lz, z + s_ * lx + c * lz
            box(mesh, WOOD, (px - 4, 0, pz - 4), (px + 4, 37, pz + 4), tile=40)
    # 傘(縁台のうしろに立てる)
    px, pz = x + s_ * 50, z - c * 50
    box(mesh, WOOD, (px - 3, 0, pz - 3), (px + 3, 265, pz + 3), tile=60)
    frustum(mesh, SHU, px, pz, 215, 150, 262, 6, seg=12, cap_bottom=True)
    frustum(mesh, WOOD, px, pz, 262, 6, 272, 0, seg=6)


def nobori(mats):
    """幟(ローカル座標。絵は -X 側を向く)。merge_transform で置く"""
    m = Mesh(mats)
    WOOD = mats.index("st_wood.dds")
    tex = mats.index("st_nobori.dds")
    box(m, WOOD, (-3, 0, 36), (3, 360, 42), tile=60)                     # さお
    box(m, WOOD, (-2, 340, -38), (2, 344, 42), tile=60)                  # 上の横木
    box(m, WOOD, (-1, 100, -36), (1, 340, 36), face_mats={"-x": tex}, tile=None)   # 旗(うらは木の色)
    return m


def merge_transform(dst, src, angle, tx, tz):
    """src を Y軸で angle 回して (tx, tz) に置き、dst に足す(左右反対にはならない)"""
    c, s_ = math.cos(angle), math.sin(angle)
    base = len(dst.verts)
    for (gx, gy, gz, u, v) in src.verts:
        dst.verts.append((tx + gx * c + gz * s_, gy, tz - gx * s_ + gz * c, u, v))
    for m, tl in enumerate(src.tris):
        for (a, b, c3) in tl:
            dst.tris[m].append((a + base, b + base, c3 + base))


def plaza_props(mesh, mats):
    WOOD = mats.index("st_wood.dds")
    LEAF = mats.index("st_pine.dds")
    TAKE = mats.index("st_take.dds")
    SHU = mats.index("st_shu.dds")
    for (x, z) in KADOMATSU:
        kadomatsu(mesh, WOOD, TAKE, LEAF, x, z)
    for (x, z, a) in BENCHES:
        bench_with_parasol(mesh, WOOD, SHU, x, z, a)
    for (x, z, dx, dz) in NOBORI:
        merge_transform(mesh, nobori(mats), math.atan2(dz, -dx), x, z)


def main():
    os.makedirs(OUT, exist_ok=True)
    make_textures()
    stage = build_stage()
    # flat=True: エンジンの重い「位置が同じ頂点の法線の平均」をしない(頂点の共有で、なめらかにしてある)
    write_tkm(os.path.join(OUT, "stage.tkm"), [stage], flat=True)
    yatai = build_yatai()
    write_tkm(os.path.join(OUT, "yatai.tkm"), [yatai], flat=True)
    write_tkm(os.path.join(OUT, "road_wall.tkm"), [build_road_wall()], flat=True)
    print("stage verts", len(stage.verts), "tris", sum(len(t) for t in stage.tris))
    print("yatai verts", len(yatai.verts), "tris", sum(len(t) for t in yatai.tris))
    print("->", OUT)


if __name__ == "__main__":
    main()
