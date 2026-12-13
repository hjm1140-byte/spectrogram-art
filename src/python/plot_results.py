# plot_results.py — results/*.csv, *.bmp 를 그래프·비교 그림(PNG)으로 정리
# 실행: python src/python/plot_results.py   (experiments 실행 후)
import os
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
RES = os.path.join(ROOT, "results")
DATA = os.path.join(ROOT, "data")

# ---- 공통 스타일: 한글 폰트, 옅은 격자, 2px 선
for name in ["Noto Sans CJK KR", "Malgun Gothic", "AppleGothic", "NanumGothic"]:
    if any(f.name == name for f in font_manager.fontManager.ttflist):
        plt.rcParams["font.family"] = name
        break
plt.rcParams.update({
    "axes.unicode_minus": False, "figure.dpi": 150, "savefig.dpi": 150,
    "axes.spines.top": False, "axes.spines.right": False,
    "axes.edgecolor": "#888888", "axes.labelcolor": "#222222",
    "xtick.color": "#555555", "ytick.color": "#555555",
    "axes.grid": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.8,
    "lines.linewidth": 2.0, "font.size": 11, "legend.frameon": False,
})
BLUE, ORANGE, AQUA, GRAY = "#257de0", "#f47230", "#00b894", "#777777"
CAP = 70.0   # PSNR 99(오차 0)은 그래프 위쪽 한계로 표시


def load(name):
    return np.genfromtxt(os.path.join(RES, name), delimiter=",", names=True, dtype=None, encoding="utf-8")


def save(fig, name):
    fig.tight_layout()
    fig.savefig(os.path.join(RES, name), facecolor="white")
    plt.close(fig)
    print("saved", name)


def capped(v):
    v = np.asarray(v, dtype=float)
    return np.minimum(v, CAP), v >= 99


def bmp(name, folder=RES):
    return np.array(Image.open(os.path.join(folder, name)).convert("RGB"))


# ---------------------------------------------------------------- E1
def plot_e1():
    d = load("e1_resolution.csv")
    fig, ax = plt.subplots(figsize=(7.2, 4.0))
    for key, color, label in [("psnr_rect", BLUE, "사각 창"), ("psnr_hann", ORANGE, "Hann 창")]:
        y, perfect = capped(d[key])
        ax.plot(d["product"], y, color=color, marker="o", markersize=4, label=label)
    ax.axhline(CAP, color=GRAY, linestyle=":", linewidth=1)
    ax.text(2.1, CAP - 5.5, "위쪽 끝 = 오차 0", color="#444444", fontsize=9)
    for k in [1, 2, 3, 4]:
        ax.axvline(k, color=GRAY, linestyle="--", linewidth=0.8)
    ax.set_xlabel("주파수 간격 × 열 길이  Δf·T")
    ax.set_ylabel("복원 이미지 PSNR [dB]")
    ax.set_ylim(0, CAP + 3)
    ax.set_title("E1. Δf·T 가 정수일 때 행끼리 직교 → 완벽 복원", loc="left", fontsize=12)
    ax.legend(loc="lower right")
    save(fig, "e1_psnr_vs_product.png")

    names = ["e1_decoded_rect_p0.50.bmp", "e1_decoded_rect_p0.75.bmp", "e1_decoded_rect_p1.00.bmp",
             "e1_decoded_rect_p1.50.bmp", "e1_decoded_hann_p0.50.bmp", "e1_decoded_rect_p2.00.bmp"]
    titles = ["사각 창 Δf·T=0.5", "사각 창 Δf·T=0.75", "사각 창 Δf·T=1", "사각 창 Δf·T=1.5",
              "Hann 창 Δf·T=0.5", "사각 창 Δf·T=2"]
    psn = dict(zip(np.round(d["product"], 3), d["psnr_rect"]))
    fig, axs = plt.subplots(2, 3, figsize=(9, 3.6))
    for ax, n, t in zip(axs.flat, names, titles):
        ax.imshow(bmp(n)); ax.set_title(t, fontsize=10); ax.axis("off")
    save(fig, "e1_decoded_grid.png")


