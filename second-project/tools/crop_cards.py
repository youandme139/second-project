from pathlib import Path
import shutil

import numpy as np
from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
CARDS = ROOT / "setpicture" / "cards"
BACKUP = CARDS / "full_original"

# 只有这三张保留“攻击牌”以外的最新规则：神圣攻击、迅捷攻击、穿刺攻击。
# 圆盾是装备牌，普通攻击保持原样。
LABEL_SIZES = {
    "card0.png": 38,
    "card2.png": 38,
    "card4.png": 25,
}


def find_font():
    for candidate in (
        r"C:\Windows\Fonts\STSONG.TTF",
        r"C:\Windows\Fonts\simsunb.ttf",
        r"C:\Windows\Fonts\simsun.ttc",
    ):
        path = Path(candidate)
        if path.exists():
            return str(path)
    raise FileNotFoundError("找不到中文字体（STSONG.TTF / simsunb.ttf / simsun.ttc）")


def replace_type_label(image, font_size):
    """把下方红色椭圆里的“攻击牌”改成“行动牌”。"""
    pixels = np.array(image.convert("RGBA"))
    height, width = pixels.shape[:2]

    # 下方标签区域中的白色文字
    region_top = int(height * 0.90)
    region = pixels[region_top:, :, :3]
    white = (
        (region[:, :, 0] > 160)
        & (region[:, :, 1] > 160)
        & (region[:, :, 2] > 160)
    )
    white[:, : int(width * 0.2)] = False
    white[:, int(width * 0.8):] = False
    ys, xs = np.where(white)
    if len(xs) == 0:
        raise RuntimeError("没有找到下方卡牌类型文字")

    x0, x1 = int(xs.min()), int(xs.max())
    y0, y1 = int(ys.min()) + region_top, int(ys.max()) + region_top
    x0, x1 = max(0, x0 - 5), min(width - 1, x1 + 5)
    y0, y1 = max(0, y0 - 5), min(height - 1, y1 + 5)

    # 用文字左右两侧的底色横向插值，覆盖旧文字，保留椭圆底色。
    for y in range(y0, y1 + 1):
        left = pixels[y, max(0, x0 - 3), :3].astype(float)
        right = pixels[y, min(width - 1, x1 + 3), :3].astype(float)
        t = np.linspace(0.0, 1.0, x1 - x0 + 1)[:, None]
        pixels[y, x0:x1 + 1, :3] = np.clip(
            left * (1.0 - t) + right * t, 0, 255
        ).astype(np.uint8)

    image = Image.fromarray(pixels, "RGBA")
    draw = ImageDraw.Draw(image)
    font = ImageFont.truetype(find_font(), font_size)
    text = "行动牌"
    box = draw.textbbox((0, 0), text, font=font, stroke_width=2)
    text_width = box[2] - box[0]
    text_height = box[3] - box[1]
    center_x = (x0 + x1) / 2
    center_y = (y0 + y1) / 2
    draw.text(
        (
            center_x - text_width / 2 - box[0],
            center_y - text_height / 2 - box[1],
        ),
        text,
        font=font,
        fill=(245, 243, 236, 255),
        stroke_width=2,
        stroke_fill=(36, 24, 24, 255),
    )
    return image


def main():
    BACKUP.mkdir(parents=True, exist_ok=True)

    for name in ("card0.png", "card1.png", "card2.png", "card3.png", "card4.png"):
        target = CARDS / name
        original = BACKUP / name

        if not original.exists():
            shutil.copy2(target, original)

        image = Image.open(original).convert("RGBA")
        bbox = image.getbbox()
        if bbox is None:
            raise RuntimeError(f"{name}: no opaque pixels found")

        cropped = image.crop(bbox)
        if name in LABEL_SIZES:
            cropped = replace_type_label(cropped, LABEL_SIZES[name])
        cropped.save(target)
        print(f"{name}: {image.size} -> {cropped.size}, bbox={bbox}")


if __name__ == "__main__":
    main()
