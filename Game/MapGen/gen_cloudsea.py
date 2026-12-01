# -*- coding: utf-8 -*-
"""
雲海(崖下にたまっている雲)の板モデルを作る

  python Game/MapGen/gen_cloudsea.py

出力: Game/Assets/modelData/cloudsea.tkm
  ・谷の上に、高さを少しずつ変えた大きな板を何枚か重ねる(重ねると、雲に厚みが出る)
  ・雲のもくもくした模様と、端がふわっと消える処理は、シェーダー(Assets/shader/cloudSea.fx)で描く
    → 板はただの四角でよい
  ・雲の高さを変えたら、cloudSea.fx の CLOUD_BASE_Y / CLOUD_TOP_Y も合わせる
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_stage import Mesh, write_tkm, OUT, EDGE_X, WORLD  # noqa: E402

# ---- 雲のパラメータ ----
LAYER_YS = [-1500.0, -1400.0, -1300.0, -1200.0]   # 板の高さ(下から)。崖の上は y = 0
NEAR_X = EDGE_X + 50.0      # 崖側の端(崖の壁に少しめり込ませて、すき間を作らない)
FAR_X = -WORLD              # 谷の奥側の端
HALF_Z = WORLD              # 横幅の半分

# テクスチャはシェーダーで使わないが、tkm にはマテリアルが要るので、ある画像を指定しておく
TEXTURE = "st_snow.dds"


def main():
    mesh = Mesh([TEXTURE])
    for y in LAYER_YS:
        # 上から見て表になる向きで作る(裏からも見えるよう、ゲーム側でカリングなしにする)
        mesh.quad(0,
                  (FAR_X, y, -HALF_Z), (FAR_X, y, HALF_Z), (NEAR_X, y, HALF_Z), (NEAR_X, y, -HALF_Z),
                  (0, 0), (0, 1), (1, 1), (1, 0),
                  outward=(0, 1, 0))
    path = os.path.join(OUT, "cloudsea.tkm")
    write_tkm(path, [mesh], flat=True)
    print("作成:", path, " 板の枚数", len(LAYER_YS))


if __name__ == "__main__":
    main()