# ---------------------------------------------------------------- E2
def plot_e2():
    d = load("e2_crest.csv")
    N = d["N"].astype(float)
    fig, ax = plt.subplots(figsize=(6.6, 4.0))
    ax.plot(N, np.sqrt(2 * N), color=GRAY, linestyle="--", linewidth=1.5, label="이론: 정렬 √(2N)")
    ax.plot(N, d["cf_aligned"], color=BLUE, marker="o", markersize=7, linestyle="none", label="측정: 위상 정렬")
    Ng = N[N >= 4]
    ax.plot(Ng, np.sqrt(2 * np.log(2 * Ng)), color=GRAY, linestyle=":", linewidth=1.5, label="근사: 무작위 √(2 ln 2N)")
    ax.errorbar(N, d["cf_random_mean"], yerr=d["cf_random_std"], color=ORANGE, marker="s", markersize=6,
                linestyle="none", capsize=3, label="측정: 무작위 위상 (30회 평균±표준편차)")
    ax.set_xscale("log", base=2)
    ax.set_xlabel("동시에 울리는 사인파 개수 N")
    ax.set_ylabel("파고율 (최대값 / RMS)")
    ax.set_title("E2-a. 무작위 위상은 파고율이 거의 늘지 않는다", loc="left", fontsize=12)
    ax.legend(fontsize=9, loc="upper left")
    save(fig, "e2_crest_factor.png")

    h = load("e2_histogram.csv")
    z = h["z"]
    fig, ax = plt.subplots(figsize=(6.0, 3.6))
    ax.bar(z, h["density"], width=(z[1] - z[0]) * 0.9, color=BLUE, label="측정 (N=128, 시드 50개)")
    ax.plot(z, np.exp(-z ** 2 / 2) / np.sqrt(2 * np.pi), color="#222222", linewidth=1.5, label="표준정규분포")
    ax.set_xlabel("표준화한 샘플값  x / √(N/2)")
    ax.set_ylabel("확률밀도")
    ax.set_title("E2-b. 무작위 위상 사인파의 합 = 가우시안 (중심극한정리)", loc="left", fontsize=12)
    ax.legend(fontsize=9, loc="upper left")
    save(fig, "e2_histogram.png")

    w = load("e2_waveform.csv")
    fig, axs = plt.subplots(2, 1, figsize=(7.0, 3.8), sharex=True, sharey=True)
    axs[0].plot(w["t_ms"], w["aligned"], color=BLUE, linewidth=1.2)
    axs[0].set_title("위상 정렬: 20 ms마다 뾰족한 펄스 (최대 32)", loc="left", fontsize=10)
    axs[1].plot(w["t_ms"], w["random"], color=ORANGE, linewidth=1.2)
    axs[1].set_title("무작위 위상: 잡음처럼 고르게 퍼짐", loc="left", fontsize=10)
    axs[1].set_xlabel("시간 [ms]")
    for a in axs:
        a.set_ylabel("진폭")
    save(fig, "e2_waveform.png")

    # (c) 잡음 속 PSNR: 측정 vs 이론(가우시안 잡음 → 진폭 추정치는 라이스 분포)
    g = {row["mode"]: row for row in load("e2_gain.csv")}
    n = load("e2_noise.csv")
    img = bmp("khu_test.bmp", DATA)[:, :, 0].astype(float).ravel()
    rng = np.random.default_rng(0)

    def theory_psnr(sigma, gain, nsamp):
        s = 255.0 * sigma * np.sqrt(2.0 / nsamp) / gain           # 화소 단위 I/Q 잡음 표준편차 (사각 창)
        mse = []
        for _ in range(3):
            i = img + rng.normal(0, s, img.size)
            q = rng.normal(0, s, img.size)
            est = np.clip(np.round(np.sqrt(i * i + q * q)), 0, 255)
            mse.append(np.mean((est - img) ** 2))
        m = np.mean(mse)
        return 99.0 if m == 0 else 10 * np.log10(255 ** 2 / m)

    sig = n["sigma"]
    sfine = np.logspace(np.log10(sig.min()), np.log10(sig.max()), 30)
    fig, ax = plt.subplots(figsize=(6.8, 4.0))
    for mode, color, label in [("random", BLUE, "무작위 위상"), ("aligned", ORANGE, "위상 정렬")]:
        th = [theory_psnr(s, float(g[mode]["gain"]), float(g[mode]["samples_per_col"])) for s in sfine]
        ax.plot(sfine, capped(th)[0], color=color, linestyle="--", linewidth=1.2, alpha=0.8)
        ax.plot(sig, capped(n["psnr_" + mode])[0], color=color, marker="o", markersize=6, linestyle="none",
                label=f"{label} 측정 (파고율 {float(g[mode]['crest']):.1f})")
    ax.plot([], [], color=GRAY, linestyle="--", linewidth=1.2, label="이론 (라이스 분포 모델)")
    ax.set_xscale("log")
    ax.set_xlabel("더한 가우시안 잡음 표준편차 σ (WAV 최대값 = 1)")
    ax.set_ylabel("복원 PSNR [dB]")
    ax.set_ylim(0, CAP + 3)
    i01 = int(np.where(np.isclose(sig, 0.01))[0][0])
    gap = n["psnr_random"][i01] - n["psnr_aligned"][i01]
    pred = 20 * np.log10(float(g["random"]["gain"]) / float(g["aligned"]["gain"]))
    ax.annotate(f"차이 {gap:.1f} dB\n(배율 비 예측 {pred:.1f} dB)", xy=(0.01, n["psnr_aligned"][i01]),
                xytext=(0.0012, 12), fontsize=9, color="#333333",
                arrowprops=dict(arrowstyle="->", color="#666666", lw=1))
    ax.set_title("E2-c. 같은 잡음에서 무작위 위상이 약 11 dB 유리", loc="left", fontsize=12)
    ax.legend(fontsize=9, loc="upper right")
    save(fig, "e2_noise_psnr.png")

    fig, axs = plt.subplots(1, 2, figsize=(8.4, 2.6))
    for ax, f, t, key in [(axs[0], "e2_decoded_random_sigma0.02.bmp", "무작위 위상", "psnr_random"),
                          (axs[1], "e2_decoded_aligned_sigma0.02.bmp", "위상 정렬", "psnr_aligned")]:
        v = n[key][np.isclose(sig, 0.02)][0]
        ax.imshow(bmp(f)); ax.set_title(f"{t}, σ=0.02 → {v:.1f} dB", fontsize=10); ax.axis("off")
    save(fig, "e2_decoded_compare.png")


