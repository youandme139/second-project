from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_story_level1 import (
    STORY, STAGES, FONT_TITLE, FONT_BODY, GOLD, GOLD_DIM, CREAM, MUTED,
    W, H, font, make_gradient, star_layer, dim_sprite, text_wrap, make_mingyu,
)


def graveyard_background():
    img = make_gradient((10, 14, 22), (28, 33, 42))
    img.alpha_composite(star_layer(43, count=140))
    d = ImageDraw.Draw(img)
    # fog glow
    fog = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(fog)
    fd.ellipse((400, 470, 1500, 980), fill=(150, 165, 172, 36))
    fog = fog.filter(ImageFilter.GaussianBlur(80))
    img.alpha_composite(fog)
    # dead trees
    for x in (80, 760, 1000, 1740):
        d.rectangle((x, 200, x + 30, H), fill=(7, 11, 15, 255))
        d.line((x + 15, 420, x - 150, 280), fill=(7, 11, 15, 255), width=17)
        d.line((x + 15, 500, x + 180, 350), fill=(7, 11, 15, 255), width=14)
    # tombstones
    for x, y, w, h in [(180, 700, 100, 150), (500, 680, 130, 190), (1250, 700, 110, 160), (1530, 670, 150, 210)]:
        d.rounded_rectangle((x, y - h, x + w, y), radius=30, fill=(35, 40, 48, 255), outline=(90, 99, 103, 255), width=3)
        d.line((x + w // 2, y - h + 35, x + w // 2, y - 45), fill=(75, 83, 88, 255), width=8)
        d.line((x + w // 2 - 30, y - h + 70, x + w // 2 + 30, y - h + 70), fill=(75, 83, 88, 255), width=8)
    # ground
    d.rectangle((0, 770, W, H), fill=(17, 20, 26, 255))
    d.line((0, 770, W, 770), fill=(45, 49, 52, 255), width=2)
    return img


def lone_grave_background():
    img = make_gradient((13, 12, 22), (45, 36, 43))
    img.alpha_composite(star_layer(47, count=100, bottom=430))
    d = ImageDraw.Draw(img)
    # moonlight
    d.ellipse((1450, 100, 1660, 310), fill=(223, 191, 120, 220))
    # dead tree
    d.rectangle((260, 240, 295, H), fill=(8, 9, 14, 255))
    d.line((280, 420, 100, 280), fill=(8, 9, 14, 255), width=17)
    d.line((280, 510, 450, 350), fill=(8, 9, 14, 255), width=14)
    # single grave and candle
    d.rounded_rectangle((1020, 420, 1360, 800), radius=60, fill=(33, 37, 43, 255), outline=(86, 93, 96, 255), width=4)
    d.line((1190, 500, 1190, 700), fill=(76, 82, 86, 255), width=12)
    d.line((1125, 560, 1255, 560), fill=(76, 82, 86, 255), width=12)
    d.ellipse((880, 730, 960, 780), fill=(221, 170, 89, 255))
    d.rectangle((900, 650, 940, 750), fill=(104, 84, 64, 255))
    d.rectangle((0, 780, W, H), fill=(20, 19, 25, 255))
    return img


def make_ghost():
    return Image.open(STAGES / "enemy4.png").convert("RGBA")


def draw_page(bg, left_img, right_img, speaker, text, active, title, page_no, total):
    img = bg.copy()
    if left_img is not None:
        left = left_img.copy()
        if active != "left":
            left = dim_sprite(left)
        lh = 720
        lw = int(left.width * lh / left.height)
        left = left.resize((lw, lh), Image.LANCZOS)
        img.alpha_composite(left, (110, 65))
    if right_img is not None:
        right = right_img.copy()
        if active != "right":
            right = dim_sprite(right)
        rh = 720
        rw = int(right.width * rh / right.height)
        right = right.resize((rw, rh), Image.LANCZOS)
        img.alpha_composite(right, (1160, 65))

    d = ImageDraw.Draw(img)
    d.text((80, 48), title, font=font(FONT_TITLE, 30), fill=GOLD, stroke_width=1)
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
    ghost = make_ghost()
    ghost.save(STORY / "ghost.png")

    graveyard = graveyard_background()
    lone_grave = lone_grave_background()
    graveyard.save(STORY / "bg_graveyard.png")
    lone_grave.save(STORY / "bg_grave.png")

    intro = [
        ("旁白", "阴森墓场。\n墓场鬼魂守在墓地中央。", None),
        ("墓场鬼魂", "我正要去找你，你却自己送上门来了。\n你和你母亲都是我祭祀的灵魂盛宴。", "right"),
        ("明羽", "原来是你抓走了我的妈妈，\n快把我的妈妈还给我。", "left"),
        ("墓场鬼魂", "母亲，你很快就能复活了，\n母亲俺想你了。", "right"),
        ("明羽", "用别人的母亲来复活自己的母亲，\n就算你的母亲复活了，\n她也不会答应的。", "left"),
        ("旁白", "明羽亮出了剑，\n前去拯救自己的母亲。", None),
    ]
    for i, (speaker, text, active) in enumerate(intro, start=1):
        page = draw_page(graveyard, mingyu, ghost, speaker, text, active, "第五关 · 阴森墓场", i, len(intro))
        page.save(STORY / f"story8_{i}.png")

    ending = [
        ("旁白", "因为长相怪异，\n他时常被村里的人嫌弃和欺负。", None),
        ("旁白", "只有母亲对他好。", None),
        ("旁白", "母亲教他写字，护他成长，\n天天把他带在身边，\n防止他被人欺负。", None),
        ("旁白", "母子二人相依为命。\n后来，母亲病逝，\n他独自安葬了母亲。", None),
        ("旁白", "他四处流浪，\n不知从哪里听说，\n可以用他人的灵魂来复活自己的母亲。", None),
        ("旁白", "为此他拼命地收集灵魂，\n草菅人命。\n他跪在母亲的墓前……", None),
        ("墓场鬼魂", "母亲，俺好想你。\n你不在，他们都欺负我，没人爱我。", "left"),
        ("墓场鬼魂", "我要把他们都杀光，\n用他们的灵魂来复活你。", "left"),
        ("旁白", "他没想到的是，\n明羽的勇气和毅力何其强大。\n他失败了。", None),
        ("墓场鬼魂", "母亲……我来陪你了。", "left"),
    ]
    for i, (speaker, text, active) in enumerate(ending, start=1):
        page = draw_page(lone_grave, ghost, None, speaker, text, active, "第五关 · 尾声", i, len(ending))
        page.save(STORY / f"story8_end_{i}.png")

    print(f"generated {len(intro)} intro pages and {len(ending)} ending pages for level 5")


if __name__ == "__main__":
    build()
