// melody.cpp — 배경 음악 합성 구현
#include "melody.h"
#include "spectro.h"
#include <algorithm>
#include <cmath>

std::vector<double> makeMelody(int fs) {
    // MIDI 음 번호(0 = 쉼표). 8분음표 32개 = 8마디
    const int mel[]  = {64, 67, 69, 67, 64, 62, 60, 62,  64, 67, 72, 71, 69, 67, 64, 0,
                        65, 69, 72, 69, 67, 64, 62, 64,  60, 62, 64, 67, 64, 62, 60, 0};
    const int bass[] = {48, 45, 41, 43, 48, 45, 43, 48};            // 마디마다 하나
    const double beat = 0.3125;                                     // 96 BPM의 8분음표 길이 [s]
    const int nMel = sizeof(mel) / sizeof(mel[0]);
    std::vector<double> y(static_cast<size_t>(nMel * beat * fs) + fs / 2, 0.0);

    auto addNote = [&](int midi, double t0, double dur, double amp) {
        if (midi == 0) return;
        double f0 = 440.0 * std::pow(2.0, (midi - 69) / 12.0);      // 12평균율 음 높이
        size_t n0 = static_cast<size_t>(t0 * fs), len = static_cast<size_t>(dur * fs);
        for (size_t n = 0; n < len && n0 + n < y.size(); ++n) {
            double t = static_cast<double>(n) / fs;
            double env = std::min(1.0, t / 0.01) * std::exp(-3.0 * t / dur);  // 빠른 어택 + 지수 감쇠
            env *= std::min(1.0, static_cast<double>(len - n) / (0.02 * fs));  // 마지막 20 ms 서서히 0으로(끊김 클릭 방지)
            double s = 0.0;
            for (int h = 1; h <= 6; ++h) s += std::sin(2.0 * PI * f0 * h * t) / h;  // 배음 1~6
            y[n0 + n] += amp * env * s;
        }
    };
    for (int i = 0; i < nMel; ++i) addNote(mel[i], i * beat, beat * 1.6, 0.30);
    for (int b = 0; b < 8; ++b)     addNote(bass[b], b * 4 * beat, 4 * beat * 1.1, 0.22);
    normalizePeak(y, 0.8);
    return y;
}
