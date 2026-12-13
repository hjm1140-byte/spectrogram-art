# make_test_images.py — 실험용 테스트 이미지(BMP) 생성
# 출력: data/khu_test.bmp (256x128), data/banner.bmp (250x64)
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
FONT = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"


def font(size):
    try:
        return ImageFont.truetype(FONT, size, index=1)  # index 1 = KR
    except OSError:
        return ImageFont.load_default()


def khu_test():
    img = Image.new("L", (256, 128), 0)
    d = ImageDraw.Draw(img)
    d.text((10, -8), "KHU", fill=255, font=font(64))           # 큰 글자
    d.text((14, 72), "EE370 소프트웨어랩", fill=230, font=font(18))
    d.ellipse((168, 10, 238, 80), outline=255, width=5)        # 원
    d.ellipse((190, 32, 216, 58), fill=180)                     # 회색 원
    for x in range(256):                                        # 아래쪽 밝기 그라데이션 (선형성 확인)
        d.line((x, 104, x, 127), fill=int(x * 255 / 255))
    img.convert("RGB").save(os.path.join(ROOT, "data", "khu_test.bmp"))


def banner():
    img = Image.new("L", (250, 64), 0)
    d = ImageDraw.Draw(img)
    d.text((10, 4), "HIDDEN in MUSIC", fill=255, font=font(26))
    d.text((56, 38), "KHU EE370 · 2026", fill=200, font=font(16))
    img.convert("RGB").save(os.path.join(ROOT, "data", "banner.bmp"))


if __name__ == "__main__":
    khu_test()
    banner()
    print("data/khu_test.bmp, data/banner.bmp 생성")
