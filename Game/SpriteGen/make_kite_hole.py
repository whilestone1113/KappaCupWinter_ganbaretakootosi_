# 凧に球が当たった所に付ける「穴(黒いしみ)」のモデルを作る
#   python Game/SpriteGen/make_kite_hole.py
# 出力: Game/Assets/tako_model/hole.tkm, hole.dds
#
# ・凧の紙は、モデルの中で YZ の面(厚みは X の向き、x = -0.5〜0.6)にあるので、
#   穴も YZ の面に作って、紙の表と裏(x = ±HOLE_X)に1枚ずつ置く
# ・大きさは半径 1(ゲームの中で大きさを決める。Enemy.cpp の HOLE_SIZE)
# ・ふちはギザギザにして、破れた感じにする。まん中は黒、ふちは焦げ茶
import math
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.join(HERE, "..")
OUT_DIR = os.path.join(GAME_DIR, "Assets", "tako_model")

HOLE_X = 1.0          # 紙の面から少しうかせる(紙の厚みは x = -0.5〜0.6)
EDGE_NUM = 18         # ふちの点の数
SEED = 7


def make_texture(gen_stage):
    """まん中が黒、ふちにいくほど焦げ茶になる絵(UV のまん中が穴のまん中)"""
    size = 64
    y, x = np.mgrid[0:size, 0:size]
    r = np.hypot(x - (size - 1) / 2, y - (size - 1) / 2) / (size / 2)
    t = np.clip((r - 0.45) / 0.55, 0.0, 1.0)
    center = np.array([8, 6, 5], dtype=float)
    edge = np.array([70, 42, 24], dtype=float)
    rgb = center[None, None, :] * (1 - t[..., None]) + edge[None, None, :] * t[..., None]
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), "RGB")
    # gen_stage.save_dds(img, name) は gen_stage.OUT に書くので、一時的に書き出し先を変える
    old = gen_stage.OUT
    gen_stage.OUT = OUT_DIR
    try:
        gen_stage.save_dds(img, "hole.dds")
    finally:
        gen_stage.OUT = old


def make_model(gen_stage):
    rng = np.random.default_rng(SEED)
    mesh = gen_stage.Mesh(["hole.dds"])
    # ギザギザのふち(半径 0.7〜1.0)
    edge = []
    for i in range(EDGE_NUM):
        a = 2 * math.pi * i / EDGE_NUM
        rr = 1.0 if i % 2 == 0 else rng.uniform(0.62, 0.82)
        edge.append((math.cos(a) * rr, math.sin(a) * rr))
    for side in (1.0, -1.0):
        x = HOLE_X * side
        c = (x, 0.0, 0.0)
        for i in range(EDGE_NUM):
            (y0, z0), (y1, z1) = edge[i], edge[(i + 1) % EDGE_NUM]
            gen_stage.tri_out(mesh, 0, c, (x, y0, z0), (x, y1, z1),
                              (0.5, 0.5), (0.5 + z0 * 0.5, 0.5 - y0 * 0.5), (0.5 + z1 * 0.5, 0.5 - y1 * 0.5),
                              (side, 0.0, 0.0))
    gen_stage.write_tkm(os.path.join(OUT_DIR, "hole.tkm"), [mesh], flat=True)
    print("hole verts", len(mesh.verts))


def main():
    sys.path.insert(0, os.path.join(GAME_DIR, "MapGen"))
    import gen_stage
    make_texture(gen_stage)
    make_model(gen_stage)
    print("->", OUT_DIR)


if __name__ == "__main__":
    main()
