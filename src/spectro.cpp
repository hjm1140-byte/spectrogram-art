// spectro.cpp — 이미지 ↔ 소리 변환 구현
#include "spectro.h"
#include <random>
#include <algorithm>
#include <iostream>

// ---------------------------------------------------------------------------
// 인코딩
// ---------------------------------------------------------------------------
std::vector<double> encodeImage(const GrayImage& img, const SpectroParams& p) {
    const int H = img.h, W = img.w, N = p.samplesPerCol();
    std::vector<double> x(static_cast<size_t>(W) * N, 0.0);

    std::mt19937 rng(p.seed);
    std::uniform_real_distribution<double> U(0.0, 2.0 * PI);   // 위상: [0, 2π) 균등분포

    for (int r = 0; r < H; ++r) {
        double randomPhi = U(rng);                           // 모드와 상관없이 뽑아 난수 순서를 고정
        double phi = (p.phase == PhaseMode::Random) ? randomPhi : PI / 2;  // Aligned: sin(θ+π/2) = cos θ
        double w   = 2.0 * PI * p.rowFreq(r, H) / p.fs;      // 한 샘플당 위상 증가량 ω = 2πf/fs
        double cw = std::cos(w), sw = std::sin(w);

        const int half = static_cast<int>(p.fade * N / 2.0);  // 경계 양쪽으로 섞는 샘플 수
        for (int c = 0; c < W; ++c) {
            double A     = img.at(c, r) / 255.0;                       // 픽셀 밝기 → 진폭 (AM)
            double Aprev = (c > 0)     ? img.at(c - 1, r) / 255.0 : A;
            double Anext = (c < W - 1) ? img.at(c + 1, r) / 255.0 : A;
            if (A == 0.0 && (half == 0 || (Aprev == 0.0 && Anext == 0.0))) continue;
            size_t n0 = static_cast<size_t>(c) * N;
            // 열 시작 시각의 위상을 정확히 계산 → 위상이 열 경계에서 끊기지 않음(전역 시간 n 기준)
            double ph = w * static_cast<double>(n0) + phi;
            double re = std::cos(ph), im = std::sin(ph);     // 회전자 e^{j(ωn+φ)}
            for (int k = 0; k < N; ++k) {
                double a = A;
                if (half > 0 && k < half) {                  // 열 앞부분: 이전 열 진폭에서 서서히 넘어옴
                    double m = 0.5 * (1.0 - double(k) / half);
                    a = (1.0 - m) * A + m * Aprev;
                } else if (half > 0 && k >= N - half) {      // 열 뒷부분: 다음 열 진폭으로 서서히 넘어감
                    double m = 0.5 * (1.0 - double(N - 1 - k) / half);
                    a = (1.0 - m) * A + m * Anext;
                }
                x[n0 + k] += a * im;                         // a·sin(ωn + φ)
                double nre = re * cw - im * sw;              // 복소수 곱으로 한 샘플 회전(sin 호출 대신)
                im = re * sw + im * cw;
                re = nre;
            }
        }
    }
    return x;
}

// ---------------------------------------------------------------------------
// 디코딩
// ---------------------------------------------------------------------------
GrayImage decodeImage(const std::vector<double>& x, const SpectroParams& p, int H, int W,
                      Window win, double gain, const std::vector<double>& freqs) {
    const int N = p.samplesPerCol();
    std::vector<double> wv(N, 1.0);
    if (win == Window::Hann)
        for (int k = 0; k < N; ++k) wv[k] = 0.5 - 0.5 * std::cos(2.0 * PI * (k + 0.5) / N);
    double sumw = 0.0;
    for (double v : wv) sumw += v;

    std::vector<double> amp(static_cast<size_t>(H) * W, 0.0);
    for (int r = 0; r < H; ++r) {
        double f = freqs.empty() ? p.rowFreq(r, H) : freqs[r];
        double w = 2.0 * PI * f / p.fs;
        double cw = std::cos(w), sw = std::sin(w);
        for (int c = 0; c < W; ++c) {
            size_t n0 = static_cast<size_t>(c) * N;
            if (n0 + N > x.size()) break;
            double re = std::cos(w * static_cast<double>(n0)), im = std::sin(w * static_cast<double>(n0));
            double I = 0.0, Q = 0.0;
            for (int k = 0; k < N; ++k) {
                double v = x[n0 + k] * wv[k];
                I += v * re;                                 // Σ x·w·cos(ωn) : cos 성분과의 내적
                Q += v * im;                                 // Σ x·w·sin(ωn) : sin 성분과의 내적
                double nre = re * cw - im * sw;
                im = re * sw + im * cw;
                re = nre;
            }
            // 사인파 A·sin(ωn+φ)라면 √(I²+Q²) ≈ A·Σw/2 이므로 2/Σw 를 곱하면 진폭 A
            amp[static_cast<size_t>(r) * W + c] = 2.0 * std::sqrt(I * I + Q * Q) / sumw;
        }
    }

    if (gain <= 0.0) {                                       // 배율을 모르면 상위 0.5% 진폭을 255로
        std::vector<double> s(amp);
        size_t idx = static_cast<size_t>(0.995 * (s.size() - 1));
        std::nth_element(s.begin(), s.begin() + idx, s.end());
        gain = std::max(s[idx], 1e-12);
    }
    GrayImage img(W, H);
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            double v = amp[static_cast<size_t>(r) * W + c] / gain * 255.0;
            img.at(c, r) = static_cast<uint8_t>(std::clamp(std::lround(v), 0L, 255L));
        }
    return img;
}

