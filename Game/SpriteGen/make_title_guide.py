# タイトル画面の下の操作案内(キーの絵 + 説明)の画像を作る
#   python Game/SpriteGen/make_title_guide.py
# 出力: Game/Assets/sprite/title_guide.DDS     … えらぶ + 決定
#       Game/Assets/sprite/title_settings.DDS  … 左上の設定ボタン(灰色の歯車 + 下にボタンの絵)
#       Game/Assets/sprite/title_settings_on.DDS … 同じボタンの、カーソルが合っている時(歯車の輪郭が赤い)
#       Game/SpriteGen/title_guide_preview.png (確認用)
# (前は筆文字で「A D / 十字キー : 難易度をえらぶ」などと書いていたが、英字が読みにくいので絵にした)
import math
import os

from PIL import Image, ImageDraw, ImageFont

from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", "Assets", "sprite")
OUT_PREVIEW = os.path.join(HERE, "title_guide_preview.png")

SS = 3                                   # なめらかにするため、3倍でかいてから縮める
H = 64                                   # 画像の高さ(ゲームでもこの大きさで出す)
LABEL_FONT = os.path.join(HERE, "..", "FontGen", "YujiBoku-Regular.ttf")   # タイトルの筆文字と同じ
KEY_FONT = "C:/Windows/Fonts/NotoSansJP-VF.ttf"

BAND = (18, 16, 20, 150)                 # 下の帯(うすい墨)
KEY_FACE = (248, 242, 226, 255)          # キーの面(和紙の色)
KEY_SIDE = (176, 164, 140, 255)          # キーの下のかげ
KEY_TEXT = (30, 26, 24, 255)
LABEL = (255, 250, 238, 255)
SLASH = (200, 190, 170, 255)
PAD_ON = (232, 70, 52, 255)              # 十字キーの、使う向き(朱色)

KEY_H = 36
GAP_KEY = 6                              # キーとキーの間
GAP_LABEL = 12                           # キーと説明の間
GAP_ITEM = 56                            # 項目と項目の間
PAD_X = 30                               # 帯の左右のよゆう


def font(path, size, weight=None):
    f = ImageFont.truetype(path, size * SS)
    if weight is not None:
        try:
            f.set_variation_by_axes([weight])
        except Exception:
            pass
    return f


def key_width(text, f, d):
    tw = d.textlength(text, font=f) / SS
    return max(KEY_H, tw + 22)


def draw_key(d, x, text, f):
    """キー1つ(和紙色の角丸 + 下にかげ)。右はしの x を返す"""
    s = SS
    w = key_width(text, f, d)
    y0 = (H - KEY_H) / 2 - 2
    d.rounded_rectangle([x * s, (y0 + 4) * s, (x + w) * s, (y0 + KEY_H + 4) * s], radius=7 * s, fill=KEY_SIDE)
    d.rounded_rectangle([x * s, y0 * s, (x + w) * s, (y0 + KEY_H) * s], radius=7 * s, fill=KEY_FACE)
    bb = d.textbbox((0, 0), text, font=f)
    d.text(((x + w / 2) * s - (bb[2] - bb[0]) / 2 - bb[0], (y0 + KEY_H / 2) * s - (bb[3] - bb[1]) / 2 - bb[1]),
           text, font=f, fill=KEY_TEXT)
    return x + w


def draw_button(d, x, text, f):
    """コントローラーの丸いボタン(和紙色の丸 + 下にかげ)。右はしの x を返す"""
    s = SS
    r = KEY_H / 2 + 1
    cx, cy = x + r, H / 2 - 1
    d.ellipse([(cx - r) * s, (cy - r + 4) * s, (cx + r) * s, (cy + r + 4) * s], fill=KEY_SIDE)
    d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=KEY_FACE)
    d.ellipse([(cx - r + 3) * s, (cy - r + 3) * s, (cx + r - 3) * s, (cy + r - 3) * s], outline=PAD_ON, width=2 * s)
    bb = d.textbbox((0, 0), text, font=f)
    d.text((cx * s - (bb[2] - bb[0]) / 2 - bb[0], cy * s - (bb[3] - bb[1]) / 2 - bb[1]), text, font=f, fill=KEY_TEXT)
    return x + r * 2