# ---------------------------------------------------------------- E3
def plot_e3():
    d = load("e3_alias_tones.csv")
    fs = 16000
    f = np.linspace(0, 24000, 2000)
    fa = np.abs(f - fs * np.round(f / fs))
    fig, ax = plt.subplots(figsize=(6.8, 3.8))
    ax.axvspan(fs / 2 / 1000, 24, color="#f3f3f3", zorder=0)
    ax.text(fs / 2 / 1000 + 0.3, 8.4, "나이퀴스트(8 kHz) 초과 → 접힘", fontsize=9, color="#555555")
    ax.set_xlim(0, 24)
    ax.set_ylim(0, 10.8)
    ax.plot(f / 1000, fa / 1000, color=GRAY, linestyle="--", linewidth=1.5, label="이론: |f − fs·round(f/fs)|")
    ax.plot(d["f_in"] / 1000, d["f_measured"] / 1000, color=BLUE, marker="o", markersize=8, linestyle="none",
            label=f"측정 (FFT 봉우리), 최대 오차 {np.max(np.abs(d['err_hz'])):.0e} Hz")
    ax.set_xlabel("넣은 주파수 f [kHz]")
    ax.set_ylabel("나타난 주파수 [kHz]")
    ax.set_title("E3. fs = 16 kHz 에서 접히는 위치: 예측 = 측정", loc="left", fontsize=12)
    ax.legend(fontsize=9, loc="upper left", ncol=2)
    save(fig, "e3_alias_tones.png")

    c = {row["method"]: row["psnr"] for row in load("e3_alias_image.csv")}
    fig, axs = plt.subplots(1, 3, figsize=(10.5, 2.9), gridspec_kw=dict(width_ratios=[1.5, 1, 1]))
    axs[0].imshow(bmp("e3_alias_spectrogram.bmp"), aspect="auto", extent=[0, 10.24, 0, 8])
    axs[0].set_title("8.5~14.85 kHz에 넣은 그림의 스펙트로그램", fontsize=10)
    axs[0].set_xlabel("시간 [s]"); axs[0].set_ylabel("주파수 [kHz]"); axs[0].grid(False)
    axs[1].imshow(bmp("e3_decoded_predicted.bmp")); axs[1].axis("off")
    axs[1].set_title("접힌 위치를 예측해 읽음\n→ PSNR 오차 0" if c["predicted_alias"] >= 99 else
                     f"예측 위치로 읽음 {c['predicted_alias']:.1f} dB", fontsize=10)
    axs[2].imshow(bmp("e3_decoded_ignore_flip.bmp")); axs[2].axis("off")
    axs[2].set_title(f"뒤집힘 무시하고 읽음\n→ PSNR {c['ignore_flip']:.1f} dB", fontsize=10)
    save(fig, "e3_alias_image.png")


