# 소리 속에 그림 숨기기: 스펙트로그램 아트 인코더·디코더

**소프트웨어랩(EE370) 기말 Term Project** · 2024105592 황지민
GitHub: https://github.com/hjm1140-byte/spectrogram-art

BMP 이미지를 소리(WAV)로 바꾸는 프로그램이다. 그 소리를 스펙트로그램(가로 = 시간, 세로 = 주파수)으로 그리면 원래 그림이 나타난다. 같은 WAV에서 원본 이미지를 다시 복원할 수 있고, 배경 음악의 15 kHz 이상 대역에 그림을 숨겼다가 꺼내는 것도 가능하다.

![개요](results/overview_encode_decode.png)

## 1. 연계 강의

| 강의 | 비중 | 프로그램에서 쓰인 곳 |
|---|---|---|
| 1-1, 1-2강 사인파·WAV | 핵심 | 이미지의 행마다 다른 주파수의 사인파를 두고, 픽셀 밝기로 진폭을 바꾸는 AM 합성(`encodeImage`). 44바이트 헤더 WAV 직접 입출력(`wav.cpp`). 나이퀴스트 조건을 어길 때 생기는 에일리어싱 예측(E3) |
| 2강 BMP | 핵심 | 24비트 BMP 직접 파싱(아래 행부터 저장, 4바이트 패딩, `bmp.cpp`). 복원 이미지와 스펙트로그램을 BMP로 저장. PSNR 평가 |
| 5강 랜덤 | 보조 | 행마다 무작위 위상을 줘서 파고율을 낮춤(E2). 중심극한정리로 합성 신호가 가우시안이 됨을 히스토그램으로 확인. 가우시안 잡음 내성 실험, 몬테카를로 반복 |

강의 실습에서 더 나아간 부분:
- 사인파 수백 개를 동시에 합성
- 내적(구간 적분)으로 진폭을 추정하는 디코더를 만듦. 6강 QPSK의 내적 복조와 같은 원리
- FFT 스펙트로그램 뷰어를 직접 구현
- 음악 속에 그림을 숨기는 기능
- 이론값과 비교하는 정량 실험 6가지를 진행. 직접 찍은 사진 실험도 포함

## 2. 원리

이미지 크기가 H×W일 때, 행 r(맨 위 = 0)과 열 c는 다음처럼 대응한다.

- 행 r → 주파수 `f_r = fmin + (H−1−r)·Δf`. (위쪽 행일수록 높은 주파수이다.)
- 열 c → 시간 구간 `[c·T, (c+1)·T)`
- 신호는 `x[n] = Σ_r (픽셀(r,c)/255) · sin(2π f_r n / fs + φ_r)`

복원할 때는 열 구간마다 각 행 주파수의 cos·sin과 내적해서 진폭을 구함 : `Â = 2·|Σ x[n]·w[n]·e^{-j2πf_r n/fs}| / Σw[n]`.
**Δf·T가 정수이면 서로 다른 행의 사인파가 그 구간에서 직교** 그래서 이웃 행이 섞이지 않고 완벽하게 복원 가능(E1).

## 3. 개발 환경

| 항목 | 버전 |
|---|---|
| OS | Ubuntu 24.04 (Windows 10/11 + Visual Studio 2022에서도 CMake로 빌드 가능) |
| C++ | C++17, g++ 13.3.0, CMake 3.28 — **표준 라이브러리만 사용** (WAV·BMP·FFT 직접 구현) |
| Python (그래프용) | Python 3.13, numpy 2.5.3, matplotlib 3.11.2, Pillow 13.0.0 (`src/python/requirements.txt`) |

## 4. 빌드와 실행 (명령어 그대로)

```bash
# 1) 빌드 — 방법 A: CMake (Visual Studio 2022는 '폴더 열기'로 CMakeLists.txt 자동 인식)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# 1) 빌드 — 방법 B: g++ 직접
mkdir -p build
g++ -std=c++17 -O2 -o build/spectro      src/main.cpp        src/spectro.cpp src/wav.cpp src/bmp.cpp src/melody.cpp
g++ -std=c++17 -O2 -o build/experiments  src/experiments.cpp src/spectro.cpp src/wav.cpp src/bmp.cpp src/melody.cpp

# 2) 기본 사용 (build 폴더에서)
cd build
./spectro encode ../data/khu_test.bmp khu.wav                          # 이미지 → 소리 (10.24초)
./spectro view   khu.wav khu_spectrogram.bmp --fmax 11025             # 스펙트로그램으로 그림 확인
./spectro decode khu.wav khu_decoded.bmp --height 128 --ref ../data/khu_test.bmp   # 복원 + PSNR 출력

# 3) 음악 속에 숨기기
./spectro melody melody.wav                                           # 배경 음악 생성 (직접 작곡)
./spectro hide melody.wav ../data/banner.bmp hidden.wav --level -30   # 음악 대비 -30 dB로 숨김
./spectro view hidden.wav hidden_spectrogram.bmp --fmax 20000
./spectro decode hidden.wav banner_out.bmp --height 64 --fmin 15000

# 4) 실험 E1~E6 전체 재현 (약 20초) → results/*.csv, *.bmp
./experiments
cd ..
pip install -r src/python/requirements.txt
python src/python/plot_results.py                                     # → results/*.png
```

