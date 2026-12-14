# -*- coding: utf-8 -*-
"""
屋台の飾り(カウンターの羽子板・羽根と、店主の後ろの羽根の予備)を、1つのモデルにまとめる

  python Game/MapGen/make_yatai_decor.py

出力: Game/Assets/hane_model/yatai_decor.tkm
  ・前はゲームの中で羽根1つずつ(45個)をモデルとして描いていて、とても重かった
    (1つのモデルを、影3回 + Zプリパス + Gバッファ で5回ずつ描くので、45個 × 3パーツ × 5回)
  ・ここで、置き場所に動かした羽根・羽子板を全部くっつけた1つのモデルにしておくと、
    ゲームでは1つのモデルを描くだけですむ
  ・羽根と羽子板の色の画像(hane_model の中)をそのまま使うので、同じフォルダに出す
  ・置き場所や向きを変える時は、下の「置き場所」をいじって、このスクリプトを実行しなおす
    (台・木箱・おぼんは yatai.tkm の中。gen_stage.py の stall() / spare_hane_stock() と合わせる)
"""
import math
import os
import struct

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
MODEL_DIR = os.path.normpath(os.path.join(HERE, "..", "Assets", "hane_model"))
HANE = os.path.join(MODEL_DIR, "hane.tkm")
PADDLE = os.path.join(MODEL_DIR, "iata.tkm")
OUT = os.path.join(MODEL_DIR, "yatai_decor.tkm")

# ---------------------------------------------------------------------------
# 置き場所(ゲームの座標。cm)
# ---------------------------------------------------------------------------
# ---- 屋台のカウンターの飾り(カウンターの上の高さ 36。お客さんは -Z 側から見る) ----
# 羽子板: 台(高さ8)にさして、2本を少し「ハの字」に開いて立てる
DECOR_PADDLE_SCALE = 0.6
DECOR_PADDLE = [   # (位置, 横へのかたむき(Z軸の回転・度))
    ((655.0, 53.6, 792.5), 12.0),    # 台の上(44) + 持ち手の長さ(21 × 0.6) - さしこむ深さ(3)
    ((625.0, 53.6, 792.5), -12.0),
]
# 羽根: 朱色のおぼん(高さ 38.5)の上に、ねかせて3つ置く
#  向き(Y軸の回転)。90度で羽が -X 側、-90度で +X 側を向く(おぼんからはみ出ないように交互に)
DECOR_HANE_SCALE = 0.5
DECOR_HANE = [     # (位置, 向き(Y軸の回転・度))
    ((782.0, 40.5, 784.0), 95.0),    # おぼんの上 + 羽根の下側の厚み(4 × 0.5)
    ((738.0, 40.5, 792.0), -85.0),
    ((784.0, 40.5, 801.0), 100.0),
]

# ---- 店主の後ろの、羽根の予備(台と木箱の大きさは gen_stage.py の SPARE_〇〇 と合わせる) ----
SPARE_HANE_SCALE = 0.5
SPARE_CRATE_X0 = [745.0, 815.0]   # 木箱の左はし(x)
SPARE_CRATE_WIDTH = 60.0          # 木箱の横はば(x)
SPARE_CRATE_Z0 = 1065.0           # 木箱の前のはし(z)
SPARE_CRATE_DEPTH = 30.0          # 木箱の奥行き(z)
SPARE_CRATE_WALL = 2.0            # 木箱の板の厚さ
SPARE_COLUMN_NUM = 6              # 木箱1つの、横の列の数
SPARE_ROW_NUM = 3                 # 木箱1つの、前後の列の数
SPARE_STAND_Y = 64.2              # 立てた羽根の高さ: 台(60) + 木箱の底(1.5) + 羽根の玉の厚み(5.3 × 0.5)
SPARE_STAND_DEG = 90.0            # 羽根を立てる回転(X軸)。羽根が上を向く。もし下を向いていたら -90 にする
SPARE_TILT_DEG = 6.0              # 立てた羽根の、ばらばらなかたむき(最大)
# 台の上にねかせた羽根(高さ = 台(60) + 羽根の下側の厚み(4 × 0.5))
SPARE_LYING = [    # (位置, 向き(Y軸の回転・度))
    ((770.0, 62.0, 1051.0), 95.0),
    ((785.0, 62.0, 1058.0), -80.0),
    ((840.0, 62.0, 1052.0), 88.0),
    ((852.0, 62.0, 1058.0), -95.0),
]


