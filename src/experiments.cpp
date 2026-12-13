// experiments.cpp — 정량 실험 E1~E5 를 실행해 results/ 에 CSV와 BMP를 저장
//
//   E1 주파수 간격 × 열 길이(Δf·T)에 따른 복원 화질 — 사인파 직교성 검증
//   E2 위상 설정(정렬 vs 무작위)과 파고율, 잡음 속 화질 — 중심극한정리·가우시안 잡음
//   E3 나이퀴스트를 넘는 주파수의 에일리어싱 — 접힘 위치 예측 vs 측정
//   E4 음악 속 숨김 — 숨김 세기별 복원 화질
//   E5 열 경계 크로스페이드 — 클릭(대역 밖 누설) vs 화질 trade-off
//   E6 직접 찍은 사진(풍경·고양이) — 회색 단계가 많은 실제 이미지의 복원과 잡음 내성
//
// 실행: build 폴더에서 ./experiments   (데이터 ../data, 결과 ../results)
#include "wav.h"
#include "bmp.h"
#include "spectro.h"
#include "melody.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

namespace {
std::string DATA = "../data/";
std::string OUT  = "../results/";

// 인코딩 → 최대값 0.99로 정규화 → 16비트 양자화. 곱한 배율을 돌려줌
double encodeForWav(const GrayImage& img, const SpectroParams& p, std::vector<double>& x) {
    x = encodeImage(img, p);
    double g = normalizePeak(x, 0.99);
    quantize16(x);
    return g;
}

std::string fmt(double v, int prec = 2) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(prec) << v;
    return s.str();
}

// ---------------------------------------------------------------- E1
void expResolution(const GrayImage& img) {
    std::ofstream csv(OUT + "e1_resolution.csv");
    csv << "product,coldur_ms,duration_s,psnr_rect,psnr_hann\n";
    for (int i = 2; i <= 32; ++i) {
        SpectroParams p;                                     // fmin = 1000 = 20·Δf → fmin·T 도 정수가 됨
        p.colDur = i * 0.125 / p.df;
        int N = p.samplesPerCol();
        double prod = N / double(p.fs) * p.df;               // 샘플 단위 반올림 후 실제 Δf·T
        std::vector<double> x;
        double g = encodeForWav(img, p, x);
        GrayImage dr = decodeImage(x, p, img.h, img.w, Window::Rect, g);
        GrayImage dh = decodeImage(x, p, img.h, img.w, Window::Hann, g);
        csv << prod << "," << N * 1000.0 / p.fs << "," << x.size() / double(p.fs) << ","
            << psnr(img, dr) << "," << psnr(img, dh) << "\n";
        if (i == 4 || i == 6 || i == 8 || i == 12 || i == 16)
            writeBmpGray(OUT + "e1_decoded_rect_p" + fmt(i * 0.125) + ".bmp", dr);
        if (i == 4 || i == 8)
            writeBmpGray(OUT + "e1_decoded_hann_p" + fmt(i * 0.125) + ".bmp", dh);
    }
    std::cout << "E1 완료: e1_resolution.csv\n";
}

