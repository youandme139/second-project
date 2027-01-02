from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_story_level1 import (
    STORY, STAGES, FONT_TITLE, FONT_BODY, GOLD, GOLD_DIM, CREAM, MUTED,
    W, H, font, make_gradient, star_layer, dim_sprite, text_wrap, make_mingyu,
)


def woods_background():
    img = make_gradient((10, 24, 25), (38, 42, 32))
    img.alpha_composite(star_layer(33, count=140))
    d = ImageDraw.Draw(img)
    # moon glow
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((1150, 80, 1590, 520), fill=(219, 180, 98, 36))
    glow = glow.filter(ImageFilter.GaussianBlur(55))
    img.alpha_composite(glow)
    d.ellipse((1330, 120, 1560, 350), fill=(225, 193, 122, 230))
    # tree trunks
    for x, h in [(30, 560), (750, 700), (990, 620), (1640, 720)]:
        d.rectangle((x, 180, x + 34, H), fill=(10, 23, 22, 255))
        d.polygon([(x - 120, 450), (x + 17, 190), (x + 154, 450)], fill=(8, 22, 21, 255))
        d.polygon([(x - 150, 600), (x + 17, 300), (x + 184, 600)], fill=(8, 22, 21, 255))
    # path
    d.polygon([(760, H), (1130, H), (1000, 650), (900, 650)], fill=(48, 43, 30, 255))
    # stumps and logs
    for x, y in [(220, 760), (600, 790), (1070, 780), (1430, 770)]:
        d.ellipse((x - 55, y - 30, x + 55, y + 30), fill=(77, 56, 35, 255), outline=(128, 93, 55, 255), width=3)
        d.rectangle((x - 55, y, x + 55, y + 35), fill=(65, 47, 32, 255))
    d.rectangle((160, 820, 460, 870), fill=(67, 47, 31, 255))
    d.ellipse((160, 840, 210, 890), fill=(89, 61, 38, 255))
    d.rectangle((0, 800, W, H), fill=(31, 35, 27, 255))
    return img


def make_lumberjack():
    return Image.open(STAGES / "enemy2.png").convert("RGBA")


def draw_page(bg, mingyu, lumberjack, speaker, text, active, page_no, total):
    img = bg.copy()
    m = mingyu.copy()
    l = lumberjack.copy()
    if active != "mingyu":
        m = dim_sprite(m)
    if active != "lumberjack":
        l = dim_sprite(l)

    mh = 700
    mw = int(m.width * mh / m.height)
    m = m.resize((mw, mh), Image.LANCZOS)
    lh = 650
    lw = int(l.width * lh / l.height)
    l = l.resize((lw, lh), Image.LANCZOS)

    img.alpha_composite(m, (125, 110))
    img.alpha_composite(l, (1190, 120))

    d = ImageDraw.Draw(img)
    d.text((80, 48), "第三关 · 林间小径", font=font(FONT_TITLE, 30), fill=GOLD, stroke_width=1)
    d.text((1570, 56), f"{page_no} / {total}", font=font(FONT_BODY, 22), fill=GOLD_DIM)

    box = (90, 650, 1710, 875)
    d.rounded_rectangle(box, radius=20, fill=(10, 24, 32, 238), outline=GOLD, width=3)
    label_color = MUTED if speaker == "旁白" else GOLD
    d.text((135, 673), speaker, font=font(FONT_TITLE, 28), fill=label_color)
    d.line((135, 714, 1668, 714), fill=(85, 76, 55, 180), width=1)

    text_font = font(FONT_BODY, 33)
    lines = text_wrap(d, text, text_font, 1450)
    y = 735
    for line in lines:
        d.text((135, y), line, font=text_font, fill=CREAM)
        y += 47
    d.text((1510, 828), "点击继续 →", font=font(FONT_BODY, 21), fill=GOLD_DIM)
    return img


def build():
    STORY.mkdir(parents=True, exist_ok=True)
    mingyu = make_mingyu()
    lumberjack = make_lumberjack()
    lumberjack.save(STORY / "lumberjack.png")

    woods = woods_background()
    woods.save(STORY / "bg_woods.png")

    pages = [
        ("旁白", "林间小径。\n伐木工拦在路中央。", None),
        ("伐木工", "这么晚了，你要去哪？", "lumberjack"),
        ("明羽", "我要去找我的妈妈，\n她失踪了。", "mingyu"),
        ("伐木工", "现在森林里有怪物，很危险，\n你不能一个人去。", "lumberjack"),
        ("旁白", "本打算退回去的明羽，\n一想到妈妈生死未卜……", None),
        ("旁白", "她毅然拔出了剑。", None),
    ]
    for i, (speaker, text, active) in enumerate(pages, start=1):
        page = draw_page(woods, mingyu, lumberjack, speaker, text, active, i, len(pages))
        page.save(STORY / f"story3_{i}.png")

    print(f"generated {len(pages)} story pages for level 3")


if __name__ == "__main__":
    build()
