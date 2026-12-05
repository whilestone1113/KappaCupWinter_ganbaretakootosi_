# -*- coding: utf-8 -*-
"""
スタートの合図の「鈴」の音を作る(神社の鈴を「シャラン」と振ったような音)

  python Game/SoundGen/make_suzu.py

出力: Game/Assets/sound_model/suzu.wav (44100Hz・16bit・ステレオ。ほかの効果音と同じ形)

しくみ:
  小さな鈴を何個か用意して(それぞれ少しちがう高さ)、
  短い間に何回か「チリン」と鳴らす。鈴1回の音は、金属っぽい
  (倍音がきれいな整数倍にならない)いくつかの音を重ねて、高い音ほど早く消す。
"""
import os
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "Assets", "sound_model", "suzu.wav"))

RATE = 44100
LENGTH = 1.8                 # 音の長さ(秒)
BELL_BASE = [2350.0, 2780.0, 3150.0, 3620.0]   # 鈴ごとの基本の高さ(Hz)
# 金属の鈴っぽい倍音(基本の何倍か, 大きさ, 消える速さ)
PARTIALS = [(1.0, 1.0, 5.0), (1.52, 0.55, 8.0), (2.11, 0.35, 11.0), (2.74, 0.22, 15.0), (3.45, 0.12, 20.0)]
# 振る(鳴らす)タイミング(秒)と強さ。最初が一番強く、だんだん弱く
SHAKES = [(0.000, 1.00), (0.075, 0.70), (0.150, 0.55), (0.240, 0.40), (0.330, 0.22)]


def strike(t, f0, amp, pan, rng):
    """鈴1つを1回鳴らした音(左右)"""
    s = np.zeros_like(t)
    for ratio, a, decay in PARTIALS:
        f = f0 * ratio * (1.0 + rng.normal(0, 0.002))     # ほんの少しずらして、にごりを出す
        ph = rng.uniform(0, 2 * np.pi)
        s += a * np.sin(2 * np.pi * f * t + ph) * np.exp(-decay * t)
    # 鳴り始めの「チッ」という当たった音(ごく短いノイズ)
    click = rng.normal(0, 1, len(t)) * np.exp(-t * 900.0) * 0.25
    s = (s + click) * amp
    # 立ち上がりを少しだけなめらかに(プチッという音を防ぐ)
    s *= np.clip(t / 0.0015, 0, 1)
    return s * (1.0 - pan), s * pan


def main():
    rng = np.random.default_rng(3)
    n = int(RATE * LENGTH)
    left = np.zeros(n)
    right = np.zeros(n)
    for k, (start, power) in enumerate(SHAKES):
        # 1回振るごとに、鈴が何個か少しずつずれて鳴る
        for b, f0 in enumerate(BELL_BASE):
            delay = start + rng.uniform(0, 0.018)
            i0 = int(delay * RATE)
            t = np.arange(n - i0) / RATE
            amp = power * rng.uniform(0.55, 1.0)
            pan = 0.3 + 0.4 * (b / (len(BELL_BASE) - 1))       # 鈴ごとに左右に広げる
            l, r = strike(t, f0 * (1.0 + rng.normal(0, 0.004)), amp, pan, rng)
            left[i0:] += l
            right[i0:] += r
    # 最後は自然に消えるように
    fade = np.ones(n)
    fl = int(RATE * 0.3)
    fade[-fl:] = np.linspace(1, 0, fl) ** 2
    left *= fade
    right *= fade
    # 大きさをそろえる(一番大きい所で 0.8)
    peak = max(np.abs(left).max(), np.abs(right).max())
    left = left / peak * 0.8
    right = right / peak * 0.8
    data = (np.stack([left, right], -1) * 32767).astype("<i2")
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with wave.open(OUT, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())
    print("->", OUT)


if __name__ == "__main__":
    main()