// ---------------------------------------------------------------- E2
void expPhase(const GrayImage& img) {
    // (a) 흰색 열 하나(N개 행 모두 진폭 1)의 파고율
    std::ofstream csv(OUT + "e2_crest.csv");
    csv << "N,cf_aligned,cf_random_mean,cf_random_std\n";
    for (int N = 1; N <= 256; N *= 2) {
        GrayImage col(1, N, 255);
        SpectroParams p;
        p.colDur = 1.0;                                      // 1초 = 44100 샘플
        p.phase = PhaseMode::Aligned;
        std::vector<double> x = encodeImage(col, p);
        double cfA = crestFactor(x, 0, x.size());
        p.phase = PhaseMode::Random;
        double s = 0, s2 = 0;
        const int trials = 30;                               // 위상 무작위 추출 30회 몬테카를로
        for (int t = 1; t <= trials; ++t) {
            p.seed = t;
            std::vector<double> y = encodeImage(col, p);
            double cf = crestFactor(y, 0, y.size());
            s += cf; s2 += cf * cf;
        }
        double mean = s / trials;
        csv << N << "," << cfA << "," << mean << "," << std::sqrt(std::max(0.0, s2 / trials - mean * mean)) << "\n";
    }

    // (b) 무작위 위상 N=128 신호의 진폭 분포 (σ = √(N/2) 로 나눠 표준화) → 가우시안과 비교
    //     Δf=50 Hz 배수 주파수라 신호가 20 ms 주기로 반복되므로, 위상 시드 50개를 모아 표본 수를 늘린다
    {
        GrayImage col(1, 128, 255);
        SpectroParams p;
        p.colDur = 0.02;                                     // 한 주기(20 ms) = 882 샘플
        double sigma = std::sqrt(128 / 2.0);
        const int bins = 100;
        std::vector<double> hist(bins, 0.0);
        size_t total = 0;
        for (unsigned seed = 1; seed <= 50; ++seed) {
            p.seed = seed;
            std::vector<double> x = encodeImage(col, p);
            for (double v : x) {
                int b = static_cast<int>((v / sigma + 5.0) / 10.0 * bins);
                if (b >= 0 && b < bins) hist[b] += 1.0;
            }
            total += x.size();
        }
        std::ofstream h(OUT + "e2_histogram.csv");
        h << "z,density\n";
        for (int b = 0; b < bins; ++b)
            h << -5.0 + (b + 0.5) * 10.0 / bins << "," << hist[b] / (total * (10.0 / bins)) << "\n";

        // 파형 비교용: N=32 일 때 앞 25 ms
        GrayImage c32(1, 32, 255);
        SpectroParams pa, pr;
        pa.colDur = pr.colDur = 0.1;
        pa.phase = PhaseMode::Aligned;
        std::vector<double> xa = encodeImage(c32, pa), xr = encodeImage(c32, pr);
        std::ofstream w(OUT + "e2_waveform.csv");
        w << "t_ms,aligned,random\n";
        for (int n = 0; n < 44100 * 25 / 1000; ++n) w << n * 1000.0 / 44100 << "," << xa[n] << "," << xr[n] << "\n";
    }

    // (c) 같은 잡음(절대 크기 σ) 속에서 위상 방식별 복원 화질
    SpectroParams pr, pa;
    pa.phase = PhaseMode::Aligned;
    std::vector<double> xr = encodeImage(img, pr), xa = encodeImage(img, pa);
    double cfR = crestFactor(xr, 0, xr.size()), cfA = crestFactor(xa, 0, xa.size());
    double gR = normalizePeak(xr, 0.99), gA = normalizePeak(xa, 0.99);
    std::ofstream gcsv(OUT + "e2_gain.csv");
    gcsv << "mode,gain,crest,samples_per_col\n"
         << "random," << gR << "," << cfR << "," << pr.samplesPerCol() << "\n"
         << "aligned," << gA << "," << cfA << "," << pa.samplesPerCol() << "\n";

    std::ofstream n(OUT + "e2_noise.csv");
    n << "sigma,psnr_random,psnr_aligned\n";
    const double sigmas[] = {0.0005, 0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1};
    for (double sg : sigmas) {
        std::vector<double> yr = xr, ya = xa;
        addGaussianNoise(yr, sg, 7);
        addGaussianNoise(ya, sg, 7);
        quantize16(yr);
        quantize16(ya);
        GrayImage dr = decodeImage(yr, pr, img.h, img.w, Window::Rect, gR);
        GrayImage da = decodeImage(ya, pa, img.h, img.w, Window::Rect, gA);
        n << sg << "," << psnr(img, dr) << "," << psnr(img, da) << "\n";
        if (sg == 0.02) {
            writeBmpGray(OUT + "e2_decoded_random_sigma0.02.bmp", dr);
            writeBmpGray(OUT + "e2_decoded_aligned_sigma0.02.bmp", da);
        }
    }
    std::cout << "E2 완료: e2_crest.csv, e2_histogram.csv, e2_noise.csv (파고율 무작위 " << cfR
              << ", 정렬 " << cfA << ")\n";
}