def hash_rate(n):
    """0.0〜1.0 の、番号ごとに決まったばらばらな数(前の C++ の HashRate と同じ計算)"""
    x = (n * 2654435761) & 0xFFFFFFFF
    x ^= x >> 13
    x = (x * 0x5BD1E995) & 0xFFFFFFFF
    x ^= x >> 15
    return (x & 0xFFFF) / 65535.0


# ---------------------------------------------------------------------------
# 回転(エンジンと同じ考え方)
#   Quaternion a; a.Multiply(b) は「a で回してから b で回す」
#   → 行列(縦ベクトルにかける)では R = R_b @ R_a
# ---------------------------------------------------------------------------
def rot_axis(axis, deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    if axis == "x":
        return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
    if axis == "y":
        return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def then(*rots):
    """then(a, b, c) = a で回して、b で回して、c で回す"""
    r = np.eye(3)
    for x in rots:
        r = x @ r
    return r


def placements():
    """[(モデル名, 位置, 回転行列, 大きさ), ...]"""
    out = []
    for pos, tilt in DECOR_PADDLE:
        out.append(("paddle", pos, rot_axis("z", tilt), DECOR_PADDLE_SCALE))
    for pos, yaw in DECOR_HANE:
        out.append(("hane", pos, rot_axis("y", yaw), DECOR_HANE_SCALE))
    inner_w = SPARE_CRATE_WIDTH - SPARE_CRATE_WALL * 2
    inner_d = SPARE_CRATE_DEPTH - SPARE_CRATE_WALL * 2
    step_x = inner_w / SPARE_COLUMN_NUM
    step_z = inner_d / SPARE_ROW_NUM
    index = 0
    for x0 in SPARE_CRATE_X0:
        for row in range(SPARE_ROW_NUM):
            for col in range(SPARE_COLUMN_NUM):
                pos = (x0 + SPARE_CRATE_WALL + step_x * (col + 0.5),
                       SPARE_STAND_Y,
                       SPARE_CRATE_Z0 + SPARE_CRATE_WALL + step_z * (row + 0.5))
                # 立てる → くるっと回す → 少しかたむける(きれいに並びすぎないように)
                r = then(rot_axis("x", SPARE_STAND_DEG),
                         rot_axis("y", hash_rate(index * 3) * 360.0),
                         rot_axis("x", (hash_rate(index * 3 + 1) * 2 - 1) * SPARE_TILT_DEG),
                         rot_axis("z", (hash_rate(index * 3 + 2) * 2 - 1) * SPARE_TILT_DEG))
                out.append(("hane", pos, r, SPARE_HANE_SCALE))
                index += 1
    for pos, yaw in SPARE_LYING:
        out.append(("hane", pos, rot_axis("y", yaw), SPARE_HANE_SCALE))
    return out


# ---------------------------------------------------------------------------
# tkm の読み書き
# ---------------------------------------------------------------------------
def read_tkm(path):
    """[(テクスチャ名5つ, 頂点(N×14 float…の元データ), 三角形のリスト(0始まり))] をメッシュ×マテリアルごとに返す"""
    b = open(path, "rb").read()
    ver, flat, nmesh = struct.unpack_from("<BBH", b, 0)
    o = 4
    parts = []
    for _ in range(nmesh):
        nmat, nvert, isz = struct.unpack_from("<IIB", b, o)
        o += 12
        mats = []
        for _ in range(nmat):
            names = []
            for _ in range(5):
                n = struct.unpack_from("<I", b, o)[0]
                o += 4
                if n:
                    names.append(b[o:o + n])
                    o += n + 1
                else:
                    names.append(b"")
            mats.append(names)
        verts = np.frombuffer(b, np.uint8, nvert * 56, o).reshape(nvert, 56).copy()
        o += nvert * 56
        idt = np.uint16 if isz == 2 else np.uint32
        isize = 2 if isz == 2 else 4
        for m in range(nmat):
            cnt = struct.unpack_from("<i", b, o)[0]
            o += 4
            idx = np.frombuffer(b, idt, cnt * 3, o).astype(np.int64).reshape(cnt, 3) - 1
            o += cnt * 3 * isize
            parts.append((mats[m], verts, idx))
    return flat, parts


def transform(verts, pos, rot, scale):
    """モデルの頂点(Max の座標)を置き場所へ動かして、また Max の座標でかえす"""
    f = verts[:, :48].view(np.float32).reshape(-1, 12).copy()
    p = f[:, 0:3].astype(np.float64)
    n = f[:, 3:6].astype(np.float64)
    # Max → ゲーム(モデルの中の向き): (x, y, z) → (x, z, -y)  ※エンジンの Z-up の補正と同じ
    g = np.stack([p[:, 0], p[:, 2], -p[:, 1]], 1)
    gn = np.stack([n[:, 0], n[:, 2], -n[:, 1]], 1)
    w = (rot @ (g * scale).T).T + np.array(pos)
    wn = (rot @ gn.T).T
    # ゲーム → Max(このモデルも Z-up で読むので、逆の補正をしておく): (x, y, z) → (x, -z, y)
    f[:, 0:3] = np.stack([w[:, 0], -w[:, 2], w[:, 1]], 1)
    f[:, 3:6] = np.stack([wn[:, 0], -wn[:, 2], wn[:, 1]], 1)
    f[:, 8:12] = 0.0                       # スキンの重みはなし(骨を使わない)
    out = verts.copy()
    out[:, :48] = f.view(np.uint8).reshape(-1, 48)
    out[:, 48:56] = np.frombuffer(struct.pack("<4h", -1, -1, -1, -1), np.uint8)
    return out


def main():
    sources = {"hane": read_tkm(HANE), "paddle": read_tkm(PADDLE)}
    flat = sources["hane"][0]
    # マテリアル(テクスチャの組み合わせ)ごとに、頂点と三角形を集める
    mat_keys = []
    mat_tris = {}
    all_verts = []
    base = 0
    for name, pos, rot, scale in placements():
        _, parts = sources[name]
        done = {}
        for mats, verts, idx in parts:
            # 同じメッシュの頂点は1回だけ動かす
            key_v = id(verts)
            if key_v not in done:
                done[key_v] = base
                all_verts.append(transform(verts, pos, rot, scale))
                base += len(verts)
            key = tuple(mats)
            if key not in mat_tris:
                mat_keys.append(key)
                mat_tris[key] = []
            mat_tris[key].append(idx + done[key_v])
    verts = np.concatenate(all_verts)
    print("instances", len(placements()), "verts", len(verts), "materials", len(mat_keys))

    with open(OUT, "wb") as f:
        # flat=1: エンジンの重い「位置が同じ頂点の法線の平均」をしない(読み込みが数秒止まっていたため)
        #  (頂点を共有している所は、エンジンがふつうに法線を平均するので、なめらかさはほぼ同じ)
        f.write(struct.pack("<BBH", 100, 1, 1))
        f.write(struct.pack("<IIB3x", len(mat_keys), len(verts), 4))
        for key in mat_keys:
            for name in key:
                if name:
                    f.write(struct.pack("<I", len(name)) + name + b"\0")
                else:
                    f.write(struct.pack("<I", 0))
        f.write(verts.tobytes())
        for key in mat_keys:
            tris = np.concatenate(mat_tris[key])
            f.write(struct.pack("<i", len(tris)))
            f.write((tris + 1).astype(np.uint32).tobytes())   # インデックスは1始まり
    print("->", OUT)


if __name__ == "__main__":
    main()
