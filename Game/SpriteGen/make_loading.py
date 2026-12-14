# ロード画面(凧の種類の紹介)の画像を作る
#   python Game/SpriteGen/make_loading.py
# 元の絵: Game/SpriteGen/loading_base.png (1920x1080。書きかえる前の loading.DDS をそのまま PNG にしたもの)
#         ※ Assets/modelData/ロード画面 1920×1080@2x.png は loading.DDS と少しちがう(「新春」の印がある)ので使わない
# 出力  : Game/Assets/sprite/loading.DDS (1920x1080、非圧縮 BGRA、ミップマップなし)
#         Game/Assets/sprite/kite_zukan.DDS (設定画面の凧図鑑。6枚のカードの所だけ。1800x720)
#         Game/SpriteGen/loading_preview.png (確認用)
#
# 元の絵の「能力付与タイプ」のカードは「これを倒すと5秒間、連射が可能になる。」と書いてあるので、
# その説明だけを消して、連射・散弾・即着弾の説明に書きかえる(能力は重ねて使える)。
# また、カードを6枚にして、伍にペナルティタイプ(紫の凧。「神業」だけ。当てると減点・見逃すと加点)を足す(ボスは陸)。
# (能力の名前と色は Player.cpp の GetAbilityName / GetAbilityColor に合わせる)
import os
import struct

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "loading_base.png")
OUT_DDS = os.path.join(HERE, "..", "Assets", "sprite", "loading.DDS")
OUT_PREVIEW = os.path.join(HERE, "loading_preview.png")
OUT_ZUKAN_DDS = os.path.join(HERE, "..", "Assets", "sprite", "kite_zukan.DDS")   # 設定画面の凧図鑑
ZUKAN_BOX = (60, 148, 1860, 868)         # 凧図鑑に使う所(6枚のカード + まわりを少し)。大きさ 1800x720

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

# ---- カードを6枚にする(伍: ペナルティタイプ(紫の凧。「神業」だけ)を足して、ボスは陸にする) ----
#  元の絵の5枚のカードを切りぬいて、少し小さくして6枚ならべる(画面の左右のはしは元の絵と同じ)
#  ★点数は Enemy.cpp の PURPLE_PENALTY / PURPLE_ESCAPE_BONUS と同じにする
PURPLE_PENALTY = 300        # 紫の凧に当てた時の減点
PURPLE_ESCAPE_BONUS = 100   # 紫の凧が逃げきった時にもらえる点
SERIF_PATH = "C:/Windows/Fonts/NotoSerifJP-VF.ttf"   # カードの見出しと同じ明朝
CARD_LEFTS = [80, 437, 794, 1150, 1507]  # 元の絵のカードの左はし(壱〜伍)
CARD_TOP = 164
CARD_W, CARD_H = 333, 690                # 元の絵のカード1枚の大きさ(ふちも入れて)
CARD_GAP = 20                            # 新しいならべ方の、カードとカードの間
AREA = (80, 1840)                        # カードをならべる所の左はし・右はし
STRETCH_ROW = 675                        # カードを縦にのばす時、くり返す行(文字より下・下のふちより上)
CARD_PAPER = (244, 234, 216)             # カードの下の紙の色
CARD_ART_BG = (230, 217, 192)            # カードの絵の所の色
BADGE_RED = (178, 37, 29)                # 番号の札(朱色)
POINT_RED = (178, 37, 29)                # 「撃墜 100p」の色
BONUS_GREEN = (40, 120, 40)
KITE_BOX = (70, 30, 290, 384)            # カードの中の、凧の絵がある所(番号の札より右下)
BADGE_BOX = (17, 17, 64, 68)             # カードの中の、番号の札
PATTERN = 40                             # 背景の七宝もようのくり返しの大きさ


def clean_pattern(img):
    """背景の七宝もようを1つ分(40x40)取り出す。羽子板などの絵が入らないよう、たくさんの所の中央値を使う"""
    import numpy as np
    a = np.asarray(img.convert("RGB"))
    tiles = [a[y:y + PATTERN, x:x + PATTERN] for y in range(880, 1080 - PATTERN + 1, PATTERN)
             for x in range(0, 1920 - PATTERN + 1, PATTERN)]
    return Image.fromarray(np.median(np.stack(tiles), axis=0).astype("uint8"))


def erase_rows(card, top, bottom, left=12, right=CARD_W - 12):
    # 1行ずつ、左はしの紙の色でぬりつぶす(紙の色は上と下で少しちがう)
    draw = ImageDraw.Draw(card)
    for y in range(top, bottom + 1):
        draw.line([(left, y), (right, y)], fill=card.getpixel((left - 4, y)))


def serif(size):
    font = ImageFont.truetype(SERIF_PATH, size)
    try:
        font.set_variation_by_axes([900])
    except Exception:
        pass
    return font