// ---------------------------------------------------------------- E3
double aliasFreq(double f, double fs) { return std::fabs(f - fs * std::round(f / fs)); }  // [0, fs/2] 로 접힘

void expAlias(const GrayImage& img) {
    const int fs = 16000, NF = 16384;
    std::ofstream csv(OUT + "e3_alias_tones.csv");
    csv << "f_in,f_theory,f_measured,err_hz\n";
    const double tones[] = {3000, 6000, 7500, 9000, 10000, 12000, 14500, 17000, 20000, 23000};
    for (double f : tones) {
        std::vector<double> re(NF), im(NF, 0.0);
        for (int k = 0; k < NF; ++k)                         // fs = 16 kHz 로 샘플링한 사인파 + Hann 창
            re[k] = std::sin(2.0 * PI * f * k / fs) * (0.5 - 0.5 * std::cos(2.0 * PI * k / (NF - 1)));
        fft(re, im);
        std::vector<double> mag(NF / 2 + 1);
        for (int k = 0; k <= NF / 2; ++k) mag[k] = std::log(std::sqrt(re[k] * re[k] + im[k] * im[k]) + 1e-12);
        int kmax = static_cast<int>(std::max_element(mag.begin() + 1, mag.end() - 1) - mag.begin());
        // 포물선 보간으로 봉우리 위치를 빈(bin) 사이까지 추정
        double d = 0.5 * (mag[kmax - 1] - mag[kmax + 1]) / (mag[kmax - 1] - 2 * mag[kmax] + mag[kmax + 1]);
        double fm = (kmax + d) * fs / NF;
        double ft = aliasFreq(f, fs);
        csv << f << "," << ft << "," << fm << "," << fm - ft << "\n";
    }

    // 이미지 전체를 나이퀴스트(8 kHz) 위 8.5~14.85 kHz 에 인코딩
    SpectroParams p;
    p.fs = fs;
    p.fmin = 8500;
    std::vector<double> x;
    double g = encodeForWav(img, p, x);
    writeWav(OUT + "e3_alias_fs16k.wav", x, fs);
    writeSpectrogramBmp(OUT + "e3_alias_spectrogram.bmp", x, fs, 1024, 128, 8000, 70);

    std::vector<double> fPred(img.h), fWrong(img.h);
    for (int r = 0; r < img.h; ++r) {
        fPred[r]  = aliasFreq(p.rowFreq(r, img.h), fs);              // 이론으로 예측한 접힌 위치
        fWrong[r] = aliasFreq(p.rowFreq(img.h - 1 - r, img.h), fs);  // 뒤집힘을 무시하고 읽은 경우
    }
    GrayImage dp = decodeImage(x, p, img.h, img.w, Window::Rect, g, fPred);
    GrayImage dw = decodeImage(x, p, img.h, img.w, Window::Rect, g, fWrong);
    writeBmpGray(OUT + "e3_decoded_predicted.bmp", dp);
    writeBmpGray(OUT + "e3_decoded_ignore_flip.bmp", dw);
    std::ofstream c2(OUT + "e3_alias_image.csv");
    c2 << "method,psnr\npredicted_alias," << psnr(img, dp) << "\nignore_flip," << psnr(img, dw) << "\n";
    std::cout << "E3 완료: 예측 위치 PSNR " << psnr(img, dp) << " dB, 뒤집힘 무시 " << psnr(img, dw) << " dB\n";
}

