// wav.h — 16비트 PCM WAV 파일 읽기/쓰기 (1-2강 Wave file 응용)
#pragma once
#include <string>
#include <vector>
#include <cstdint>

// 1-2강에서 다룬 44바이트 표준 WAV 헤더 구조
struct WavHeader {
    char     chunkID[4];      // "RIFF"
    uint32_t chunkSize;       // 36 + 데이터 바이트 수
    char     format[4];       // "WAVE"
    char     subchunk1ID[4];  // "fmt "
    uint32_t subchunk1Size;   // PCM = 16
    uint16_t audioFormat;     // PCM = 1
    uint16_t numChannels;     // 모노 = 1
    uint32_t sampleRate;      // 샘플링 주파수 fs
    uint32_t byteRate;        // fs * 채널 수 * 2
    uint16_t blockAlign;      // 채널 수 * 2
    uint16_t bitsPerSample;   // 16
    char     subchunk2ID[4];  // "data"
    uint32_t subchunk2Size;   // 데이터 바이트 수
};

// [-1, 1] 범위 실수 신호를 16비트 모노 WAV로 저장.
// 범위를 넘는 샘플은 잘라내고(clipping) 그 개수를 clippedCount에 돌려준다.
bool writeWav(const std::string& path, const std::vector<double>& x, int fs, int* clippedCount = nullptr);

// WAV를 읽어 [-1, 1] 실수 신호로 변환(스테레오는 좌우 평균).
// 휴대폰 녹음처럼 fmt/data 외의 청크가 끼어 있어도 건너뛰고 읽는다.
bool readWav(const std::string& path, std::vector<double>& x, int& fs);

// 16비트 저장 → 다시 읽기 과정을 메모리에서 흉내 냄(양자화 + 클리핑)
int quantize16(std::vector<double>& x);
