# -*- coding: utf-8 -*-
"""
仮ステージ生成スクリプト（3ds Max なしで tkm を作る）

  python Game/MapGen/gen_stage.py

出力先: Game/Assets/modelData/
  stage.tkm  … 崖上の広場 + 崖 + 谷 + 周りを囲む山
  yatai.tkm  … 屋台3軒（真ん中がプレイヤーの「凧落とし」屋）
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
WORLD = 12000.0          # 地形の端(スカイの半径20000の内側に収める)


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

    # 雪
    a = 235 + rng.integers(-12, 12, (256, 256))
    a = np.clip(a, 0, 255).astype(np.uint8)
    im = Image.fromarray(np.stack([a, a, np.clip(a.astype(int) + 8, 0, 255).astype(np.uint8)], -1), "RGB")
    save_dds(im, "st_snow.dds")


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


def write_tkm(path, meshes, flat):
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
    GRASS, ROCK, SNOW, STONE = 0, 1, 2, 3
    mesh = Mesh(["tex_grass.dds", "tex_rock.dds", "st_snow.dds", "tex_rock.dds"])

    xs = axis_lines(-WORLD, WORLD, -6500, 3500, 100, 300,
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

    def tri(ia, ib, ic):
        P = [np.array((X[i, j], H[i, j], Z[i, j])) for (i, j) in (ia, ib, ic)]
        n = np.cross(P[1] - P[0], P[2] - P[0])
        n = n / (np.linalg.norm(n) + 1e-9)
        avg_y = (P[0][1] + P[1][1] + P[2][1]) / 3
        if n[1] > 0.6 and avg_y < GRASS_MAX_Y:
            mesh.add_tri(GRASS, grass_vert(*ia), grass_vert(*ib), grass_vert(*ic))
            return
        mat = SNOW if (avg_y >= SNOW_Y and n[1] > 0.35) else ROCK
        # 急な面は、向きに合わせて貼り方を変える(縦に伸びないように)
        ax = np.argmax(np.abs(n))
        ids = []
        for p in P:
            if ax == 0:
                uv = (p[2] / UVS, -p[1] / UVS)
            elif ax == 2:
                uv = (p[0] / UVS, -p[1] / UVS)
            else:
                uv = (p[0] / UVS, p[2] / UVS)
            ids.append(mesh.add_vert(tuple(p), uv))
        mesh.add_tri(mat, *ids)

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


def build_yatai():
    mats = ["wood.dds", "st_kohaku.dds", "st_noren.dds", "st_chochin.dds",
            "st_stripe_red.dds", "st_stripe_blue.dds", "st_stripe_orange.dds",
            "st_sign_tako.dds", "st_sign_yaki.dds", "st_sign_wata.dds"]
    WOOD, KOHAKU, NOREN, CHOCHIN, S_RED, S_BLUE, S_ORANGE, G_TAKO, G_YAKI, G_WATA = range(len(mats))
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
        # 前の梁と看板(看板はプレイヤー側 = +X 面)
        box(mesh, WOOD, (fx - 6, 262, z0), (fx + 6, 280, z1), tile=60)
        box(mesh, WOOD, (fx + 4, 205, zc - 160), (fx + 12, 262, zc + 160), face_mats={"+x": sign}, tile=None)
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
        # 提灯
        for k in range(4):
            lz = zc - half_w * 0.75 + k * (half_w * 1.5 / 3)
            lantern(mesh, CHOCHIN, WOOD, (fx - 30, 215, lz), 14, 34)

    stall(0.0, S_RED, G_TAKO)        # プレイヤーの屋台
    stall(-800.0, S_BLUE, G_YAKI)
    stall(800.0, S_ORANGE, G_WATA)
    return mesh


def main():
    os.makedirs(OUT, exist_ok=True)
    make_textures()
    stage = build_stage()
    write_tkm(os.path.join(OUT, "stage.tkm"), [stage], flat=False)
    yatai = build_yatai()
    write_tkm(os.path.join(OUT, "yatai.tkm"), [yatai], flat=True)
    print("stage verts", len(stage.verts), "tris", sum(len(t) for t in stage.tris))
    print("yatai verts", len(yatai.verts), "tris", sum(len(t) for t in yatai.tris))
    print("->", OUT)


if __name__ == "__main__":
    main()