// ---------------------------------------------------------------- E4
void expHidden() {
    GrayImage banner;
    readBmpGray(DATA + "banner.bmp", banner);
    std::vector<double> music = makeMelody(44100);
    writeWav(DATA + "melody.wav", music, 44100);             // 배경 음악도 data/ 에 저장

    SpectroParams p;
    p.fmin = 15000;                                          // 15.0 ~ 18.15 kHz 고음역에 숨김
    std::vector<double> hidden = encodeImage(banner, p);
    double rmsM = rms(music, 0, music.size()), rmsH = rms(hidden, 0, hidden.size());

    std::ofstream csv(OUT + "e4_hidden.csv");
    csv << "level_db,psnr_rect,psnr_hann,psnr_hann_noise\n";
    for (int L = -10; L >= -70; L -= 10) {
        double scale = rmsM * std::pow(10.0, L / 20.0) / rmsH;
        std::vector<double> mix = music;
        if (mix.size() < hidden.size()) mix.resize(hidden.size(), 0.0);
        for (size_t i = 0; i < hidden.size(); ++i) mix[i] += scale * hidden[i];
        double peak = 0.0;
        for (double v : mix) peak = std::max(peak, std::fabs(v));
        double gn = peak > 0.99 ? normalizePeak(mix, 0.99) : 1.0;
        std::vector<double> noisy = mix;
        addGaussianNoise(noisy, 0.001, 11);                  // 녹음 잡음 바닥(-60 dBFS) 가정
        quantize16(mix);
        quantize16(noisy);
        GrayImage dr = decodeImage(mix, p, banner.h, banner.w, Window::Rect, scale * gn);
        GrayImage dc = decodeImage(mix, p, banner.h, banner.w, Window::Hann, scale * gn);   // 음악 누설 억제
        GrayImage dn = decodeImage(noisy, p, banner.h, banner.w, Window::Hann, scale * gn);
        csv << L << "," << psnr(banner, dr) << "," << psnr(banner, dc) << "," << psnr(banner, dn) << "\n";
        if (L == -50) writeBmpGray(OUT + "e4_decoded_-50dB_rect.bmp", dr);
        if (L == -30) {
            writeWav(OUT + "e4_hidden_music_-30dB.wav", mix, 44100);
            writeSpectrogramBmp(OUT + "e4_hidden_spectrogram_-30dB.bmp", mix, 44100, 2048, 256, 20000, 90);
        }
        if (L == -30 || L == -50 || L == -70) writeBmpGray(OUT + "e4_decoded_" + std::to_string(L) + "dB.bmp", dc);
        if (L == -40) writeBmpGray(OUT + "e4_decoded_-40dB_noise.bmp", dn);
    }
    std::cout << "E4 완료: e4_hidden.csv\n";
}

// ---------------------------------------------------------------- E5
void expFade(const GrayImage& img) {
    std::ofstream csv(OUT + "e5_fade.csv");
    csv << "fade,psnr_rect,oob_db\n";
    const double fades[] = {0.0, 0.05, 0.1, 0.2, 0.3, 0.5};
    for (double fd : fades) {
        SpectroParams p;
        p.fade = fd;
        std::vector<double> x;
        double g = encodeForWav(img, p, x);
        GrayImage d = decodeImage(x, p, img.h, img.w, Window::Rect, g);
        // 이미지 대역(1.0~7.35 kHz) 밖 8 kHz 이상 에너지 비율 → 진폭 급변이 만드는 '클릭' 성분
        size_t NF = 1;
        while (NF < x.size()) NF <<= 1;
        std::vector<double> re(NF, 0.0), im(NF, 0.0);
        std::copy(x.begin(), x.end(), re.begin());
        fft(re, im);
        double eIn = 0, eOut = 0;
        for (size_t k = 1; k < NF / 2; ++k) {
            double e = re[k] * re[k] + im[k] * im[k];
            (k * double(p.fs) / NF >= 8000.0 ? eOut : eIn) += e;
        }
        csv << fd << "," << psnr(img, d) << "," << 10.0 * std::log10(eOut / (eIn + eOut)) << "\n";
        if (fd == 0.0 || fd == 0.2)
            writeSpectrogramBmp(OUT + "e5_spectrogram_fade" + fmt(fd) + ".bmp", x, p.fs, 2048, 256, 11025, 80);
    }
    std::cout << "E5 완료: e5_fade.csv\n";
}

