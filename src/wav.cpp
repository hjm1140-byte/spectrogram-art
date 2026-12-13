// wav.cpp — 16비트 PCM WAV 입출력 구현
#include "wav.h"
#include <fstream>
#include <cmath>
#include <cstring>
#include <iostream>

static_assert(sizeof(WavHeader) == 44, "WAV 헤더는 44바이트여야 함");

namespace {
// 실수 샘플 하나를 16비트 정수로 변환(반올림 + 클리핑)
int16_t toPcm16(double v, bool& clipped) {
    double s = std::round(v * 32767.0);
    clipped = false;
    if (s > 32767.0)  { s = 32767.0;  clipped = true; }
    if (s < -32768.0) { s = -32768.0; clipped = true; }
    return static_cast<int16_t>(s);
}
} // namespace

bool writeWav(const std::string& path, const std::vector<double>& x, int fs, int* clippedCount) {
    WavHeader h;
    std::memcpy(h.chunkID, "RIFF", 4);
    std::memcpy(h.format, "WAVE", 4);
    std::memcpy(h.subchunk1ID, "fmt ", 4);
    std::memcpy(h.subchunk2ID, "data", 4);
    h.subchunk1Size = 16;
    h.audioFormat   = 1;                       // PCM
    h.numChannels   = 1;                       // 모노
    h.sampleRate    = static_cast<uint32_t>(fs);
    h.bitsPerSample = 16;
    h.blockAlign    = h.numChannels * h.bitsPerSample / 8;
    h.byteRate      = h.sampleRate * h.blockAlign;
    h.subchunk2Size = static_cast<uint32_t>(x.size() * h.blockAlign);
    h.chunkSize     = 36 + h.subchunk2Size;

    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(&h), sizeof(WavHeader)); // 44바이트 헤더

    std::vector<int16_t> pcm(x.size());
    int clipped = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        bool c;
        pcm[i] = toPcm16(x[i], c);
        if (c) ++clipped;
    }
    out.write(reinterpret_cast<const char*>(pcm.data()), pcm.size() * sizeof(int16_t));
    if (clippedCount) *clippedCount = clipped;
    return static_cast<bool>(out);
}

bool readWav(const std::string& path, std::vector<double>& x, int& fs) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    char riff[4], wave[4];
    uint32_t riffSize;
    in.read(riff, 4); in.read(reinterpret_cast<char*>(&riffSize), 4); in.read(wave, 4);
    if (std::strncmp(riff, "RIFF", 4) != 0 || std::strncmp(wave, "WAVE", 4) != 0) {
        std::cerr << "RIFF/WAVE 형식이 아닙니다: " << path << "\n";
        return false;
    }

    uint16_t audioFormat = 0, channels = 0, bits = 0;
    uint32_t sampleRate = 0;
    bool haveFmt = false;
    // 청크를 하나씩 읽으며 "fmt "와 "data"를 찾는다 (다른 청크는 건너뜀)
    while (in) {
        char id[4];
        uint32_t size;
        in.read(id, 4);
        in.read(reinterpret_cast<char*>(&size), 4);
        if (!in) break;
        if (std::strncmp(id, "fmt ", 4) == 0) {
            std::vector<char> buf(size);
            in.read(buf.data(), size);
            std::memcpy(&audioFormat, &buf[0], 2);
            std::memcpy(&channels,    &buf[2], 2);
            std::memcpy(&sampleRate,  &buf[4], 4);
            std::memcpy(&bits,        &buf[14], 2);
            haveFmt = true;
        } else if (std::strncmp(id, "data", 4) == 0) {
            if (!haveFmt || audioFormat != 1 || bits != 16) {
                std::cerr << "16비트 PCM WAV만 지원합니다.\n";
                return false;
            }
            size_t frames = size / (channels * 2);
            std::vector<int16_t> pcm(frames * channels);
            in.read(reinterpret_cast<char*>(pcm.data()), frames * channels * 2);
            x.assign(frames, 0.0);
            for (size_t i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int c = 0; c < channels; ++c) sum += pcm[i * channels + c];
                x[i] = sum / channels / 32768.0;   // 채널 평균 → [-1, 1)
            }
            fs = static_cast<int>(sampleRate);
            return true;
        } else {
            in.seekg(size + (size & 1), std::ios::cur); // 모르는 청크는 건너뜀(홀수 길이는 1바이트 패딩)
        }
    }
    std::cerr << "data 청크를 찾지 못했습니다.\n";
    return false;
}

int quantize16(std::vector<double>& x) {
    int clipped = 0;
    for (double& v : x) {
        bool c;
        v = toPcm16(v, c) / 32767.0;
        if (c) ++clipped;
    }
    return clipped;
}
