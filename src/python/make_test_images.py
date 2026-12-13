# make_test_images.py — 실험용 테스트 이미지(BMP) 생성
# 출력: data/khu_test.bmp (256x128), data/banner.bmp (250x64)
# 직접 찍은 사진 변환: python make_test_images.py --photo 입력.jpg 출력.bmp 160
#   (세로 160픽셀 흑백 BMP로 줄임. BMP로 다시 저장하므로 촬영 위치 등 메타데이터는 남지 않음)
import os
import sys
from PIL import Image, ImageDraw, ImageFont, ImageOps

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


def photo(src, dst, height):
    img = ImageOps.exif_transpose(Image.open(src))           # 휴대폰 회전 정보 반영
    img = ImageOps.grayscale(img)
    w = round(img.width * height / img.height)
    img = img.resize((w, height), Image.LANCZOS)
    img = ImageOps.autocontrast(img, cutoff=0.5)              # 밝기 범위를 0~255로 넓힘
    img.convert("RGB").save(dst)
    print(f"{dst} 생성 ({w}x{height})")


if __name__ == "__main__":
    if len(sys.argv) >= 4 and sys.argv[1] == "--photo":
        photo(sys.argv[2], sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 160)
        sys.exit(0)
    khu_test()
    banner()
    print("data/khu_test.bmp, data/banner.bmp 생성")
