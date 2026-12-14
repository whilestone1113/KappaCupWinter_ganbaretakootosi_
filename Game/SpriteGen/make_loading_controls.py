# ロード画面の左下の「操作方法」(キーとマウスの絵 + 説明)の画像を作る
#   python Game/SpriteGen/make_loading_controls.py
# 出力: Game/Assets/sprite/loading_controls.DDS (ControlHint.cpp で出す)
#       Game/SpriteGen/loading_controls_preview.png (確認用)
# キーの絵は、タイトル画面の操作案内(make_title_guide.py)と同じ見た目にする
import os

from PIL import Image, ImageDraw

import make_title_guide as g
from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DDS = os.path.join(HERE, "..", "Assets", "sprite", "loading_controls.DDS")
OUT_PREVIEW = os.path.join(HERE, "loading_controls_preview.png")

HEAD_TEXT = "操作方法"
HEAD_COLOR = (255, 209, 102, 255)        # 見出し(金色。前の文字と同じ色)
COLUMN_W = 310                           # 1列のはば
ROWS = [
    [(["key:W", "key:A", "key:S", "key:D"], "移動"), (["mouse:move"], "視点"), (["mouse:left"], "射撃")],
    [(["key:Shift"], "ダッシュ"), (["key:Esc"], "設定"), (["mouse:right"], "覗く")],
]
HEAD_H = 52
PAD = 26


def draw_row(d, row, y_off):
    """1行分を、y_off だけ下にずらしてかく(g の関数は高さ H の帯のまん中にかくので、原点をずらす)"""
    key_f = g.font(g.KEY_FONT, 20, 800)
    small_key_f = g.font(g.KEY_FONT, 15, 800)
    label_f = g.font(g.LABEL_FONT, 30)
    for c, (keys, label) in enumerate(row):
        x = PAD + COLUMN_W * c
        for k in keys:
            if k.startswith("mouse:"):
                x = g.draw_mouse(d, x, k[6:]) + g.GAP_KEY
            else:
                text = k[4:]
                x = g.draw_key(d, x, text, key_f if len(text) <= 1 else small_key_f) + g.GAP_KEY
        x += g.GAP_LABEL - g.GAP_KEY
        g.draw_label(d, x, label, label_f)


def main():
    s = g.SS
    width = PAD * 2 + COLUMN_W * 3 - 60
    height = HEAD_H + g.H * len(ROWS) + 14
    img = Image.new("RGBA", (width * s, height * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # うすい墨の板
    d.rounded_rectangle([0, 0, width * s - 1, height * s - 1], radius=24 * s, fill=g.BAND)
    # 見出し
    head_f = g.font(g.LABEL_FONT, 34)
    bb = d.textbbox((0, 0), HEAD_TEXT, font=head_f)
    d.text((PAD * s - bb[0], (HEAD_H / 2 + 6) * s - (bb[3] - bb[1]) / 2 - bb[1]), HEAD_TEXT, font=head_f, fill=HEAD_COLOR)
    d.line([(PAD * s, (HEAD_H + 2) * s), ((width - PAD) * s, (HEAD_H + 2) * s)], fill=(255, 209, 102, 110), width=2 * s)
    # 説明の行(行ごとに別の絵にかいて、はりつける)
    for r, row in enumerate(ROWS):
        strip = Image.new("RGBA", (width * s, g.H * s), (0, 0, 0, 0))
        draw_row(ImageDraw.Draw(strip), row, 0)
        img.alpha_composite(strip, (0, int((HEAD_H + 6 + g.H * r) * s)))
    img = img.resize((width, height), Image.LANCZOS)
    save_dds(img, OUT_DDS)
    prev = Image.new("RGBA", (width + 40, height + 40), (14, 22, 48, 255))
    prev.alpha_composite(img, (20, 20))
    prev.convert("RGB").save(OUT_PREVIEW)
    print("size", img.size)


if __name__ == "__main__":
    main()
