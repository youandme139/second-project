from pathlib import Path
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont


ROOT = Path(__file__).resolve().parents[1]
STORY = ROOT / "setpicture" / "story"
STAGES = ROOT / "setpicture" / "stages"
ENEMY = STAGES / "enemy0.png"

FONT_TITLE = r"C:\Windows\Fonts\STXINWEI.TTF"
FONT_BODY = r"C:\Windows\Fonts\STSONG.TTF"

W, H = 1800, 900
GOLD = (213, 178, 108)
GOLD_DIM = (153, 128, 82)
CREAM = (234, 229, 214)
MUTED = (161, 173, 171)
DARK = (10, 24, 32)


def font(path, size):
    return ImageFont.truetype(path, size)


def make_gradient(top, bottom, width=W, height=H):
    arr = np.linspace(0, 1, height, dtype=np.float32)[:, None, None]
    t = np.array(top, dtype=np.float32)[None, None, :]
    b = np.array(bottom, dtype=np.float32)[None, None, :]
    img = t * (1 - arr) + b * arr
    img = np.repeat(img, width, axis=1)
    return Image.fromarray(img.astype(np.uint8), "RGB").convert("RGBA")


def star_layer(seed, count=180, top=0, bottom=H):
    rng = random.Random(seed)
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for _ in range(count):
        x = rng.randint(0, W - 1)
        y = rng.randint(top, bottom)
        r = rng.choice([1, 1, 1, 2])
        d.ellipse((x - r, y - r, x + r, y + r), fill=(238, 228, 194, rng.randint(50, 150)))
    return layer


