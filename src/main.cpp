// main.cpp — 명령행 프로그램 spectro
//
// 사용법:
//   spectro encode <입력.bmp> <출력.wav> [옵션]          이미지를 소리로 변환
//   spectro decode <입력.wav> <출력.bmp> --height H [옵션] 소리에서 이미지 복원
//   spectro view   <입력.wav> <출력.bmp> [--fmax F]      블라인드 스펙트로그램 그림 저장
//   spectro hide   <음악.wav> <입력.bmp> <출력.wav> [--level dB] [옵션]  음악의 고음역에 이미지 숨기기
//   spectro melody <출력.wav>                            숨김 실험용 배경 음악 생성
//
// 공통 옵션: --fs 44100 --fmin 1000 --df 50 --coldur 0.04 --phase random|aligned --fade 0 --window hann|rect
#include "wav.h"
#include "bmp.h"
#include "spectro.h"
#include "melody.h"
#include <iostream>
#include <map>
#include <string>
#include <cstdlib>
#include <algorithm>
#include <cmath>

namespace {

void usage() {
    std::cout <<
        "spectro encode <in.bmp> <out.wav> [--fs 44100 --fmin 1000 --df 50 --coldur 0.04 --phase random|aligned]\n"
        "spectro decode <in.wav> <out.bmp> --height 128 [--fmin --df --coldur --window hann|rect --gain g --ref 원본.bmp]\n"
        "spectro view   <in.wav> <out.bmp> [--fft 2048 --hop 256 --fmax 20000 --db 80]\n"
        "spectro hide   <music.wav> <in.bmp> <out.wav> [--level -30 --fmin 15000 --df 50 --coldur 0.04]\n"
        "spectro melody <out.wav>\n";
}

// "--키 값" 형태의 옵션을 map 으로 정리
std::map<std::string, std::string> parseOptions(int argc, char** argv, int start) {
    std::map<std::string, std::string> opt;
    for (int i = start; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        if (k.rfind("--", 0) == 0) opt[k.substr(2)] = argv[i + 1];
    }
    return opt;
}

double getD(const std::map<std::string, std::string>& o, const std::string& k, double def) {
    auto it = o.find(k);
    return it == o.end() ? def : std::atof(it->second.c_str());
}

SpectroParams paramsFrom(const std::map<std::string, std::string>& o, double defFmin) {
    SpectroParams p;
    p.fs     = static_cast<int>(getD(o, "fs", 44100));
    p.fmin   = getD(o, "fmin", defFmin);
    p.df     = getD(o, "df", 50.0);
    p.colDur = getD(o, "coldur", 0.04);
    p.seed   = static_cast<unsigned>(getD(o, "seed", 2024));
    p.fade   = getD(o, "fade", 0.0);
    auto it = o.find("phase");
    p.phase = (it != o.end() && it->second == "aligned") ? PhaseMode::Aligned : PhaseMode::Random;
    return p;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) { usage(); return 1; }
    std::string cmd = argv[1];

