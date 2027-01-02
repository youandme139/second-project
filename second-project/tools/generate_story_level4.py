from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_story_level1 import (
    STORY, STAGES, FONT_TITLE, FONT_BODY, GOLD, GOLD_DIM, CREAM, MUTED,
    W, H, font, make_gradient, star_layer, dim_sprite, text_wrap, make_mingyu,
)


def thorns_background():
    img = make_gradient((18, 12, 24), (43, 27, 37))
    img.alpha_composite(star_layer(37, count=130))
    d = ImageDraw.Draw(img)
    # moon
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((1220, 90, 1660, 530), fill=(213, 175, 93, 34))
    glow = glow.filter(ImageFilter.GaussianBlur(55))
    img.alpha_composite(glow)
    d.ellipse((1380, 120, 1610, 350), fill=(226, 193, 121, 220))
    # dead trees and thorn vines
    for x, h in [(80, 620), (520, 700), (1000, 660), (1690, 720)]:
        d.rectangle((x, 260, x + 28, H), fill=(12, 13, 19, 255))
        d.line((x + 14, 420, x - 150, 300), fill=(15, 13, 19, 255), width=16)
        d.line((x + 14, 500, x + 190, 360), fill=(15, 13, 19, 255), width=14)
    for x1, y1, x2, y2 in [(100, 700, 450, 780), (900, 750, 1300, 700), (1350, 800, 1750, 720), (300, 820, 800, 760)]:
        d.line((x1, y1, x2, y2), fill=(75, 35, 44, 255), width=8)
        for t in range(0, 101, 12):
            x = x1 + (x2 - x1) * t // 100
            y = y1 + (y2 - y1) * t // 100
            d.line((x, y, x + 22, y - 28), fill=(93, 43, 51, 255), width=3)
    d.rectangle((0, 790, W, H), fill=(25, 21, 24, 255))
    # old keep silhouette
    d.polygon([(760, 640), (860, 420), (960, 640)], fill=(14, 12, 20, 255))
    d.rectangle((800, 640, 930, 790), fill=(17, 14, 21, 255))
    return img


def cottage_background():
    img = make_gradient((19, 17, 31), (68, 42, 41))
    img.alpha_composite(star_layer(41, count=120, bottom=430))
    d = ImageDraw.Draw(img)
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((1040, 270, 1610, 840), fill=(212, 144, 78, 46))
    glow = glow.filter(ImageFilter.GaussianBlur(65))
    img.alpha_composite(glow)
    # cottage
    d.rectangle((1080, 520, 1520, 800), fill=(26, 23, 29, 255))
    d.polygon([(1030, 520), (1300, 350), (1570, 520)], fill=(16, 14, 21, 255))
    d.rectangle((1180, 620, 1280, 740), fill=(231, 178, 88, 255))
    d.rectangle((1315, 620, 1465, 800), fill=(81, 55, 42, 255))
    # thorns and fence
    for x in (80, 450, 820, 1700):
        d.rectangle((x, 400, x + 25, H), fill=(14, 13, 18, 255))
        d.line((x + 12, 520, x - 120, 390), fill=(14, 13, 18, 255), width=13)
    for x in range(0, 1000, 110):
        d.line((x, 760, x + 25, 700), fill=(47, 38, 33, 255), width=7)
    d.line((0, 760, 1000, 760), fill=(53, 40, 34, 255), width=7)
    d.rectangle((0, 800, W, H), fill=(27, 25, 26, 255))
    return img