# ---------------------------------------------------------------- E4
def plot_e4():
    d = load("e4_hidden.csv")
    fig, ax = plt.subplots(figsize=(6.8, 4.0))
    for key, color, mk, label in [("psnr_hann", BLUE, "o", "Hann 창"),
                                  ("psnr_rect", ORANGE, "s", "사각 창"),
                                  ("psnr_hann_noise", AQUA, "^", "Hann 창 + 녹음 잡음(−60 dBFS)")]:
        ax.plot(d["level_db"], capped(d[key])[0], color=color, marker=mk, markersize=6, label=label)
    ax.axhline(CAP, color=GRAY, linestyle=":", linewidth=1)
    ax.text(-11, CAP - 4.5, "위쪽 끝(70 dB) = 오차 0", color="#444444", fontsize=9)
    ax.axhline(30, color=GRAY, linestyle="--", linewidth=0.8)
    ax.text(-52, 26.5, "30 dB 기준선", color="#555555", fontsize=8.5)
    ax.set_xlabel("숨긴 그림 신호 세기 (음악 RMS 대비) [dB]")
    ax.set_ylabel("복원 PSNR [dB]")
    ax.set_ylim(0, CAP + 3)
    ax.invert_xaxis()
    ax.set_title("E4. 음악 속 숨김: 창 함수가 결과를 가른다", loc="left", fontsize=12)
    ax.legend(fontsize=9, loc="lower left")
    save(fig, "e4_hidden_psnr.png")

    fig = plt.figure(figsize=(10.5, 4.2))
    gs = fig.add_gridspec(2, 4, height_ratios=[1.25, 1])
    ax = fig.add_subplot(gs[0, :])
    ax.imshow(bmp("e4_hidden_spectrogram_-30dB.bmp"), aspect="auto", extent=[0, 10.5, 0, 20])
    ax.set_title("배경 음악 + 숨긴 그림(−30 dB)의 스펙트로그램: 15 kHz 위에 글자가 보인다", fontsize=10)
    ax.set_xlabel("시간 [s]"); ax.set_ylabel("kHz"); ax.grid(False)
    psn = dict(zip(d["level_db"], d["psnr_hann"]))
    psr = dict(zip(d["level_db"], d["psnr_rect"]))
    items = [("e4_decoded_-30dB.bmp", f"Hann, −30 dB: {'오차 0' if psn[-30] >= 99 else f'{psn[-30]:.1f} dB'}"),
             ("e4_decoded_-50dB.bmp", f"Hann, −50 dB: {psn[-50]:.1f} dB"),
             ("e4_decoded_-50dB_rect.bmp", f"사각 창, −50 dB: {psr[-50]:.1f} dB"),
             ("e4_decoded_-70dB.bmp", f"Hann, −70 dB: {psn[-70]:.1f} dB")]
    for i, (f, t) in enumerate(items):
        a = fig.add_subplot(gs[1, i]); a.imshow(bmp(f)); a.set_title(t, fontsize=9.5); a.axis("off")
    save(fig, "e4_hidden_overview.png")


# ---------------------------------------------------------------- E5
def plot_e5():
    d = load("e5_fade.csv")
    fig, axs = plt.subplots(1, 2, figsize=(8.6, 3.4))
    axs[0].plot(d["fade"], d["oob_db"], color=BLUE, marker="o", markersize=6)
    axs[0].set_xlabel("크로스페이드 길이 (열 길이 대비)")
    axs[0].set_ylabel("8 kHz 이상 에너지 비율 [dB]")
    axs[0].set_title("클릭 성분: 페이드로 약 18 dB 감소", loc="left", fontsize=11)
    axs[1].plot(d["fade"], capped(d["psnr_rect"])[0], color=ORANGE, marker="s", markersize=6)
    axs[1].set_xlabel("크로스페이드 길이 (열 길이 대비)")
    axs[1].set_ylabel("복원 PSNR [dB]")
    axs[1].set_ylim(0, CAP + 3)
    axs[1].set_title("대신 복원 화질은 하락", loc="left", fontsize=11)
    save(fig, "e5_fade_tradeoff.png")

    fig, axs = plt.subplots(1, 2, figsize=(10, 2.8))
    for ax, f, t in [(axs[0], "e5_spectrogram_fade0.00.bmp", "페이드 없음: 열 경계마다 세로 줄무늬(클릭)"),
                     (axs[1], "e5_spectrogram_fade0.20.bmp", "페이드 0.2: 줄무늬가 사라짐")]:
        ax.imshow(bmp(f), aspect="auto", extent=[0, 10.24, 0, 11.025])
        ax.set_title(t, fontsize=10); ax.set_xlabel("시간 [s]"); ax.set_ylabel("kHz"); ax.grid(False)
    save(fig, "e5_spectrogram_compare.png")


