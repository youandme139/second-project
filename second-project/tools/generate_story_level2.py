from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_story_level1 import (
    ROOT, STORY, STAGES, FONT_TITLE, FONT_BODY, GOLD, GOLD_DIM, CREAM, MUTED,
    W, H, font, make_gradient, star_layer, dim_sprite, text_wrap, make_mingyu,
)


def field_background():
    img = make_gradient((7, 17, 24), (21, 45, 37))
    img.alpha_composite(star_layer(27))
    d = ImageDraw.Draw(img)
    # moon
    d.ellipse((1430, 100, 1620, 290), fill=(225, 193, 122, 220))
    # distant tree line
    for x in range(-40, W, 95):
        d.polygon([(x, 565), (x + 40, 430), (x + 80, 565)], fill=(7, 21, 24, 255))
    # farm plots
    d.polygon([(0, 640), (W, 600), (W, H), (0, H)], fill=(22, 31, 25, 255))
    for i in range(10):
        y1 = 640 + i * 26
        y2 = 680 + i * 30
        d.line((0, y1, W, y2), fill=(50, 62, 40, 180), width=3)
    # ruined stalks
    for x in range(80, W, 110):
        base = 760 + (x % 120)
        d.line((x, base, x - 18, base - 90), fill=(97, 87, 47, 220), width=4)
        d.line((x, base, x + 25, base - 70), fill=(97, 87, 47, 220), width=4)
        d.ellipse((x + 17, base - 85, x + 38, base - 58), fill=(150, 120, 64, 230))
    # barn
    d.polygon([(1320, 640), (1450, 530), (1580, 640)], fill=(18, 21, 28, 255))
    d.rectangle((1345, 640, 1555, 790), fill=(25, 26, 30, 255))
    d.rectangle((1420, 690, 1485, 790), fill=(125, 91, 54, 255))
    return img


def village_background():
    img = make_gradient((26, 31, 47), (66, 48, 39))
    img.alpha_composite(star_layer(29, count=120, bottom=430))
    d = ImageDraw.Draw(img)
    # warm window glow
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((850, 250, 1320, 720), fill=(220, 150, 80, 46))
    glow = glow.filter(ImageFilter.GaussianBlur(50))
    img.alpha_composite(glow)
    # houses
    for x, w, h in [(900, 230, 250), (1140, 190, 200), (1400, 280, 280), (1700, 160, 220)]:
        d.rectangle((x, 700 - h, x + w, 780), fill=(22, 23, 30, 255))
        d.polygon([(x - 20, 700 - h), (x + w // 2, 700 - h - 95), (x + w + 20, 700 - h)], fill=(15, 18, 26, 255))
        d.rectangle((x + w // 2 - 25, 720, x + w // 2 + 25, 790), fill=(142, 99, 56, 255))
    # recruitment board
    d.rectangle((820, 545, 1040, 700), fill=(104, 73, 43, 255))
    d.rectangle((842, 570, 1018, 675), fill=(207, 191, 154, 255))
    d.text((866, 592), "招巡逻兵", font=font(FONT_TITLE, 30), fill=(65, 42, 29, 255))
    d.rectangle((920, 700, 940, 800), fill=(73, 52, 39, 255))
    # street lanterns
    for x in (760, 1230):
        d.line((x, 500, x, 590), fill=(91, 66, 44, 255), width=4)
        d.ellipse((x - 22, 570, x + 22, 640), fill=(225, 176, 90, 255))
    # ground
    d.rectangle((0, 780, W, H), fill=(30, 29, 27, 255))
    return img


def make_guard():
    return Image.open(STAGES / "enemy1.png").convert("RGBA")


def draw_page(bg, mingyu, guard, speaker, text, active, page_no, total):
    img = bg.copy()
    m = mingyu.copy()
    g = guard.copy()
    if active != "mingyu":
        m = dim_sprite(m)
    if active != "guard":
        g = dim_sprite(g)

    mh = 700
    mw = int(m.width * mh / m.height)
    m = m.resize((mw, mh), Image.LANCZOS)
    gh = 680
    gw = int(g.width * gh / g.height)
    g = g.resize((gw, gh), Image.LANCZOS)

    img.alpha_composite(m, (125, 110))
    img.alpha_composite(g, (1190, 90))

    d = ImageDraw.Draw(img)
    d.text((80, 48), "第二关 · 巡逻守卫", font=font(FONT_TITLE, 30), fill=GOLD, stroke_width=1)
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
    guard = make_guard()
    guard.save(STORY / "guard.png")
    mingyu.save(STORY / "mingyu.png")

    field = field_background()
    village = village_background()
    field.save(STORY / "bg_field.png")
    village.save(STORY / "bg_village.png")

    pages = [
        ("旁白", "他原来只是一个\n安稳过日子的农民。", "field", None),
        ("旁白", "村子里出现了怪物，\n把他的庄稼全吃了。", "field", None),
        ("巡逻兵", "收入断了，\n我不得不去村子里谋生。", "village", "guard"),
        ("旁白", "正好，村里在招巡逻兵。", "village", None),
        ("巡逻兵", "可巡逻兵要正面迎战怪物……\n太危险了。\n我不值得为此白白丧命。", "village", "guard"),
        ("旁白", "直到他看见，\n很多和他一样的人，\n庄稼也被怪物吃了。", "field", None),
        ("巡逻兵", "他们也都活不下去了……", "field", "guard"),
        ("旁白", "他怒不可遏。\n他动摇了。", "field", None),
    ]
    for i, (speaker, text, bg_name, active) in enumerate(pages, start=1):
        bg = field if bg_name == "field" else village
        page = draw_page(bg, mingyu, guard, speaker, text, active, i, len(pages))
        page.save(STORY / f"story1_{i}.png")

    print(f"generated {len(pages)} story pages for level 2")


if __name__ == "__main__":
    build()