Visual Studio 2022에서 '로컬 폴더 열기'로 이 폴더를 열고 '모두 빌드'하면 out\build\x64-Debug\spectro.exe가 생성. 터미널에서 [Console]::OutputEncoding = [System.Text.Encoding]::UTF8을 먼저 실행하면 한글이 깨짐 방지.

**주요 옵션:**
- `--fmin 1000 --df 50 --coldur 0.04`: 시작 주파수, 행 간격, 열 길이
- `--phase random|aligned`: 위상 방식
- `--window hann|rect`: 디코딩 창 함수
- `--fade 0.2`: 열 경계 크로스페이드
- `--level -30`: 숨김 세기

인코드와 디코드에는 같은 `--fmin --df --coldur`를 써야 함.

## 5. 결과 요약

| 실험 | 확인한 것 | 결과 | 이론·기준과 비교 |
|---|---|---|---|
| 기본 왕복 | 256×128 → WAV(16비트) → 복원 | **PSNR 오차 0** (모든 화소 일치) | 성공 기준 40 dB 이상 충족 |
| E1 해상도 | Δf·T = 0.25~4 | Δf·T = 1, 2, 3, 4에서만 오차 0. 정수가 아니면 사각 창 10-32 dB, Hann 창은 Δf·T > 2 구간에서 40-60 dB | 정수일 때 직교한다는 이론과 일치 |
| E2 위상·파고율 | N = 1~256개 사인파 | 정렬 위상 파고율 = √(2N)과 0.0% 차이. 무작위 위상은 256개에서도 3.4 | √(2 ln 2N) 근사와 비슷 |
| E2 잡음 | σ = 0.0005~0.1 | 같은 잡음에서 무작위 위상이 **11.2 dB** 높음 | 배율 비 예측 11.3 dB (차이 0.1 dB). 라이스 분포 모델 곡선과 일치 |
| E3 에일리어싱 | fs = 16 kHz, 10개 주파수 | 접힘 주파수 측정 오차 < 10⁻¹² Hz. 예측 위치로 읽은 그림 오차 0, 뒤집힘 무시 시 5.2 dB | `f_a = |f − fs·round(f/fs)|` |
| E4 음악 숨김 | 음악 대비 −10~−70 dB | Hann 창: −30 dB까지 오차 0, −70 dB에서도 33.5 dB. 사각 창은 −30 dB에서 25.6 dB | 성공 기준(−30 dB에서 30 dB) 충족 |
| E5 크로스페이드 | 페이드 0~0.5 | 클릭 성분(8 kHz 이상 에너지) −45 → −64 dB, 대신 PSNR 오차 0 → 43~33 dB | 화질과 음질의 trade-off |
| E6 직접 찍은 사진 | 풍경 213×160, 고양이 120×160 | 잡음 없이 오차 0. 같은 잡음에서 글자 이미지보다 0.7~2.9 dB 좋음 | 라이스 분포 이론 곡선과 일치. 검은 화소 효과 예측 1.95 dB, 측정 1.9 dB |

결과 그림: `results/` 폴더의 `e1_psnr_vs_product.png`, `e6_photos.png`, `e2_noise_psnr.png`, `e2_crest_factor.png`, `e3_alias_image.png`, `e4_hidden_psnr.png`, `e4_hidden_overview.png`, `e5_fade_tradeoff.png` 등이 존재. 원자료는 `*.csv`

**분석 포인트:**
- 위상을 정렬하면 20 ms마다 사인파가 한꺼번에 겹쳐 뾰족한 펄스가 생성. 따라서 클리핑을 피하려면 전체 크기를 3.7배 줄여야 하고, 같은 잡음에서 화질이 그만큼 나빠짐(E2).
- 음악이 섞이면 사각 창은 강한 저음 성분이 사이드로브를 타고 15 kHz 대역까지 새어 들어옴. Hann 창은 사이드로브가 빠르게 줄어들고, Δf·T = 2에서는 직교성도 유지돼서 두 가지 장점을 다 얻을 수 있었음(E1, E4).
- 열 경계에서 진폭이 갑자기 바뀌면 넓은 대역의 '클릭'이 생겨 스펙트로그램에 세로 줄무늬가 보임. 페이드로 줄일 수 있지만, 페이드 구간이 이웃 열과 섞여서 복원 화질은 떨어짐(E5).
- 잡음은 진폭을 더하기만 해서(라이스 분포), 검은 화소가 많을수록 오차가 큼. 따라서 중간 밝기가 많은 사진이 글자 이미지보다 잡음에 강함을 확인(E6).

**한계와 개선 방향:**
- 실제 스피커 → 마이크 전송은 해보지 못함. 실제 환경에서는 시작 시점 동기화(프리앰블)와 기기별 주파수 응답 보정이 필요할 것으로 예상됨.
- 15 kHz 이상 소리는 일부 사람에게 들릴 수 있음. 숨김 세기와 들리는 정도의 관계는 청취 실험으로 확인해야 함.
- 현재는 흑백만 지원. 컬러는 RGB를 다른 대역에 나눠 넣는 방식으로 확장 가능.