# ---------------------------------------------------------------- E6
def plot_e6():
    info = {row["image"]: row for row in load("e6_photos_info.csv")}
    n = load("e6_photos_noise.csv")
    rng = np.random.default_rng(1)

    def theory(img, sigma, gain, nsamp):
        s = 255.0 * sigma * np.sqrt(3.0 / nsamp) / gain           # Hann 창의 화소 단위 잡음 표준편차
        i = img + rng.normal(0, s, img.size)
        q = rng.normal(0, s, img.size)
        est = np.clip(np.round(np.sqrt(i * i + q * q)), 0, 255)
        return 10 * np.log10(255 ** 2 / np.mean((est - img) ** 2))

    fig, ax = plt.subplots(figsize=(6.8, 4.0))
    sig = n["sigma"]
    for key, color, mk, label, fname in [("khu_test", BLUE, "o", "글자 이미지", "khu_test.bmp"),
                                         ("landscape", ORANGE, "s", "풍경 사진", "landscape.bmp"),
                                         ("cat", AQUA, "^", "고양이 사진", "cat.bmp")]:
        img = bmp(fname, DATA)[:, :, 0].astype(float).ravel()
        th = [theory(img, s_, float(info[key]["gain"]), 1764) for s_ in sig]
        ax.plot(sig, th, color=color, linestyle="--", linewidth=1.1, alpha=0.8)
        black = np.mean(img < 8) * 100
        ax.plot(sig, n["psnr_" + key], color=color, marker=mk, markersize=6, linestyle="none",
                label=f"{label} (검은 화소 {black:.0f}%, 파고율 {float(info[key]['crest']):.1f})")
    ax.plot([], [], color=GRAY, linestyle="--", linewidth=1.1, label="이론 (라이스 분포 모델)")
    ax.set_xscale("log")
    ax.set_xlabel("더한 가우시안 잡음 표준편차 σ (WAV 최대값 = 1)")
    ax.set_ylabel("복원 PSNR [dB] (Hann 창)")
    ax.set_title("E6. 사진도 이론 곡선대로: 검은 화소가 적을수록 유리", loc="left", fontsize=12)
    ax.legend(fontsize=8.5, loc="upper right")
    save(fig, "e6_photos_noise.png")

    psn = {k: dict(zip(sig, n["psnr_" + k])) for k in ["landscape", "cat"]}
    fig = plt.figure(figsize=(11, 5.2))
    gs = fig.add_gridspec(2, 3, width_ratios=[1, 1.35, 1])
    for r, (key, label, aspect) in enumerate([("landscape", "풍경", 213 / 160), ("cat", "고양이", 120 / 160)]):
        a = fig.add_subplot(gs[r, 0]); a.imshow(bmp(key + ".bmp", DATA)); a.axis("off")
        a.set_title(f"직접 찍은 {label} 사진 → 흑백 BMP", fontsize=10)
        a = fig.add_subplot(gs[r, 1])
        dur = float(info[key]["duration_s"])
        a.imshow(bmp(f"e6_spectrogram_{key}.bmp"), aspect="auto", extent=[0, dur, 0, 9.5])
        a.set_title(f"WAV({dur:.1f}초)의 스펙트로그램", fontsize=10); a.set_xlabel("시간 [s]"); a.set_ylabel("kHz"); a.grid(False)
        a = fig.add_subplot(gs[r, 2]); a.imshow(bmp(f"e6_decoded_{key}_sigma0.05.bmp")); a.axis("off")
        a.set_title(f"강한 잡음(σ=0.05) 속 복원: {psn[key][0.05]:.1f} dB", fontsize=10)
    save(fig, "e6_photos.png")


# ---------------------------------------------------------------- 개요 그림
def plot_overview():
    fig, axs = plt.subplots(1, 3, figsize=(11, 2.9), gridspec_kw=dict(width_ratios=[1, 1.5, 1]))
    axs[0].imshow(bmp("khu_test.bmp", DATA)); axs[0].set_title("① 원본 BMP (256×128)", fontsize=10); axs[0].axis("off")
    axs[1].imshow(bmp("spectrogram_khu_test.bmp"), aspect="auto", extent=[0, 10.24, 0, 11.025])
    axs[1].set_title("② 만든 WAV의 스펙트로그램 (설정을 모르는 FFT 분석)", fontsize=10)
    axs[1].set_xlabel("시간 [s]"); axs[1].set_ylabel("kHz"); axs[1].grid(False)
    axs[2].imshow(bmp("decoded_khu_test.bmp")); axs[2].set_title("③ 디코더로 복원한 BMP (오차 0)", fontsize=10); axs[2].axis("off")
    save(fig, "overview_encode_decode.png")


if __name__ == "__main__":
    plot_overview()
    plot_e1()
    plot_e2()
    plot_e3()
    plot_e4()
    plot_e5()
    plot_e6()
