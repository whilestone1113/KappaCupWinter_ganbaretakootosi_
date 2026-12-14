# 設定画面の「神の羽子板」の ON / OFF スイッチの画像を作る
#   python Game/SpriteGen/make_switch.py
# 出力: Game/Assets/sprite/switch_on.DDS, switch_off.DDS (非圧縮 BGRA。ゲームでは半分の大きさで出す)
#       Game/SpriteGen/switch_preview.png (確認用)
#
# 形: ふちどりした丸い長四角の中に、丸いつまみと「ON」「OFF」の文字
#   ON  … ふちとつまみは金色(設定画面のバーと同じ色)、つまみは左、文字は右
#   OFF … 灰色、文字は左、つまみは右
import os

from PIL import Image, ImageDraw, ImageFont

from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", "Assets", "sprite")
OUT_PREVIEW = os.path.join(HERE, "switch_preview.png")

W, H = 300, 100          # 画像の大きさ(ゲームでは 150 x 50 で出す)
SS = 4                   # なめらかにするため、4倍でかいてから縮める
FONT_PATH = "C:/Windows/Fonts/NotoSansJP-VF.ttf"

GOLD = (255, 217, 77)    # 設定画面の MENU_COLOR_BAR_FILL (1.0, 0.85, 0.3)
GRAY = (150, 150, 165)   # 前の「使わない」の文字と同じ灰色
FILL_ON = (60, 52, 20, 200)    # 中のうすい色(半とうめい)
FILL_OFF = (40, 42, 52, 200)


def make(is_on):
    s = SS
    col = GOLD if is_on else GRAY
    img = Image.new("RGBA", (W * s, H * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    m = 5 * s                                   # 外のすき間
    line = 6 * s                                # ふちの太さ
    d.rounded_rectangle([m, m, W * s - m, H * s - m], radius=(H * s - 2 * m) // 2,
                        fill=FILL_ON if is_on else FILL_OFF, outline=col, width=line)
    # つまみ
    r = (H * s - 2 * m) // 2 - line - 6 * s
    cy = H * s // 2
    cx = (m + line + 6 * s + r) if is_on else (W * s - m - line - 6 * s - r)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    # 文字
    font = ImageFont.truetype(FONT_PATH, 46 * s)
    try:
        font.set_variation_by_axes([800])
    except Exception:
        pass
    text = "ON" if is_on else "OFF"
    bb = d.textbbox((0, 0), text, font=font)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    if is_on:
        left, right = cx + r, W * s - m - line
    else:
        left, right = m + line, cx - r
    tx = (left + right) / 2 - tw / 2 - bb[0]
    ty = cy - th / 2 - bb[1]
    d.text((tx, ty), text, font=font, fill=(255, 255, 255) if is_on else col)
    return img.resize((W, H), Image.LANCZOS)


def main():
    on, off = make(True), make(False)
    save_dds(on, os.path.join(OUT_DIR, "switch_on.DDS"))
    save_dds(off, os.path.join(OUT_DIR, "switch_off.DDS"))
    prev = Image.new("RGBA", (W * 2 + 40, H + 40), (10, 18, 40, 255))
    prev.alpha_composite(on, (10, 20))
    prev.alpha_composite(off, (W + 30, 20))
    prev.convert("RGB").save(OUT_PREVIEW)
    print("saved", OUT_DIR)


if __name__ == "__main__":
    main()