def draw_mouse(d, x, which):
    """マウスの絵。which = "left" / "right" / "move"(使う所を朱色に)。右はしの x を返す"""
    s = SS
    w, h = 26, KEY_H + 4
    arrow = 12 if which == "move" else 0      # 左右の矢じるしの分、右へずらす
    x0, y0 = x + arrow, H / 2 - h / 2
    d.rounded_rectangle([x0 * s, (y0 + 3) * s, (x0 + w) * s, (y0 + h + 3) * s], radius=13 * s, fill=KEY_SIDE)
    d.rounded_rectangle([x0 * s, y0 * s, (x0 + w) * s, (y0 + h) * s], radius=13 * s, fill=KEY_FACE)
    mid = x0 + w / 2
    split = y0 + h * 0.42
    if which in ("left", "right"):
        bx0, bx1 = (x0 + 3, mid - 1) if which == "left" else (mid + 1, x0 + w - 3)
        d.rounded_rectangle([bx0 * s, (y0 + 3) * s, bx1 * s, (split - 1) * s], radius=3 * s, fill=PAD_ON)
    d.line([(mid * s, y0 * s), (mid * s, split * s)], fill=KEY_SIDE, width=2 * s)
    d.line([(x0 * s, split * s), ((x0 + w) * s, split * s)], fill=KEY_SIDE, width=2 * s)
    if which == "move":
        # 動かす向きの小さな矢じるし(左右)
        for sx in (-1, 1):
            tip = mid + sx * (w / 2 + 9)
            base = mid + sx * (w / 2 + 3)
            d.polygon([(tip * s, (H / 2 + 2) * s), (base * s, (H / 2 - 3) * s), (base * s, (H / 2 + 7) * s)], fill=PAD_ON)
        return x0 + w + arrow
    return x0 + w


def draw_pad(d, x, direction):
    """十字キーの絵。direction = "h"(左右) / "v"(上下) / "all"(使う向きを朱色に)。右はしの x を返す"""
    s = SS
    size = KEY_H + 4
    cx, cy = x + size / 2, H / 2
    arm = size / 2
    t = size * 0.34 / 2
    # 十字のかげと面
    for (dy, col) in ((3, KEY_SIDE), (0, KEY_FACE)):
        d.rounded_rectangle([(cx - arm) * s, (cy - t + dy) * s, (cx + arm) * s, (cy + t + dy) * s], radius=3 * s, fill=col)
        d.rounded_rectangle([(cx - t) * s, (cy - arm + dy) * s, (cx + t) * s, (cy + arm + dy) * s], radius=3 * s, fill=col)
    # 使う向き
    m = 3
    if direction in ("h", "all"):
        for sx in (-1, 1):
            a, b = cx + sx * (t + 2), cx + sx * (arm - m)
            d.rectangle([min(a, b) * s, (cy - t + m) * s, max(a, b) * s, (cy + t - m) * s], fill=PAD_ON)
    if direction in ("v", "all"):
        for sy in (-1, 1):
            a, b = cy + sy * (t + 2), cy + sy * (arm - m)
            d.rectangle([(cx - t + m) * s, min(a, b) * s, (cx + t - m) * s, max(a, b) * s], fill=PAD_ON)
    return x + size


def draw_slash(d, x, f):
    s = SS
    bb = d.textbbox((0, 0), "/", font=f)
    w = (bb[2] - bb[0]) / s + 12
    d.text(((x + 6) * s - bb[0], H / 2 * s - (bb[3] - bb[1]) / 2 - bb[1]), "/", font=f, fill=SLASH)
    return x + w


def draw_label(d, x, text, f):
    s = SS
    bb = d.textbbox((0, 0), text, font=f)
    d.text((x * s - bb[0], H / 2 * s - (bb[3] - bb[1]) / 2 - bb[1] - 2 * s), text, font=f, fill=LABEL)
    return x + (bb[2] - bb[0]) / s