def make_penalty_card(cards):
    """伍: ペナルティタイプ。壱のカードを元に、凧の絵は能力付与の凧を紫にしたもの"""
    import make_purple_kite   # 凧の絵を紫にする(モデルの色と同じにする)

    card = cards[0].copy()
    # 凧の絵: 能力付与のカードの凧(地の色は透明にして紫にする)
    kite = cards[3].crop(KITE_BOX)
    a = kite.load()
    for yy in range(kite.size[1]):
        for xx in range(kite.size[0]):
            r, g, b, _ = a[xx, yy]
            if abs(r - CARD_ART_BG[0]) + abs(g - CARD_ART_BG[1]) + abs(b - CARD_ART_BG[2]) < 40:
                a[xx, yy] = (0, 0, 0, 0)
    kite = make_purple_kite.to_purple(kite, sat_rate=1.6, value_rate=0.9)
    # 壱の凧を消して(1行ずつ、すぐ左の絵の地の色でぬる)から置く
    erase_rows(card, KITE_BOX[1], KITE_BOX[3], KITE_BOX[0], KITE_BOX[2])
    card.alpha_composite(kite, KITE_BOX[:2])
    card = rewrite_badge(card, "伍")

    # 文字を消して書きなおす
    erase_rows(card, 420, 600)
    draw = ImageDraw.Draw(card)
    draw_text(draw, 28, 0, "ペナルティタイプ", serif(30), INK, tracking=0.12, top=429)
    draw_text(draw, 27, 480, "撃墜 −%dp" % PURPLE_PENALTY, load_font(16, 800), POINT_RED, top=480)
    info = load_font(MAIN_SIZE, 500)
    draw_text(draw, 28, 518, "「神業」だけに出る。", info, INK, top=518)
    draw_text(draw, 28, 518 + MAIN_LINE_GAP, "当てると得点が減る！", info, INK, top=518 + MAIN_LINE_GAP)
    x = draw_text(draw, 28, 518 + MAIN_LINE_GAP * 2, "見逃すと ", info, INK, top=518 + MAIN_LINE_GAP * 2)
    draw_text(draw, x, 518 + MAIN_LINE_GAP * 2, "+%dp！" % PURPLE_ESCAPE_BONUS, load_font(MAIN_SIZE, 800),
              BONUS_GREEN, top=518 + MAIN_LINE_GAP * 2)
    return card


def make_boss_card(card):
    """陸: ボス(番号の札だけ書きかえる)"""
    return rewrite_badge(card.copy(), "陸")


def rewrite_badge(card, text):
    """番号の札の字を書きかえる"""
    draw = ImageDraw.Draw(card)
    x0, y0, x1, y1 = BADGE_BOX
    draw.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=card.getpixel((x0 + 3, y0 + 3)))
    font = serif(28)
    bb = draw.textbbox((0, 0), text, font=font)
    draw.text(((x0 + x1) / 2 - (bb[2] - bb[0]) / 2 - bb[0], (y0 + y1) / 2 - (bb[3] - bb[1]) / 2 - bb[1]),
              text, font=font, fill=(250, 240, 225))
    return card


def stretch_and_scale(card, width):
    """カードを width にちぢめる。高さは元と同じにしたいので、ちぢめる前に、下の紙の所を縦にのばす"""
    scale = width / CARD_W
    tall_h = round(CARD_H / scale)
    tall = Image.new("RGBA", (CARD_W, tall_h))
    tall.paste(card.crop((0, 0, CARD_W, STRETCH_ROW)), (0, 0))
    row = card.crop((0, STRETCH_ROW, CARD_W, STRETCH_ROW + 1))
    bottom = card.crop((0, STRETCH_ROW, CARD_W, CARD_H))
    for y in range(STRETCH_ROW, tall_h - bottom.size[1]):
        tall.paste(row, (0, y))
    tall.paste(bottom, (0, tall_h - bottom.size[1]))
    return tall.resize((width, CARD_H), Image.LANCZOS)


def layout_cards(img):
    cards = [img.crop((x, CARD_TOP, x + CARD_W, CARD_TOP + CARD_H)) for x in CARD_LEFTS]
    six = cards[:4] + [make_penalty_card(cards), make_boss_card(cards[4])]

    # 元のカードがあった所を、背景のもようでうめる(もようの位置は元の絵とそろえる)
    tile = clean_pattern(img)
    x0, y0, x1, y1 = AREA[0] - 6, CARD_TOP - 6, AREA[1] + 6, CARD_TOP + CARD_H + 6
    bg = Image.new("RGB", (x1 - x0, y1 - y0))
    for ty in range(y0 - y0 % PATTERN, y1, PATTERN):
        for tx in range(x0 - x0 % PATTERN, x1, PATTERN):
            bg.paste(tile, (tx - x0, ty - y0))
    img.paste(bg.convert("RGBA"), (x0, y0))

    total = AREA[1] - AREA[0]
    width = (total - CARD_GAP * 5) / 6
    for i, card in enumerate(six):
        left = round(AREA[0] + i * (width + CARD_GAP))
        right = round(AREA[0] + i * (width + CARD_GAP) + width)
        c = stretch_and_scale(card, right - left)
        img.alpha_composite(c, (left, CARD_TOP))


def load_font(size, weight):
    font = ImageFont.truetype(FONT_PATH, size)
    try:
        font.set_variation_by_axes([weight])
    except Exception:
        pass
    return font


def draw_text(draw, x, y, text, font, color, tracking=TRACKING, top=None):
    # 1文字ずつ、少し間をあけて書く。書き終わった所の x を返す
    #  top をわたすと、文字の上はしが top になるようにする(元の絵の文字の位置に合わせる)
    if top is not None:
        y = top - min(draw.textbbox((0, 0), ch, font=font)[1] for ch in text if not ch.isspace())
    for ch in text:
        draw.text((x, y), ch, font=font, fill=color)
        x += draw.textlength(ch, font=font) + font.size * tracking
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

    # カードを6枚にする(伍: ペナルティタイプ、陸: ボス)
    layout_cards(img)

    save_dds(img, OUT_DDS)
    img.convert("RGB").save(OUT_PREVIEW)

    # 設定画面の「凧図鑑」のページに出す絵(6枚のカードの所だけ切りぬく)
    save_dds(img.crop(ZUKAN_BOX), OUT_ZUKAN_DDS)
    print("saved", OUT_DDS)


if __name__ == "__main__":
    main()
