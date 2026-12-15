# -*- coding: utf-8 -*-
"""
Audiostock(オーディオストック)で買った BGM を、ゲームで使う形の wav にする。

使い方(Game フォルダで):
    python SoundGen/make_bgm.py

  ・元のファイル : Assets/sound_model/audiostock_866575.wav(タイトルの曲。24bit / 48kHz)
                   Assets/sound_model/audiostock_171727.wav(ゲームの曲。16bit / 44.1kHz)
  ・できるファイル: Assets/sound_model/bgm_title.wav / bgm_game.wav

  エンジンの wav 読み込み(WaveFile)は、ファイルをまるごとメモリに読む。
  そのため 24bit は 16bit にして小さくし(読み込みも速くなる)、
  曲の情報などの余分なチャンク(bext・DGDA など)も外して、「fmt + data」だけの wav にする。
  ※サンプリング周波数はそのまま(XAudio2 が再生する時に合わせてくれる)
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOUND_DIR = os.path.join(os.path.dirname(HERE), "Assets", "sound_model")

# (元のファイル, できるファイル)
BGM_LIST = [
    ("audiostock_866575.wav", "bgm_title.wav"),
    ("audiostock_171727.wav", "bgm_game.wav"),
]


def read_wav(path):
    """fmt と data を取り出す(ほかのチャンクは読みとばす)"""
    fmt = None
    data = None
    with open(path, "rb") as f:
        riff, _, wave = struct.unpack("<4sI4s", f.read(12))
        if riff != b"RIFF" or wave != b"WAVE":
            raise ValueError(f"wav ではありません: {path}")
        while True:
            head = f.read(8)
            if len(head) < 8:
                break
            cid, size = struct.unpack("<4sI", head)
            if cid == b"fmt ":
                fmt = struct.unpack("<HHIIHH", f.read(size)[:16])
            elif cid == b"data":
                data = f.read(size)
            else:
                f.seek(size, 1)
            if size & 1:
                f.seek(1, 1)   # チャンクは2バイト区切り
    if fmt is None or data is None:
        raise ValueError(f"fmt か data がありません: {path}")
    return fmt, data


def to_16bit(fmt, data):
    tag, channels, rate, _, _, bits = fmt
    if tag != 1:
        raise ValueError("PCM 以外の wav には対応していません")
    if bits == 16:
        return data
    if bits == 24:
        # 1サンプル3バイト(小さい方から)。上の2バイトだけ残すと 16bit になる
        frames = len(data) // 3
        out = bytearray(frames * 2)
        out[0::2] = data[1:frames * 3:3]
        out[1::2] = data[2:frames * 3:3]
        return bytes(out)
    raise ValueError(f"{bits}bit の wav には対応していません")


def write_wav(path, channels, rate, pcm16):
    block = channels * 2
    with open(path, "wb") as f:
        f.write(struct.pack("<4sI4s", b"RIFF", 4 + 8 + 16 + 8 + len(pcm16), b"WAVE"))
        f.write(struct.pack("<4sIHHIIHH", b"fmt ", 16, 1, channels, rate, rate * block, block, 16))
        f.write(struct.pack("<4sI", b"data", len(pcm16)))
        f.write(pcm16)


def main():
    for src_name, dst_name in BGM_LIST:
        src = os.path.join(SOUND_DIR, src_name)
        dst = os.path.join(SOUND_DIR, dst_name)
        if not os.path.exists(src):
            print(f"エラー: {src} がありません", file=sys.stderr)
            return 1
        fmt, data = read_wav(src)
        _, channels, rate, _, _, bits = fmt
        pcm16 = to_16bit(fmt, data)
        write_wav(dst, channels, rate, pcm16)
        seconds = len(pcm16) / (channels * 2 * rate)
        print(f"作成: {dst_name}  ({src_name} {bits}bit {rate}Hz {channels}ch → 16bit,"
              f" {seconds:.1f}秒, {os.path.getsize(dst) // 1024 // 1024} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
