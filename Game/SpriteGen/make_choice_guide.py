# 店主の質問の下に出す操作案内(キーの絵 + 説明)の画像を作る
#   python Game/SpriteGen/make_choice_guide.py
# 出力: Game/Assets/sprite/choice_guide.DDS (えらぶ + 決定)
#       Game/SpriteGen/choice_guide_preview.png (確認用)
# 見た目はタイトルの操作案内と同じ(make_title_guide.py の部品を使う)
#  ※大きさが変わったら、Shopkeeper.cpp の CHOICE_GUIDE_WIDTH も合わせる
#  (和紙色のわくの中に出す案内は、make_washi_guide.py)
import os

from PIL import Image

from make_loading import save_dds
from make_title_guide import HERE, OUT_DIR, build


def main():
    select = (["key:A", "key:D", "/", "pad:h"], "えらぶ")
    decide = (["mouse:left", "key:Enter", "/", "btn:A"], "決定")
    img = build([select, decide])
    save_dds(img, os.path.join(OUT_DIR, "choice_guide.DDS"))
    print("size", img.size)

    prev = Image.new("RGBA", (img.size[0] + 40, img.size[1] + 40), (150, 132, 108, 255))
    prev.alpha_composite(img, (20, 20))
    prev.convert("RGB").save(os.path.join(HERE, "choice_guide_preview.png"))


if __name__ == "__main__":
    main()