def make_wife():
    S = 2
    img = Image.new("RGBA", (900 * S, 1600 * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    def sc(values):
        if values and isinstance(values[0], tuple):
            return [(x * S, y * S) for x, y in values]
        return tuple(v * S for v in values)

    hair = (48, 37, 63, 255)
    hair_light = (90, 69, 105, 255)
    skin = (247, 220, 194, 255)
    dress = (233, 226, 210, 255)
    dress_shadow = (196, 187, 170, 255)
    gold = (213, 178, 108, 255)
    eye = (85, 110, 127, 255)

    # hair back
    d.ellipse(sc((220, 200, 680, 1150)), fill=hair)
    # dress
    d.polygon(sc([(300, 730), (600, 730), (700, 1250), (200, 1250)]), fill=dress)
    d.polygon(sc([(200, 1250), (700, 1250), (760, 1360), (140, 1360)]), fill=dress_shadow)
    d.line(sc([(300, 730), (200, 1250)]), fill=gold, width=4 * S)
    d.line(sc([(600, 730), (700, 1250)]), fill=gold, width=4 * S)
    d.rectangle(sc((320, 920, 580, 960)), fill=(99, 81, 74, 255))
    # arms
    d.line(sc([(300, 800), (200, 980)]), fill=skin, width=36 * S)
    d.line(sc([(600, 800), (700, 980)]), fill=skin, width=36 * S)
    d.ellipse(sc((160, 950, 240, 1030)), fill=skin)
    d.ellipse(sc((660, 950, 740, 1030)), fill=skin)
    # neck and head
    d.rectangle(sc((420, 640, 480, 760)), fill=(235, 207, 180, 255))
    d.ellipse(sc((250, 160, 650, 650)), fill=skin)
    # hair cap
    d.ellipse(sc((230, 130, 670, 470)), fill=hair)
    d.polygon(sc([(240, 350), (330, 250), (400, 390), (455, 285), (515, 390), (585, 265), (655, 350), (620, 190), (280, 190)]),
              fill=hair)
    d.polygon(sc([(220, 360), (260, 300), (300, 520), (240, 610)]), fill=hair_light)
    d.polygon(sc([(660, 360), (640, 300), (600, 520), (660, 610)]), fill=hair_light)
    # closed eyes; the face stays still, like a memory
    d.arc(sc((325, 380, 405, 440)), 200, 340, fill=hair, width=4 * S)
    d.arc(sc((495, 380, 575, 440)), 200, 340, fill=hair, width=4 * S)
    # hair highlights
    d.line(sc([(300, 280), (380, 240)]), fill=(119, 90, 132, 255), width=5 * S)
    d.line(sc([(520, 245), (610, 300)]), fill=(119, 90, 132, 255), width=5 * S)
    img = img.resize((450, 800), Image.LANCZOS)
    return img


def make_knight():
    return Image.open(STAGES / "enemy3.png").convert("RGBA")


def text_box(d, speaker, text):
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


def draw_page(bg, left_img, right_img, speaker, text, active, title, page_no, total):
    img = bg.copy()
    if left_img is not None:
        left = left_img.copy()
        if active != "left":
            left = dim_sprite(left)
        lh = 700
        lw = int(left.width * lh / left.height)
        left = left.resize((lw, lh), Image.LANCZOS)
        img.alpha_composite(left, (125, 110))
    if right_img is not None:
        right = right_img.copy()
        if active != "right":
            right = dim_sprite(right)
        rh = 680
        rw = int(right.width * rh / right.height)
        right = right.resize((rw, rh), Image.LANCZOS)
        img.alpha_composite(right, (1190, 90))

    d = ImageDraw.Draw(img)
    d.text((80, 48), title, font=font(FONT_TITLE, 30), fill=GOLD, stroke_width=1)
    d.text((1570, 56), f"{page_no} / {total}", font=font(FONT_BODY, 22), fill=GOLD_DIM)
    text_box(d, speaker, text)
    return img


def build():
    STORY.mkdir(parents=True, exist_ok=True)
    mingyu = make_mingyu()
    knight = make_knight()
    knight.save(STORY / "knight.png")

    thorns = thorns_background()
    cottage = cottage_background()
    thorns.save(STORY / "bg_thorns.png")
    cottage.save(STORY / "bg_cottage.png")

    intro = [
        ("旁白", "荆棘之地。\n荆棘骑士守在领地中央。", None),
        ("荆棘骑士", "我的爱人，是你吗？\n你回来了吗，亲爱的？", "right"),
        ("旁白", "骑士仔细打量眼前的女孩。", None),
        ("明羽", "我才不是你的爱人。\n我来找我的妈妈，她失踪了。", "left"),
        ("荆棘骑士", "哦，可怜的女孩。\n但愿你能找到你的妈妈，你走吧。", "right"),
        ("旁白", "明羽小心翼翼地向骑士的领地外走去。", None),
        ("旁白", "可骑士却趴在地上，\n悲痛地哭泣。", None),
        ("旁白", "下一秒，骑士变得面目狰狞，\n亮出了刺剑。", None),
        ("旁白", "小心！", None),
    ]
    for i, (speaker, text, active) in enumerate(intro, start=1):
        page = draw_page(thorns, mingyu, knight, speaker, text, active, "第四关 · 荆棘之地", i, len(intro))
        page.save(STORY / f"story5_{i}.png")

    ending = [
        ("旁白", "在一片荆棘之地中，\n骑士和他的妻子幸福地相爱着。", None),
        ("旁白", "他俩远离喧嚣的闹市，\n只想在自己的小屋里，\n平静地过完一生。", None),
        ("旁白", "他俩谁都离不开谁，\n谁都深爱着谁。", None),
        ("旁白", "这一天月黑风高，\n几个强盗闯进了他的小屋。", None),
        ("旁白", "他为了保护妻子，\n杀死了强盗，\n却也不幸丧命。", None),
        ("旁白", "他的妻子在他死后悲痛欲绝，\n也上吊自杀了。", None),
        ("旁白", "他的怨念散发恐怖的气，\n最终汇聚成他现在的模样。", None),
        ("旁白", "他无法接受爱人的死亡，\n精神错乱了。", None),
    ]
    for i, (speaker, text, active) in enumerate(ending, start=1):
        page = draw_page(cottage, None, knight, speaker, text, active, "第四关 · 尾声", i, len(ending))
        page.save(STORY / f"story5_end_{i}.png")

    print(f"generated {len(intro)} intro pages and {len(ending)} ending pages for level 4")


if __name__ == "__main__":
    build()
