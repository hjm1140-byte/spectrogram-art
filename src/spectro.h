// spectro.h — 이미지 ↔ 소리 변환(스펙트로그램 아트) 핵심 함수
//
// 원리: 이미지의 행(row) 하나 = 사인파 하나(주파수), 열(column) 하나 = 시간 구간 하나.
//       픽셀 밝기는 그 시간 구간에서 해당 사인파의 진폭이 된다 (1-1강 AM 신호와 같은 원리).
//       맨 위 행이 가장 높은 주파수가 되도록 배치해, 스펙트로그램(세로축 = 주파수)에서 그림이 바로 서 보인다.
#pragma once
#include "bmp.h"
#include <vector>
#include <string>
#include <cmath>

const double PI = 3.14159265358979323846;

enum class PhaseMode { Random, Aligned };   // Random: 행마다 무작위 위상, Aligned: 모든 행 위상 동일(코사인)
enum class Window    { Rect, Hann };        // 디코딩 창 함수

struct SpectroParams {
    int       fs      = 44100;     // 샘플링 주파수 [Hz]
    double    fmin    = 1000.0;    // 맨 아래 행의 주파수 [Hz]
    double    df      = 50.0;      // 행 사이 주파수 간격 Δf [Hz]
    double    colDur  = 0.04;      // 열 하나의 길이 T [s]  (Δf·T = 2 가 기본값)
    PhaseMode phase   = PhaseMode::Random;
    unsigned  seed    = 2024;      // 무작위 위상 시드
    double    fade    = 0.0;       // 열 경계 크로스페이드 길이(열 길이 대비 비율, 0 = 진폭 급변)

    int    samplesPerCol() const { return static_cast<int>(std::lround(colDur * fs)); }
    // row 0 = 맨 위 행 = 가장 높은 주파수
    double rowFreq(int row, int H) const { return fmin + (H - 1 - row) * df; }
};

// 인코딩: 흑백 이미지 → 신호. 행 r 의 진폭 = 픽셀/255 (아직 정규화 전)
std::vector<double> encodeImage(const GrayImage& img, const SpectroParams& p);

// 디코딩: 신호 → 흑백 이미지.
//   각 열 구간에서 행 주파수의 cos, sin 과 내적(= 구간 적분)해 진폭을 추정한다.
//   gain  : 인코딩 신호에 곱해진 배율. 0 이하이면 상위 0.5% 진폭을 흰색(255)으로 자동 보정
//   freqs : 비워 두면 p.rowFreq() 사용, 값을 주면 그 주파수들로 디코딩(에일리어싱 실험용)
GrayImage decodeImage(const std::vector<double>& x, const SpectroParams& p, int H, int W,
                      Window win, double gain, const std::vector<double>& freqs = {});

// 블라인드 스펙트로그램: 인코딩 설정을 모르는 상태에서 FFT로 시간-주파수 그림을 BMP로 저장
bool writeSpectrogramBmp(const std::string& path, const std::vector<double>& x, int fs,
                         int fftSize, int hop, double fmaxShow, double dbRange);

// 최대 절댓값이 target 이 되도록 신호 크기를 맞추고, 곱한 배율을 돌려준다
double normalizePeak(std::vector<double>& x, double target);

double rms(const std::vector<double>& x, size_t begin, size_t end);
double crestFactor(const std::vector<double>& x, size_t begin, size_t end);   // 파고율 = 최대 |x| / RMS
double psnr(const GrayImage& a, const GrayImage& b);                         // [dB]
void   addGaussianNoise(std::vector<double>& x, double sigma, unsigned seed); // 5강 가우시안 잡음

// 기본 FFT (radix-2, 제자리 계산). re/im 길이는 2의 거듭제곱
void fft(std::vector<double>& re, std::vector<double>& im);
