// melody.h — 숨김 실험용 배경 음악 합성 (1-1강 사인파 합성 응용)
#pragma once
#include <vector>

// 직접 만든 C장조 8마디 선율 + 베이스. 배음 6개, 지수 감쇠 포락선.
// 가장 높은 배음도 6 kHz 아래라서 15 kHz 이상 대역은 비어 있다.
std::vector<double> makeMelody(int fs);
