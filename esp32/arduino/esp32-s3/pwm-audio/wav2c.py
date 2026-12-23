#!/usr/bin/env python3
"""
WAV 文件转 C 数组工具
将 WAV 音频文件转换为可嵌入 Arduino 代码的 C 数组

使用方法:
    python wav_to_array.py input.wav output.h

要求:
    pip install numpy scipy

作者: Claude
版本: 1.0
"""

import sys
import struct
import numpy as np
from pathlib import Path


def read_wav(filename):
    """读取 WAV 文件"""
    with open(filename, 'rb') as f:
        # 读取 WAV 文件头
        riff = f.read(4)
        if riff != b'RIFF':
            raise ValueError("不是有效的 WAV 文件")

        file_size = struct.unpack('<I', f.read(4))[0]
        wave = f.read(4)
        if wave != b'WAVE':
            raise ValueError("不是有效的 WAV 文件")

        # 读取 fmt 块
        fmt = f.read(4)
        if fmt != b'fmt ':
            raise ValueError("找不到 fmt 块")

        fmt_size = struct.unpack('<I', f.read(4))[0]
        audio_format = struct.unpack('<H', f.read(2))[0]
        num_channels = struct.unpack('<H', f.read(2))[0]
        sample_rate = struct.unpack('<I', f.read(4))[0]
        byte_rate = struct.unpack('<I', f.read(4))[0]
        block_align = struct.unpack('<H', f.read(2))[0]
        bits_per_sample = struct.unpack('<H', f.read(2))[0]

        # 跳过额外的 fmt 数据
        if fmt_size > 16:
            f.read(fmt_size - 16)

        # 查找 data 块
        while True:
            chunk_id = f.read(4)
            if len(chunk_id) < 4:
                raise ValueError("找不到 data 块")
            chunk_size = struct.unpack('<I', f.read(4))[0]

            if chunk_id == b'data':
                break
            else:
                f.read(chunk_size)

        # 读取音频数据
        audio_data = f.read(chunk_size)

    # 解析音频数据
    if bits_per_sample == 16:
        samples = np.frombuffer(audio_data, dtype=np.int16)
    elif bits_per_sample == 8:
        samples = np.frombuffer(audio_data, dtype=np.uint8)
        samples = (samples.astype(np.int16) - 128) * 256
    else:
        raise ValueError(f"不支持的位深度: {bits_per_sample}")

    # 转换为单声道
    if num_channels == 2:
        samples = samples.reshape(-1, 2)
        samples = samples[:, 0]  # 取左声道

    return {
        'sample_rate': sample_rate,
        'bits_per_sample': bits_per_sample,
        'num_channels': num_channels,
        'samples': samples,
        'duration': len(samples) / sample_rate
    }


def wav_to_c_array(wav_file, output_file, array_name='audio_data', compress=True):
    """将 WAV 转换为 C 数组"""

    print(f"正在读取 {wav_file}...")
    info = read_wav(wav_file)

    print(f"\nWAV 文件信息:")
    print(f"  采样率: {info['sample_rate']} Hz")
    print(f"  位深度: {info['bits_per_sample']} bit")
    print(f"  声道数: {info['num_channels']}")
    print(f"  样本数: {len(info['samples'])}")
    print(f"  时长: {info['duration']:.2f} 秒")
    print(f"  数组大小: {len(info['samples']) * 2 / 1024:.2f} KB")

    samples = info['samples']

    # 可选：降采样以减小大小
    if compress and info['sample_rate'] > 16000:
        print(f"\n降采样到 16000 Hz...")
        step = info['sample_rate'] // 16000
        samples = samples[::step]
        info['sample_rate'] = 16000
        print(f"  新样本数: {len(samples)}")
        print(f"  新大小: {len(samples) * 2 / 1024:.2f} KB")

    # 生成 C 代码
    print(f"\n生成 C 头文件...")

    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(f"// Auto-generated from {Path(wav_file).name}\n")
        f.write(f"// Sample rate: {info['sample_rate']} Hz\n")
        f.write(f"// Samples: {len(samples)}\n")
        f.write(f"// Duration: {len(samples) / info['sample_rate']:.2f} seconds\n\n")

        f.write(f"#ifndef {array_name.upper()}_H\n")
        f.write(f"#define {array_name.upper()}_H\n\n")

        f.write(f"const unsigned int {array_name}_sample_rate = {info['sample_rate']};\n")
        f.write(f"const unsigned int {array_name}_length = {len(samples)};\n\n")

        f.write(f"const int16_t {array_name}[] PROGMEM = {{\n")

        # 每行 16 个数据
        for i in range(0, len(samples), 16):
            chunk = samples[i:i + 16]
            line = "  " + ", ".join(f"{int(s):6d}" for s in chunk)
            if i + 16 < len(samples):
                line += ","
            f.write(line + "\n")

        f.write("};\n\n")
        f.write(f"#endif // {array_name.upper()}_H\n")

    print(f"\n✓ 成功生成: {output_file}")
    print(f"\n使用方法:")
    print(f"  #include \"{Path(output_file).name}\"")
    print(f"  // 在代码中使用 {array_name} 数组")


def main():
    if len(sys.argv) < 2:
        print("用法: python wav_to_array.py <input.wav> [output.h] [array_name]")
        print("\n示例:")
        print("  python wav_to_array.py voice.wav voice_data.h")
        print("  python wav_to_array.py sound.wav sound.h my_sound")
        sys.exit(1)

    input_file = sys.argv[1]

    # 默认输出文件名
    if len(sys.argv) >= 3:
        output_file = sys.argv[2]
    else:
        output_file = Path(input_file).stem + "_data.h"

    # 默认数组名
    if len(sys.argv) >= 4:
        array_name = sys.argv[3]
    else:
        array_name = Path(input_file).stem.replace('-', '_').replace(' ', '_')

    try:
        wav_to_c_array(input_file, output_file, array_name)
    except Exception as e:
        print(f"\n错误: {e}")
        sys.exit(1)


if __name__ == '__main__':
    main()