# -*- coding: utf-8 -*-
"""
店主の見た目(灰色の、丸い頭 + 釣り鐘形の体だけの、シンプルな人の形)を作る

  python Game/MapGen/make_shopkeeper_figure.py

出力: Game/Assets/modelData/shopkeeper_figure.tkm と st_figure_grey.dds
  ・足元(体の底のまん中)が原点。+Y が上。高さ約 113cm
  ・形は「ろくろ」のように、横から見た輪郭を Y 軸のまわりに回して作る
  ・なめらかな陰影にする(エンジンが同じ位置の頂点の法線をまとめてなめらかにする)
"""
import math
import os

import numpy as np
from PIL import Image

import gen_stage as gs

TEX = "st_figure_grey.dds"
GREY = (150, 150, 155)       # 体の色
SEG = 32                     # まわりの分割数

# 体(釣り鐘形)の輪郭: (半径, 高さ)。下から上へ
BODY_PROFILE = [
    (0.0, 0.0), (27.0, 0.0), (30.5, 2.5), (31.5, 7.0), (30.5, 16.0), (28.0, 28.0),
    (24.5, 40.0), (20.5, 51.0), (16.5, 60.0), (12.5, 67.0), (8.0, 72.5), (4.0, 75.5), (0.0, 76.5),
]
# 頭(球)。体との間に少しすき間をあける(絵と同じ)
HEAD_CENTER_Y = 96.0
HEAD_R = 17.0
HEAD_ROWS = 16


def lathe(mesh, profile):
    """(半径, 高さ) の輪郭を Y 軸のまわりに回す"""
    for k in range(len(profile) - 1):
        (r0, y0), (r1, y1) = profile[k], profile[k + 1]
        if r0 == 0.0 and r1 == 0.0:
            continue
        for s in range(SEG):
            a0 = 2 * math.pi * s / SEG
            a1 = 2 * math.pi * (s + 1) / SEG
            p = lambda a, r, y: (math.cos(a) * r, y, math.sin(a) * r)
            q = [p(a0, r0, y0), p(a1, r0, y0), p(a1, r1, y1), p(a0, r1, y1)]
            # 外向き = 面の真ん中から Y 軸を引いた向き(底や頂上のふたは上下の向き)
            c = np.mean(q, axis=0)
            dr = r1 - r0
            dy = y1 - y0
            mid = (a0 + a1) / 2
            out = np.array([math.cos(mid) * dy, -dr, math.sin(mid) * dy])
            if np.linalg.norm(out) < 1e-6:
                out = np.array([c[0], 0.0, c[2]])
            uv = [(s / SEG, k / len(profile)), ((s + 1) / SEG, k / len(profile)),
                  ((s + 1) / SEG, (k + 1) / len(profile)), (s / SEG, (k + 1) / len(profile))]
            mesh.quad(0, *q, *uv, outward=out)


def main():
    os.makedirs(gs.OUT, exist_ok=True)
    gs.save_dds(Image.new("RGB", (16, 16), GREY), TEX)

    mesh = gs.Mesh([TEX])
    lathe(mesh, BODY_PROFILE)
    head = []
    for k in range(HEAD_ROWS + 1):
        t = math.pi * k / HEAD_ROWS              # 0 = 下, pi = 上
        head.append((HEAD_R * math.sin(t), HEAD_CENTER_Y - HEAD_R * math.cos(t)))
    lathe(mesh, head)

    path = os.path.join(gs.OUT, "shopkeeper_figure.tkm")
    gs.write_tkm(path, [mesh], flat=False)
    print("verts", len(mesh.verts), "tris", sum(len(t) for t in mesh.tris))
    print("->", path)


if __name__ == "__main__":
    main()
