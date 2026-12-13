// bmp.h — 24비트 BMP 읽기/쓰기와 흑백 이미지 (2강 BMP file 응용)
#pragma once
#include <string>
#include <vector>
#include <cstdint>

// 흑백 이미지. px[y * w + x], y = 0 이 '맨 위' 행 (BMP는 아래 행부터 저장되므로 읽을 때 뒤집음)
struct GrayImage {
    int w = 0, h = 0;
    std::vector<uint8_t> px;
    GrayImage() = default;
    GrayImage(int width, int height, uint8_t fill = 0) : w(width), h(height), px(static_cast<size_t>(width) * height, fill) {}
    uint8_t& at(int x, int y)       { return px[static_cast<size_t>(y) * w + x]; }
    uint8_t  at(int x, int y) const { return px[static_cast<size_t>(y) * w + x]; }
};

// 24비트(또는 32비트) 무압축 BMP를 읽어 흑백으로 변환 (Y = 0.299R + 0.587G + 0.114B)
bool readBmpGray(const std::string& path, GrayImage& img);

// 흑백 이미지를 24비트 BMP로 저장
bool writeBmpGray(const std::string& path, const GrayImage& img);

// 컬러 이미지 저장. rgb는 위쪽 행부터 R,G,B 순서
bool writeBmpRGB(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb);

// 최근접 이웃 방식 크기 변경 (실험용 축소)
GrayImage resizeNearest(const GrayImage& src, int newW, int newH);
