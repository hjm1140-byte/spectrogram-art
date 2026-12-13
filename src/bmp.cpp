// bmp.cpp — 24비트 BMP 입출력 구현
#include "bmp.h"
#include <fstream>
#include <iostream>
#include <cmath>
#include <cstdlib>

namespace {
// 리틀 엔디언 정수 쓰기/읽기 도우미 (구조체 패딩 문제를 피하려고 필드를 하나씩 기록)
void put16(std::ofstream& o, uint16_t v) { o.put(char(v & 0xFF)); o.put(char(v >> 8)); }
void put32(std::ofstream& o, uint32_t v) { for (int i = 0; i < 4; ++i) o.put(char((v >> (8 * i)) & 0xFF)); }
uint16_t get16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }
uint32_t get32(const uint8_t* p) { return uint32_t(p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24)); }
} // namespace

bool readBmpGray(const std::string& path, GrayImage& img) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { std::cerr << "BMP 파일을 열 수 없습니다: " << path << "\n"; return false; }
    uint8_t fh[14], ih[40];
    in.read(reinterpret_cast<char*>(fh), 14);              // 파일 헤더 14바이트
    in.read(reinterpret_cast<char*>(ih), 40);              // 정보 헤더 40바이트
    if (fh[0] != 'B' || fh[1] != 'M') { std::cerr << "BMP 형식이 아닙니다.\n"; return false; }

    uint32_t dataOffset = get32(fh + 10);
    int32_t  width      = static_cast<int32_t>(get32(ih + 4));
    int32_t  height     = static_cast<int32_t>(get32(ih + 8));  // 음수면 위쪽 행부터 저장된 BMP
    uint16_t bpp        = get16(ih + 14);
    uint32_t compress   = get32(ih + 16);
    if ((bpp != 24 && bpp != 32) || compress != 0) {
        std::cerr << "24/32비트 무압축 BMP만 지원합니다 (현재 " << bpp << "비트).\n";
        return false;
    }
    bool topDown = height < 0;
    int H = std::abs(height), W = width;
    int bytesPerPixel = bpp / 8;
    int rowSize = ((W * bytesPerPixel + 3) / 4) * 4;      // 한 행은 4바이트 배수로 패딩

    std::vector<uint8_t> row(rowSize);
    img = GrayImage(W, H);
    in.seekg(dataOffset, std::ios::beg);
    for (int r = 0; r < H; ++r) {
        in.read(reinterpret_cast<char*>(row.data()), rowSize);
        int y = topDown ? r : (H - 1 - r);                 // BMP는 기본적으로 맨 아래 행부터 저장
        for (int x = 0; x < W; ++x) {
            const uint8_t* p = &row[x * bytesPerPixel];    // 저장 순서는 B, G, R
            double Y = 0.114 * p[0] + 0.587 * p[1] + 0.299 * p[2];
            img.at(x, y) = static_cast<uint8_t>(std::lround(Y));
        }
    }
    return static_cast<bool>(in);
}

bool writeBmpRGB(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    int rowSize = ((w * 3 + 3) / 4) * 4;
    uint32_t dataSize = static_cast<uint32_t>(rowSize) * h;
    // 파일 헤더
    out.put('B'); out.put('M');
    put32(out, 54 + dataSize); put16(out, 0); put16(out, 0); put32(out, 54);
    // 정보 헤더 (BITMAPINFOHEADER)
    put32(out, 40); put32(out, static_cast<uint32_t>(w)); put32(out, static_cast<uint32_t>(h));
    put16(out, 1); put16(out, 24); put32(out, 0); put32(out, dataSize);
    put32(out, 2835); put32(out, 2835); put32(out, 0); put32(out, 0);
    std::vector<uint8_t> row(rowSize, 0);
    for (int r = 0; r < h; ++r) {
        int y = h - 1 - r;                                 // 맨 아래 행부터 기록
        for (int x = 0; x < w; ++x) {
            const uint8_t* p = &rgb[(static_cast<size_t>(y) * w + x) * 3];
            row[x * 3 + 0] = p[2];                         // B
            row[x * 3 + 1] = p[1];                         // G
            row[x * 3 + 2] = p[0];                         // R
        }
        out.write(reinterpret_cast<const char*>(row.data()), rowSize);
    }
    return static_cast<bool>(out);
}

bool writeBmpGray(const std::string& path, const GrayImage& img) {
    std::vector<uint8_t> rgb(static_cast<size_t>(img.w) * img.h * 3);
    for (size_t i = 0; i < img.px.size(); ++i) rgb[i * 3] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = img.px[i];
    return writeBmpRGB(path, img.w, img.h, rgb);
}

GrayImage resizeNearest(const GrayImage& src, int newW, int newH) {
    GrayImage dst(newW, newH);
    for (int y = 0; y < newH; ++y)
        for (int x = 0; x < newW; ++x)
            dst.at(x, y) = src.at(x * src.w / newW, y * src.h / newH);
    return dst;
}