// ---------------------------------------------------------------- E6
void expPhotos(const GrayImage& textImg) {
    const char* names[] = {"landscape", "cat"};
    std::vector<GrayImage> imgs{textImg};
    for (const char* n : names) {
        GrayImage g;
        if (!readBmpGray(DATA + n + ".bmp", g)) { std::cout << "E6 건너뜀: " << n << ".bmp 없음\n"; return; }
        imgs.push_back(g);
    }
    SpectroParams p;                                         // 기본 설정 (Δf·T = 2, 무작위 위상)
    std::vector<std::vector<double>> sig(imgs.size());
    std::vector<double> gain(imgs.size());
    std::ofstream info(OUT + "e6_photos_info.csv");
    info << "image,width,height,duration_s,crest,gain,psnr_roundtrip\n";
    const char* labels[] = {"khu_test", "landscape", "cat"};
    for (size_t i = 0; i < imgs.size(); ++i) {
        sig[i] = encodeImage(imgs[i], p);
        double cf = crestFactor(sig[i], 0, sig[i].size());
        gain[i] = normalizePeak(sig[i], 0.99);
        std::vector<double> q = sig[i];
        quantize16(q);
        GrayImage d = decodeImage(q, p, imgs[i].h, imgs[i].w, Window::Hann, gain[i]);
        info << labels[i] << "," << imgs[i].w << "," << imgs[i].h << "," << q.size() / double(p.fs) << ","
             << cf << "," << gain[i] << "," << psnr(imgs[i], d) << "\n";
        if (i > 0) {
            writeWav(OUT + "e6_" + labels[i] + ".wav", q, p.fs);
            writeSpectrogramBmp(OUT + "e6_spectrogram_" + std::string(labels[i]) + ".bmp", q, p.fs, 2048, 256, 9500, 40);
        }
    }
    std::ofstream csv(OUT + "e6_photos_noise.csv");
    csv << "sigma,psnr_khu_test,psnr_landscape,psnr_cat\n";
    const double sigmas[] = {0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1};
    for (double sg : sigmas) {
        csv << sg;
        for (size_t i = 0; i < imgs.size(); ++i) {
            std::vector<double> y = sig[i];
            addGaussianNoise(y, sg, 7);
            quantize16(y);
            GrayImage d = decodeImage(y, p, imgs[i].h, imgs[i].w, Window::Hann, gain[i]);
            csv << "," << psnr(imgs[i], d);
            if (i > 0 && (sg == 0.02 || sg == 0.05))
                writeBmpGray(OUT + "e6_decoded_" + labels[i] + "_sigma" + fmt(sg) + ".bmp", d);
        }
        csv << "\n";
    }
    std::cout << "E6 완료: e6_photos_info.csv, e6_photos_noise.csv\n";
}
} // namespace

int main(int argc, char** argv) {
    if (argc >= 3) { DATA = argv[1]; OUT = argv[2]; }        // 경로를 바꾸려면: experiments <data/> <results/>
    GrayImage img;
    if (!readBmpGray(DATA + "khu_test.bmp", img)) return 1;

    // 기본 설정 예시 파일: 인코딩 WAV, 블라인드 스펙트로그램, 복원 이미지
    SpectroParams p;
    std::vector<double> x;
    double g = encodeForWav(img, p, x);
    writeWav(OUT + "encoded_khu_test.wav", x, p.fs);
    writeSpectrogramBmp(OUT + "spectrogram_khu_test.bmp", x, p.fs, 2048, 256, 11025, 80);
    writeBmpGray(OUT + "decoded_khu_test.bmp", decodeImage(x, p, img.h, img.w, Window::Rect, g));

    expResolution(img);
    expPhase(img);
    expAlias(img);
    expHidden();
    expFade(img);
    expPhotos(img);
    return 0;
}
