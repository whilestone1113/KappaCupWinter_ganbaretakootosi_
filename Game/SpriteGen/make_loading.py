# ロード画面(凧の種類の紹介)の画像を作る
#   python Game/SpriteGen/make_loading.py
# 元の絵: Game/SpriteGen/loading_base.png (1920x1080。書きかえる前の loading.DDS をそのまま PNG にしたもの)
#         ※ Assets/modelData/ロード画面 1920×1080@2x.png は loading.DDS と少しちがう(「新春」の印がある)ので使わない
# 出力  : Game/Assets/sprite/loading.DDS (1920x1080、非圧縮 BGRA、ミップマップなし)
#         Game/SpriteGen/loading_preview.png (確認用)
#
# 元の絵の「能力付与タイプ」のカードは「これを倒すと5秒間、連射が可能になる。」と書いてあるので、
# その説明だけを消して、連射・散弾・即着弾の説明に書きかえる(能力は重ねて使える)。
# (能力の名前と色は Player.cpp の GetAbilityName / GetAbilityColor に合わせる)
import os
import struct

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "loading_base.png")
OUT_DDS = os.path.join(HERE, "..", "Assets", "sprite", "loading.DDS")
OUT_PREVIEW = os.path.join(HERE, "loading_preview.png")

FONT_PATH = "C:/Windows/Fonts/NotoSansJP-VF.ttf"

# ---- 元の絵(1920x1080)の中の位置 ----
ERASE_BOX = (1175, 672, 1467, 845)       # 消す所(元の説明文)
TEXT_LEFT = 1179                         # 文字の左はし(上の「撃墜 100p」と合わせる)
INK = (52, 40, 32)                       # 説明の文字の色(元の絵と同じ、こげ茶)

# 説明(大きい文字)
MAIN_SIZE = 23
MAIN_LINES = ["倒すと能力が1つ増える。", "重ねて使える！"]
MAIN_TOP = 676
MAIN_LINE_GAP = 35

# 能力の一覧(小さい文字)。名前は能力の色(紙の上で読みやすいよう、少し濃くする)
LIST_SIZE = 18
LIST_TOP = 752
LIST_LINE_GAP = 28
LIST_NAME_WIDTH = 75                    # 名前の所のはば(説明の始まりをそろえる)
ABILITIES = [
    ("連射", (176, 122, 0), "すばやく撃てる"),
    ("散弾", (206, 78, 24), "羽根が5つに広がる"),
    ("即着弾", (20, 120, 170), "まっすぐ即命中"),
]

TRACKING = 0.06                          # 文字と文字の間(文字の大きさの何倍あけるか。元の絵に合わせる)


def load_font(size, weight):
    font = ImageFont.truetype(FONT_PATH, size)
    try:
        font.set_variation_by_axes([weight])
    except Exception:
        pass
    return font


def draw_text(draw, x, y, text, font, color):
    # 1文字ずつ、少し間をあけて書く。書き終わった所の x を返す
    for ch in text:
        draw.text((x, y), ch, font=font, fill=color)
        x += draw.textlength(ch, font=font) + font.size * TRACKING
    return x


def save_dds(img, path):
    w, h = img.size
    header = b"DDS " + struct.pack(
        "<7I44x", 124, 0x1 | 0x2 | 0x4 | 0x8 | 0x1000, h, w, w * 4, 0, 1)
    header += struct.pack("<2I4s5I", 32, 0x41, b"\0\0\0\0", 32,
                          0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    header += struct.pack("<5I", 0x1000, 0, 0, 0, 0)
    r, g, b, a = img.split()
    pixels = Image.merge("RGBA", (b, g, r, a)).tobytes()   # BGRA の順にならべる
    with open(path, "wb") as f:
        f.write(header + pixels)


def main():
    img = Image.open(SRC).convert("RGBA")
    draw = ImageDraw.Draw(img)

    # 元の説明文を、紙の色でぬりつぶす
    #  紙の色は上と下で少しだけちがうので、1行ずつ、消す所のすぐ左の色を使う(四角いあとが見えないように)
    left, top, right, bottom = ERASE_BOX
    for y in range(top, bottom + 1):
        color = img.getpixel((left - 3, y))
        draw.line([(left, y), (right, y)], fill=color)

    main_font = load_font(MAIN_SIZE, 500)
    for i, line in enumerate(MAIN_LINES):
        draw_text(draw, TEXT_LEFT, MAIN_TOP + MAIN_LINE_GAP * i, line, main_font, INK)

    name_font = load_font(LIST_SIZE, 800)
    info_font = load_font(LIST_SIZE, 500)
    for i, (name, color, info) in enumerate(ABILITIES):
        y = LIST_TOP + LIST_LINE_GAP * i
        draw_text(draw, TEXT_LEFT, y, name, name_font, color)
        draw_text(draw, TEXT_LEFT + LIST_NAME_WIDTH, y, info, info_font, INK)

    save_dds(img, OUT_DDS)
    img.convert("RGB").save(OUT_PREVIEW)
    print("saved", OUT_DDS)


if __name__ == "__main__":
    main()
