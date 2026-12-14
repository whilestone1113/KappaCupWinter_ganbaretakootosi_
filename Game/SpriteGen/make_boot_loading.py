# ゲームを起動した時のロード画面(白い画面 + 端に赤い紐)の画像を作る
#   python Game/SpriteGen/make_boot_loading.py
# 出力: Game/Assets/sprite/loading_boot.DDS (1920x1080、非圧縮 BGRA、ミップマップなし)
#       Game/SpriteGen/loading_boot_preview.png (確認用)
# 文字(NOW LOADING...)とゲージはゲームの中で描く(Loading.cpp の TitleLoading)
import os

from PIL import Image, ImageDraw

from make_loading import save_dds

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DDS = os.path.join(HERE, "..", "Assets", "sprite", "loading_boot.DDS")
OUT_PREVIEW = os.path.join(HERE, "loading_boot_preview.png")

W, H = 1920, 1080
SS = 2                                   # なめらかにするため、2倍の大きさでかいてから縮める
PAPER = (255, 255, 255)
ROPE = (196, 32, 30)                     # 紐の色(朱色)
INSET = 34                               # 画面のはしから紐の真ん中まで
ROPE_W = 14                              # 紐の太さ


def rope_segment(d, p0, p1):
    """p0 から p1 まで、紐をかく(模様なしの赤一色)"""
    s = SS
    x0, y0 = p0[0] * s, p0[1] * s
    x1, y1 = p1[0] * s, p1[1] * s
    d.line([(x0, y0), (x1, y1)], fill=ROPE, width=ROPE_W * s)


def main():
    img = Image.new("RGB", (W * SS, H * SS), PAPER)
    d = ImageDraw.Draw(img)
    l, t, r, b = INSET, INSET, W - INSET, H - INSET
    e = ROPE_W // 2    # 四すみで、紐の角がきれいに重なるよう、少しのばす
    rope_segment(d, (l, t - e), (l, b + e))
    rope_segment(d, (r, t - e), (r, b + e))
    rope_segment(d, (l - e, t), (r + e, t))
    rope_segment(d, (l - e, b), (r + e, b))
    img = img.resize((W, H), Image.LANCZOS).convert("RGBA")
    save_dds(img, OUT_DDS)
    img.convert("RGB").save(OUT_PREVIEW)
    print("saved", OUT_DDS)


if __name__ == "__main__":
    main()