def forest_background():
    img = make_gradient((5, 14, 22), (18, 43, 50))
    img.alpha_composite(star_layer(9))
    d = ImageDraw.Draw(img)
    # moon glow
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((1260, 90, 1680, 510), fill=(219, 179, 94, 36))
    glow = glow.filter(ImageFilter.GaussianBlur(55))
    img.alpha_composite(glow)
    d.ellipse((1370, 120, 1600, 350), fill=(226, 194, 123, 235))
    for cx, cy, r in [(1460, 210, 25), (1530, 270, 33), (1430, 295, 18)]:
        d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=(185, 148, 84, 95), width=3)
    # forest silhouettes
    for x in range(-40, W + 80, 85):
        h = 90 + (x // 85 % 4) * 38
        d.polygon([(x, H - 30), (x + 45, H - 30 - h), (x + 90, H - 30)], fill=(5, 17, 24, 255))
    # ground path
    d.polygon([(650, H), (1150, H), (1000, 710), (800, 710)], fill=(11, 27, 33, 180))
    return img


def yard_background():
    img = make_gradient((35, 42, 68), (103, 67, 55))
    img.alpha_composite(star_layer(17, count=120, top=0, bottom=430))
    # warm sunset glow
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((1180, 180, 1800, 800), fill=(223, 145, 83, 68))
    glow = glow.filter(ImageFilter.GaussianBlur(80))
    img.alpha_composite(glow)
    d = ImageDraw.Draw(img)
    # distant house
    d.polygon([(1420, 520), (1580, 420), (1740, 520)], fill=(17, 20, 30, 255))
    d.rectangle((1450, 520, 1720, 760), fill=(20, 24, 34, 255))
    d.rectangle((1530, 600, 1610, 690), fill=(226, 177, 91, 255))
    # tree and swing
    d.polygon([(250, 790), (330, 790), (310, 430), (270, 360)], fill=(26, 27, 30, 255))
    d.line((290, 430, 510, 300), fill=(35, 32, 30, 255), width=18)
    d.line((295, 450, 120, 340), fill=(35, 32, 30, 255), width=14)
    d.ellipse((410, 240, 680, 470), fill=(21, 26, 28, 255))
    d.ellipse((80, 280, 320, 460), fill=(21, 26, 28, 255))
    # swing ropes and seat
    d.line((510, 300, 570, 690), fill=(166, 132, 81, 255), width=5)
    d.line((580, 300, 640, 690), fill=(166, 132, 81, 255), width=5)
    d.rectangle((540, 655, 675, 680), fill=(142, 103, 62, 255))
    # grass and ground
    d.rectangle((0, 760, W, H), fill=(26, 31, 27, 255))
    for x in range(0, W, 35):
        d.line((x, 760, x + 25, 725), fill=(35, 43, 32, 255), width=2)
    return img


def dim_sprite(img, factor=0.24):
    r, g, b, a = img.split()
    r = r.point(lambda v: int(v * factor))
    g = g.point(lambda v: int(v * factor))
    b = b.point(lambda v: int(v * factor))
    return Image.merge("RGBA", (r, g, b, a))


def make_mingyu():
    return Image.open(STORY / "mingyu_rgba.png").convert("RGBA")


def make_carpenter():
    img = Image.open(ENEMY).convert("RGBA")
    return img


def text_wrap(draw, text, font_obj, max_width):
    lines = []
    for paragraph in text.split("\n"):
        line = ""
        for ch in paragraph:
            if line and draw.textlength(line + ch, font=font_obj) > max_width:
                lines.append(line)
                line = ch
            else:
                line += ch
        lines.append(line)
    return lines


def draw_story_page(bg, mingyu, carpenter, speaker, text, active, page_no, total):
    img = bg.copy()
    # characters
    mingyu_img = mingyu.copy()
    carpenter_img = carpenter.copy()
    if active != "mingyu":
        mingyu_img = dim_sprite(mingyu_img)
    if active != "carpenter":
        carpenter_img = dim_sprite(carpenter_img)

    mh = 700
    mw = int(mingyu_img.width * mh / mingyu_img.height)
    mingyu_img = mingyu_img.resize((mw, mh), Image.LANCZOS)
    ch = 680
    cw = int(carpenter_img.width * ch / carpenter_img.height)
    carpenter_img = carpenter_img.resize((cw, ch), Image.LANCZOS)

    img.alpha_composite(mingyu_img, (125, 110))
    img.alpha_composite(carpenter_img, (1210, 90))

    d = ImageDraw.Draw(img)
    # top title
    d.text((80, 48), "第一关 · 儿时秋千", font=font(FONT_TITLE, 30), fill=GOLD, stroke_width=1)
    d.text((1570, 56), f"{page_no} / {total}", font=font(FONT_BODY, 22), fill=GOLD_DIM)

    # one shared dialogue/narration box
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
    carpenter = make_carpenter()
    mingyu.save(STORY / "mingyu.png")
    carpenter.save(STORY / "carpenter.png")

    forest = forest_background()
    yard = yard_background()
    forest.save(STORY / "bg_forest.png")
    yard.save(STORY / "bg_yard.png")

    pages = [
        ("旁白", "作为明羽的好朋友，\n小木匠一直不明白，\n明羽做事为什么总是那么决绝。", "yard", None),
        ("旁白", "这一次，他要面对昔日的好友，\n也要面对藏在黑暗里的怪物，\n还有随时可能葬身的风险。", "forest", None),
        ("小木匠", "我真的很担心你的安危。\n你一定要现在就去吗？", "forest", "carpenter"),
        ("明羽", "妈妈还在等我。", "forest", "mingyu"),
        ("小木匠", "小时候，我们常在院子里荡秋千。\n我说过，我们会是一辈子的好朋友。", "yard", "carpenter"),
        ("旁白", "他还没有准备好说再见。\n所以这一次，他挡在了她面前。", "forest", None),
        ("小木匠", "我绝不会让明羽离开。", "forest", "carpenter"),
        ("明羽", "谁挡在我找妈妈的路上，\n谁就是我的敌人。", "forest", "mingyu"),
        ("旁白", "明羽抽出了剑。", "forest", None),
    ]

    for i, (speaker, text, background, active) in enumerate(pages, start=1):
        bg = yard if background == "yard" else forest
        page = draw_story_page(bg, mingyu, carpenter, speaker, text, active, i, len(pages))
        page.save(STORY / f"story0_{i}.png")

    # 页面表需要一个 PAGE_STORY 的静态背景；使用第一页即可。
    Image.open(STORY / "story0_1.png").save(STAGES / "story.png")
    print(f"generated {len(pages)} story pages")


if __name__ == "__main__":
    build()