// ---------------------------------------------------------------------------
// FFT와 블라인드 스펙트로그램
// ---------------------------------------------------------------------------
void fft(std::vector<double>& re, std::vector<double>& im) {
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) {                  // 비트 반전 순서로 재배열
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (size_t len = 2; len <= n; len <<= 1) {              // 나비 연산
        double ang = -2.0 * PI / static_cast<double>(len);
        double wr = std::cos(ang), wi = std::sin(ang);
        for (size_t i = 0; i < n; i += len) {
            double cr = 1.0, ci = 0.0;
            for (size_t k = 0; k < len / 2; ++k) {
                size_t a = i + k, b = i + k + len / 2;
                double tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                re[b] = re[a] - tr; im[b] = im[a] - ti;
                re[a] += tr;        im[a] += ti;
                double ncr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr; cr = ncr;
            }
        }
    }
}

namespace {
// 어두운 보라 → 주황 → 밝은 노랑 컬러맵 (스펙트로그램 표시용)
void colormap(double t, uint8_t* rgb) {
    static const double cp[8][3] = {{0,0,4},{40,11,84},{101,21,110},{159,42,99},
                                    {212,72,66},{245,125,21},{250,193,39},{252,255,164}};
    t = std::clamp(t, 0.0, 1.0) * 7.0;
    int i = std::min(static_cast<int>(t), 6);
    double f = t - i;
    for (int c = 0; c < 3; ++c) rgb[c] = static_cast<uint8_t>(cp[i][c] + f * (cp[i + 1][c] - cp[i][c]));
}
} // namespace

bool writeSpectrogramBmp(const std::string& path, const std::vector<double>& x, int fs,
                         int fftSize, int hop, double fmaxShow, double dbRange) {
    if (x.size() < static_cast<size_t>(fftSize)) return false;
    int frames = static_cast<int>((x.size() - fftSize) / hop + 1);
    int bins = std::min(fftSize / 2, static_cast<int>(fmaxShow / fs * fftSize));
    std::vector<double> win(fftSize), db(static_cast<size_t>(frames) * bins);
    for (int k = 0; k < fftSize; ++k) win[k] = 0.5 - 0.5 * std::cos(2.0 * PI * k / (fftSize - 1));

    double maxDb = -1e9;
    std::vector<double> re(fftSize), im(fftSize);
    for (int f = 0; f < frames; ++f) {
        for (int k = 0; k < fftSize; ++k) { re[k] = x[static_cast<size_t>(f) * hop + k] * win[k]; im[k] = 0.0; }
        fft(re, im);
        for (int b = 0; b < bins; ++b) {
            double v = 20.0 * std::log10(std::sqrt(re[b] * re[b] + im[b] * im[b]) + 1e-12);
            db[static_cast<size_t>(f) * bins + b] = v;
            maxDb = std::max(maxDb, v);
        }
    }
    // 가로 = 시간(프레임), 세로 = 주파수(위쪽이 높은 주파수)
    std::vector<uint8_t> rgb(static_cast<size_t>(frames) * bins * 3);
    for (int f = 0; f < frames; ++f)
        for (int b = 0; b < bins; ++b) {
            double t = (db[static_cast<size_t>(f) * bins + b] - (maxDb - dbRange)) / dbRange;
            int y = bins - 1 - b;
            colormap(t, &rgb[(static_cast<size_t>(y) * frames + f) * 3]);
        }
    return writeBmpRGB(path, frames, bins, rgb);
}

// ---------------------------------------------------------------------------
// 보조 함수
// ---------------------------------------------------------------------------
double normalizePeak(std::vector<double>& x, double target) {
    double peak = 0.0;
    for (double v : x) peak = std::max(peak, std::fabs(v));
    if (peak == 0.0) return 1.0;
    double g = target / peak;
    for (double& v : x) v *= g;
    return g;
}

double rms(const std::vector<double>& x, size_t begin, size_t end) {
    double s = 0.0;
    for (size_t i = begin; i < end; ++i) s += x[i] * x[i];
    return std::sqrt(s / static_cast<double>(end - begin));
}

double crestFactor(const std::vector<double>& x, size_t begin, size_t end) {
    double peak = 0.0;
    for (size_t i = begin; i < end; ++i) peak = std::max(peak, std::fabs(x[i]));
    return peak / rms(x, begin, end);
}

double psnr(const GrayImage& a, const GrayImage& b) {
    double mse = 0.0;
    for (size_t i = 0; i < a.px.size(); ++i) {
        double d = double(a.px[i]) - double(b.px[i]);
        mse += d * d;
    }
    mse /= static_cast<double>(a.px.size());
    if (mse == 0.0) return 99.0;                             // 완전히 같으면 99 dB로 표기
    return 10.0 * std::log10(255.0 * 255.0 / mse);
}

void addGaussianNoise(std::vector<double>& x, double sigma, unsigned seed) {
    std::default_random_engine gen(seed);                    // 5강과 같은 방식의 정규분포 난수
    std::normal_distribution<double> gauss(0.0, sigma);
    for (double& v : x) v += gauss(gen);
}