def build(items):
    """items: [ (キーの並び, 説明) ]。キーの並びは "key:A" / "pad:h" / "pad:v" / "pad:all" / "/" """
    key_f = font(KEY_FONT, 20, 800)
    small_key_f = font(KEY_FONT, 15, 800)
    label_f = font(LABEL_FONT, 30)
    slash_f = font(KEY_FONT, 24, 500)

    def run(d):
        x = PAD_X
        for n, (keys, label) in enumerate(items):
            if n > 0:
                x += GAP_ITEM
            for k in keys:
                if k == "/":
                    x = draw_slash(d, x, slash_f)
                elif k.startswith("pad:"):
                    x = draw_pad(d, x, k[4:]) + GAP_KEY
                elif k.startswith("btn:"):
                    x = draw_button(d, x, k[4:], key_f) + GAP_KEY
                elif k.startswith("mouse:"):
                    x = draw_mouse(d, x, k[6:]) + GAP_KEY
                else:
                    text = k[4:]
                    x = draw_key(d, x, text, key_f if len(text) <= 1 else small_key_f) + GAP_KEY
            x += GAP_LABEL - GAP_KEY
            x = draw_label(d, x, label, label_f)
        return x + PAD_X

    # 1回目は長さを測るだけ
    tmp = Image.new("RGBA", (4000 * SS, H * SS))
    width = int(run(ImageDraw.Draw(tmp))) + 1
    img = Image.new("RGBA", (width * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([0, 0, width * SS - 1, H * SS - 1], radius=H * SS // 2, fill=BAND)
    run(d)
    return img.resize((width, H), Image.LANCZOS)


GEAR_W, GEAR_H = 160, 160                # 設定ボタンの画像の大きさ
GEAR_FACE = (138, 140, 144, 255)         # 歯車の灰色
GEAR_EDGE = (44, 44, 48, 255)            # 歯車のふち(明るい背景でも暗い背景でも見えるように)

GEAR_EDGE_ON = (214, 38, 24, 255)        # カーソルが合っている時のふち(赤)


def build_settings(selected=False):
    """左上の設定ボタン(灰色の歯車。下に「ESC / X」)。selected = カーソルが合っている時(輪郭を赤く、太く)"""
    s = SS
    img = Image.new("RGBA", (GEAR_W * s, GEAR_H * s), (0, 0, 0, 0))
    cx, cy = GEAR_W / 2, 50

    # 歯車の形(歯8つ + 真ん中の穴)。grow の分だけ太らせると、ふちになる
    def gear_mask(grow):
        m = Image.new("L", img.size, 0)
        d = ImageDraw.Draw(m)
        for i in range(8):
            a = math.radians(i * 45 + 22.5)
            c, n = math.cos(a), math.sin(a)
            pts = []
            for u, v in ((24, -11 - grow), (42 + grow, -7 - grow), (42 + grow, 7 + grow), (24, 11 + grow)):
                pts.append(((cx + u * c - v * n) * s, (cy + u * n + v * c) * s))
            d.polygon(pts, fill=255)
        r = 32 + grow
        d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=255)
        r = 14 - grow
        d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=0)
        return m

    if selected:
        img.paste(GEAR_EDGE_ON, (0, 0), gear_mask(7))
    else:
        img.paste(GEAR_EDGE, (0, 0), gear_mask(3))
    img.paste(GEAR_FACE, (0, 0), gear_mask(0))

    # 下のボタンの絵(下の操作案内と同じ部品。高さ H の帯にかいてから貼る)
    key_f = font(KEY_FONT, 20, 800)
    small_key_f = font(KEY_FONT, 15, 800)
    slash_f = font(KEY_FONT, 24, 500)

    def run(d, x):
        x = draw_key(d, x, "ESC", small_key_f) + GAP_KEY
        x = draw_slash(d, x, slash_f)
        return draw_button(d, x, "X", key_f)

    strip = Image.new("RGBA", (GEAR_W * s, H * s), (0, 0, 0, 0))
    width = run(ImageDraw.Draw(strip), 0)
    strip = Image.new("RGBA", strip.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(strip)
    left = (GEAR_W - width) / 2
    d.rounded_rectangle([(left - 14) * s, 6 * s, (left + width + 14) * s, (H - 6) * s], radius=26 * s, fill=BAND)
    run(d, left)
    img.alpha_composite(strip, (0, (GEAR_H - H) * s))
    return img.resize((GEAR_W, GEAR_H), Image.LANCZOS)


def main():
    select = (["key:W", "key:A", "key:S", "key:D", "/", "pad:all"], "えらぶ")
    decide = (["mouse:left", "key:Enter", "/", "btn:A"], "決定")
    guide = build([select, decide])
    gear = build_settings()
    gear_on = build_settings(selected=True)
    save_dds(guide, os.path.join(OUT_DIR, "title_guide.DDS"))
    save_dds(gear, os.path.join(OUT_DIR, "title_settings.DDS"))
    save_dds(gear_on, os.path.join(OUT_DIR, "title_settings_on.DDS"))
    print("sizes", guide.size, gear.size)      # 大きさが変わったら、Title.cpp の KEY_GUIDE_WIDTH も直す

    prev = Image.new("RGBA", (guide.size[0] + 40, H + 60 + GEAR_H), (196, 200, 206, 255))
    prev.alpha_composite(guide, (20, 20))
    prev.alpha_composite(gear, (20, H + 40))
    prev.alpha_composite(gear_on, (200, H + 40))
    prev.convert("RGB").save(OUT_PREVIEW)


if __name__ == "__main__":
    main()
