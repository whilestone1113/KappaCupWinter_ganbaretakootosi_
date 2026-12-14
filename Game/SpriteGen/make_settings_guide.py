# 設定画面の下の操作案内(キーの絵 + 説明)の画像を作る
#   python Game/SpriteGen/make_settings_guide.py
# 出力: Game/Assets/sprite/settings_guide.DDS       … 設定のページ(選ぶ・変える・決定・閉じる)
#       Game/Assets/sprite/settings_guide_back.DDS  … 操作方法のページ(設定にもどる)
#       Game/SpriteGen/settings_guide_preview.png (確認用)
# 見た目はタイトル画面の操作案内(make_title_guide.py)と同じ
import os

from PIL import Image

import make_title_guide as g
from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", "Assets", "sprite")
OUT_PREVIEW = os.path.join(HERE, "settings_guide_preview.png")


def main():
    # (SettingsMenu.cpp の操作に合わせる)
    g.GAP_ITEM = 40   # 設定の板(はば1100)に入るよう、項目の間を少しつめる(ゲームでは 0.9 倍で出す)
    guide = g.build([
        (["key:↑", "key:↓", "/", "pad:v"], "選ぶ"),
        (["key:←", "key:→", "/", "pad:h"], "変える"),
        (["key:Enter", "/", "btn:A", "/", "mouse:left"], "決定"),
        (["key:Esc", "/", "btn:B"], "閉じる"),
    ])
    back = g.build([
        (["key:Esc", "/", "btn:B", "/", "mouse:left"], "設定にもどる"),
    ])
    save_dds(guide, os.path.join(OUT_DIR, "settings_guide.DDS"))
    save_dds(back, os.path.join(OUT_DIR, "settings_guide_back.DDS"))
    print("sizes", guide.size, back.size)

    prev = Image.new("RGBA", (guide.size[0] + 40, g.H * 2 + 60), (10, 18, 40, 255))
    prev.alpha_composite(guide, (20, 20))
    prev.alpha_composite(back, (20, g.H + 40))
    prev.convert("RGB").save(OUT_PREVIEW)


if __name__ == "__main__":
    main()