    if (cmd == "encode" && argc >= 4) {
        auto o = parseOptions(argc, argv, 4);
        SpectroParams p = paramsFrom(o, 1000.0);
        GrayImage img;
        if (!readBmpGray(argv[2], img)) return 2;
        double fmax = p.rowFreq(0, img.h);
        if (fmax >= p.fs / 2.0)
            std::cout << "[주의] 최고 주파수 " << fmax << " Hz 가 나이퀴스트 주파수 " << p.fs / 2.0
                      << " Hz 이상 → 에일리어싱 발생\n";
        std::vector<double> x = encodeImage(img, p);
        double g = normalizePeak(x, 0.99);                    // 최대값을 0.99로 맞춰 클리핑 방지
        int clipped = 0;
        writeWav(argv[3], x, p.fs, &clipped);
        std::cout << "이미지 " << img.w << "x" << img.h << " → " << x.size() / double(p.fs) << " s, "
                  << p.rowFreq(img.h - 1, img.h) << "~" << fmax << " Hz, 파고율 "
                  << crestFactor(x, 0, x.size()) << ", 배율 " << g << "\n";
        return 0;
    }
    if (cmd == "decode" && argc >= 4) {
        auto o = parseOptions(argc, argv, 4);
        SpectroParams p = paramsFrom(o, 1000.0);
        std::vector<double> x;
        int fs;
        if (!readWav(argv[2], x, fs)) return 2;
        p.fs = fs;
        int H = static_cast<int>(getD(o, "height", 128));
        int W = static_cast<int>(x.size() / p.samplesPerCol());
        Window win = (o.count("window") && o["window"] == "rect") ? Window::Rect : Window::Hann;  // 기본 Hann (E1·E4 결과)
        GrayImage img = decodeImage(x, p, H, W, win, getD(o, "gain", 0.0));
        writeBmpGray(argv[3], img);
        std::cout << "복원 이미지 " << W << "x" << H << " 저장: " << argv[3] << "\n";
        if (o.count("ref")) {                                 // 원본과 비교(선택)
            GrayImage ref;
            if (readBmpGray(o["ref"], ref) && ref.w == img.w && ref.h == img.h)
                std::cout << "PSNR = " << psnr(ref, img) << " dB\n";
        }
        return 0;
    }
    if (cmd == "view" && argc >= 4) {
        auto o = parseOptions(argc, argv, 4);
        std::vector<double> x;
        int fs;
        if (!readWav(argv[2], x, fs)) return 2;
        bool ok = writeSpectrogramBmp(argv[3], x, fs, static_cast<int>(getD(o, "fft", 2048)),
                                      static_cast<int>(getD(o, "hop", 256)), getD(o, "fmax", fs / 2.0),
                                      getD(o, "db", 80));
        std::cout << (ok ? "스펙트로그램 저장: " : "실패: ") << argv[3] << "\n";
        return ok ? 0 : 3;
    }
    if (cmd == "hide" && argc >= 5) {
        auto o = parseOptions(argc, argv, 5);
        SpectroParams p = paramsFrom(o, 15000.0);
        std::vector<double> music;
        int fs;
        if (!readWav(argv[2], music, fs)) return 2;
        p.fs = fs;
        GrayImage img;
        if (!readBmpGray(argv[3], img)) return 2;
        std::vector<double> hidden = encodeImage(img, p);
        double level = getD(o, "level", -30.0);
        // 이미지 신호의 RMS를 음악 RMS의 level dB 만큼으로 맞춘다
        double scale = rms(music, 0, music.size()) * std::pow(10.0, level / 20.0) / rms(hidden, 0, hidden.size());
        if (music.size() < hidden.size()) music.resize(hidden.size(), 0.0);
        for (size_t i = 0; i < hidden.size(); ++i) music[i] += scale * hidden[i];
        double peak = 0.0;
        for (double v : music) peak = std::max(peak, std::fabs(v));
        if (peak > 0.99) normalizePeak(music, 0.99);
        writeWav(argv[4], music, fs);
        std::cout << "음악에 이미지 숨김 완료 (" << level << " dB, " << p.rowFreq(img.h - 1, img.h) << "~"
                  << p.rowFreq(0, img.h) << " Hz) → " << argv[4] << "\n"
                  << "복원: spectro decode " << argv[4] << " out.bmp --height " << img.h << " --fmin " << p.fmin
                  << " --df " << p.df << " --coldur " << p.colDur << "\n";
        return 0;
    }
    if (cmd == "melody") {
        std::vector<double> y = makeMelody(44100);
        writeWav(argv[2], y, 44100);
        std::cout << "배경 음악 저장: " << argv[2] << " (" << y.size() / 44100.0 << " s)\n";
        return 0;
    }
    usage();
    return 1;
}
