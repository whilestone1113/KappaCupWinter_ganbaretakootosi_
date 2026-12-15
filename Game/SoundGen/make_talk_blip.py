# 店主のセリフが1文字ずつ出る時の「ピッ」(昔のRPGのような電子音)を作る
#  使い方: Game フォルダで  python SoundGen/make_talk_blip.py
#  できるもの: Assets/sound_model/talk_blip.wav (自作の音なので、クレジットはいらない)
import array
import math
import os
import wave

RATE = 44100
LENGTH = 0.024      # 長さ(秒)。1文字(1/40秒)より短くして、次の音と重ならないようにする
FREQ = 520.0        # 音の高さ(Hz)。上げると高い声、下げると低い声になる
DUTY = 0.25         # 矩形波の幅(0.5 でまるい音、小さいほど「ピッ」とするどい音)
PEAK = 8000         # 大きさ(最大 32767)
HARMONICS = 16      # 重ねる倍音の数(多いほどジリジリした音)

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                   "..", "Assets", "sound_model", "talk_blip.wav")


def main():
    n = int(RATE * LENGTH)
    raw = []
    for i in range(n):
        t = i / RATE
        s = sum(math.sin(math.pi * k * DUTY) / k * math.cos(2 * math.pi * k * FREQ * t)
                for k in range(1, HARMONICS + 1))
        # 出だしと終わりをなめらかにする(プチッというノイズを防ぐ)
        attack = min(1.0, t / 0.002)
        release = min(1.0, (LENGTH - t) / 0.010)
        raw.append(s * attack * release)
    top = max(abs(s) for s in raw)
    data = array.array("h")
    for s in raw:
        v = int(s / top * PEAK)
        data.extend((v, v))     # ほかの効果音と同じステレオ
    with wave.open(OUT, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


if __name__ == "__main__":
    main()