## 6. 폴더 구조

```
TP_2024105592_황지민/
├─ TP계획서_2024105592_황지민.pdf
├─ README.md, CMakeLists.txt
├─ src/        main.cpp(명령행), spectro.*(인코더·디코더·FFT), wav.*, bmp.*, melody.*, experiments.cpp
│  └─ python/  make_test_images.py, plot_results.py, requirements.txt
├─ data/       khu_test.bmp, banner.bmp, landscape.bmp·cat.bmp(직접 찍은 사진의 흑백 변환본), melody.wav
├─ results/    실험 CSV, 복원·스펙트로그램 BMP, 그래프 PNG, 예시 WAV
├─ slides/     발표자료.pdf
├─ video/      발표영상.mp4, script.txt(발표 대본)
└─ etc/        demo_reveal.mp4(소리 재생과 함께 그림이 나타나는 데모, 29초), slides_src/slides.html(발표자료 원본)
```

## 7. AI 활용 내역

| 도구 | 용도 | 검증 방법 |
|---|---|---|
| Claude (Anthropic) | 주제 후보 비교와 구체화, 실험 설계 아이디어(Δf·T 직교성, 위상·파고율) | 강의자료(1강, 2강, 5강)와 대조. 실험으로 직접 확인 |
| Claude | C++ 코드 초안(WAV·BMP 입출력, 인코더·디코더, FFT, 실험 루프)과 Python 그래프 스크립트 작성 보조 | 직접 빌드·실행해 왕복 PSNR 확인. 1-2강 44바이트 헤더, 2강 BMP 구조(아래 행부터, 4바이트 패딩)와 비교. 결과를 이론값(√(2N), 접힘 공식, 배율 비 dB, 라이스 분포)과 대조 |
| Claude | 계획서·README·발표자료 문장 다듬기 | 실험 CSV 수치와 문서 수치를 하나씩 대조 |

실험 중 AI 초안을 고친 사례가 두 가지 존재.
- E4에서 사각 창 결과가 나쁘게 나와 원인을 조사함. 배경 음악의 음 끝이 뚝 끊기는 부분을 페이드 처리로 고쳤고, 그래도 남는 저하는 창 함수 문제(사이드로브 누설)임을 Hann 창 비교로 확인.
- E2 히스토그램이 들쭉날쭉했던 원인은 Δf = 50 Hz라서 신호가 20 ms 주기로 반복되기 때문으로, 위상 시드 50개를 모으는 방식으로 고쳤어요.

## 8. 참고 출처

- 소프트웨어랩 강의자료 1-1강(Text sine), 1-2강(Wave file), 2강(BMP file), 5강(Random processing), 6강(QPSK, 내적 복조)
- A. V. Oppenheim, R. W. Schafer, *Discrete-Time Signal Processing*, 3rd ed., Pearson, 2010: 샘플링·에일리어싱, DFT, 창 함수
- F. J. Harris, "On the use of windows for harmonic analysis with the discrete Fourier transform," *Proc. IEEE*, vol. 66, no. 1, 1978
- Wikipedia, "Spectrogram", "Crest factor", "Rice distribution"
- 외부 코드나 데이터는 쓰지 않았어요. 테스트 이미지와 배경 음악은 직접 생성했고(`src/python/make_test_images.py`, `src/melody.cpp`), 사진 2장은 직접 촬영. 글꼴은 Noto Sans CJK(SIL Open Font License) 사용.

## 9. 진행 과정 및 소감

- **주제 선정:** 여러 강의 주제들이 있었지만 한눈에 새로운 결과물을 만들어보고 확인해보기에는 이미지, 소리가 직접적인 것 같다는 생각이 들었다. 실제로 수업 실습을 진행하면서 다른 주제들에 비해 이 두 가지가 코드만으로 이미지, 소리 파일이 만들어진다는 부분이 신기했고 흥미로웠기 때문에 크게 1강, 2강 내용을 토대로 주제를 정하게 되었다.
- **사진 촬영과 실험:** 원래는 실험용 이미지로 경희대학교의 로고와 쿠옹이 등을 사용하려 했으나, 저작권 등의 우려로 텍스트 이미지와 직접 찍은 풍경 사진, 고양이 사진을 흑백 BMP로 바꿔 실험 E6에 사용했다.
- **Windows 빌드와 검증:** Visual Studio 2022에서 빌드하다 `/O2`와 `/RTC1` 옵션 충돌 에러(D8016)를 발견해 CMakeLists.txt를 고쳤다. 한글 출력 깨짐도 해결했다. Windows 실행 결과가 리눅스 결과와 소수점까지 같음을 확인했다.
- **소감:** 전에는 소리와 그림이 서로 완전히 분리된 대상이라고 생각했으나 소프트웨어에서는 "숫자 배열"이라는 같은 대상이라는 것을 직접적으로 체감할 수 있었다. 
