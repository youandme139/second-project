from pathlib import Path
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont


ROOT = Path(__file__).resolve().parents[1]
STAGES = ROOT / "setpicture" / "stages"
CARDS = ROOT / "setpicture" / "cards"
BACKUP = STAGES / "full_original_pages"
TEAM_AVATARS = ROOT / "setpicture" / "team_avatars"

FONT_TITLE = r"C:\Windows\Fonts\STXINWEI.TTF"
FONT_BODY = r"C:\Windows\Fonts\STSONG.TTF"
FONT_UI = r"C:\Windows\Fonts\STZHONGS.TTF"

GOLD = (213, 178, 108)
GOLD_DIM = (153, 128, 82)
CREAM = (234, 229, 214)
DARK = (16, 29, 38)
DARK2 = (23, 42, 50)
MUTED = (161, 173, 171)

WIDTH, HEIGHT = 1800, 900


def font(path, size):
    return ImageFont.truetype(path, size)


def make_background(seed=7, with_moon=True):
    rng = random.Random(seed)
    top = np.array([7, 17, 26], dtype=np.float32)
    bottom = np.array([20, 45, 52], dtype=np.float32)
    gradient = np.linspace(0, 1, HEIGHT, dtype=np.float32)[:, None, None]
    arr = top[None, None, :] * (1 - gradient) + bottom[None, None, :] * gradient
    arr = np.repeat(arr, WIDTH, axis=1)
    image = Image.fromarray(arr.astype(np.uint8), "RGB").convert("RGBA")

    # stars
    stars = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(stars)
    for _ in range(180):
        x = rng.randint(0, WIDTH - 1)
        y = rng.randint(0, HEIGHT - 1)
        r = rng.choice([1, 1, 1, 2])
        alpha = rng.randint(50, 150)
        draw.ellipse((x - r, y - r, x + r, y + r), fill=(236, 226, 191, alpha))
    image.alpha_composite(stars)

    if with_moon:
        glow = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
        gd = ImageDraw.Draw(glow)
        gd.ellipse((420, 260, 940, 780), fill=(230, 198, 120, 34))
        glow = glow.filter(ImageFilter.GaussianBlur(60))
        image.alpha_composite(glow)

        moon = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
        md = ImageDraw.Draw(moon)
        md.ellipse((500, 280, 880, 660), fill=(226, 194, 123, 235))
        for cx, cy, r in [(650, 400, 38), (730, 470, 55), (600, 520, 27), (760, 350, 20)]:
            md.ellipse((cx - r, cy - r, cx + r, cy + r), outline=(180, 145, 84, 110), width=4)
        image.alpha_composite(moon)

    # distant forest silhouettes
    silhouettes = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    sd = ImageDraw.Draw(silhouettes)
    for x in range(-40, WIDTH + 80, 90):
        h = rng.randint(90, 180)
        base = HEIGHT - 35
        sd.polygon([(x, base), (x + 45, base - h), (x + 90, base)], fill=(7, 17, 24, 255))
    image.alpha_composite(silhouettes)

    # vignette
    vignette = Image.new("L", (WIDTH, HEIGHT), 0)
    vd = ImageDraw.Draw(vignette)
    vd.ellipse((-300, -200, WIDTH + 300, HEIGHT + 200), fill=255)
    vignette = vignette.filter(ImageFilter.GaussianBlur(160))
    dark = Image.new("RGBA", (WIDTH, HEIGHT), (3, 8, 12, 255))
    image = Image.composite(image, dark, vignette)
    return image


def draw_text(draw, xy, text, font_path, size, fill, anchor="la", stroke=0, stroke_fill=(8, 12, 15), spacing=4):
    draw.text(
        xy,
        text,
        font=font(font_path, size),
        fill=fill,
        anchor=anchor,
        stroke_width=stroke,
        stroke_fill=stroke_fill,
        spacing=spacing,
    )


def draw_back_button(image):
    layer = Image.new("RGBA", image.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    d.rounded_rectangle((64, 32, 232, 88), radius=14, fill=(13, 26, 35, 235), outline=GOLD, width=2)
    d.text((150, 60), "← 返回", font=font(FONT_BODY, 26), fill=CREAM, anchor="mm")
    image.alpha_composite(layer)


def draw_button(image, box, text, start=False, subtext=None, size=32):
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    layer = Image.new("RGBA", image.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)

    if start:
        gradient = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        gd = ImageDraw.Draw(gradient)
        for y in range(h):
            t = y / max(1, h - 1)
            r = int(230 * (1 - t) + 157 * t)
            g = int(190 * (1 - t) + 117 * t)
            b = int(121 * (1 - t) + 66 * t)
            gd.line((0, y, w, y), fill=(r, g, b, 255))
        mask = Image.new("L", (w, h), 0)
        ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=18, fill=255)
        layer.paste(gradient, (x0, y0), mask)
        ImageDraw.Draw(layer).rounded_rectangle(box, radius=18, outline=(244, 218, 160, 255), width=2)
    else:
        d.rounded_rectangle(box, radius=16, fill=(14, 31, 40, 205), outline=GOLD_DIM, width=2)

    if start and subtext:
        draw_text(d, ((x0 + x1) // 2, y0 + 32), text, FONT_TITLE, 48, CREAM, "mm", stroke=1)
        draw_text(d, ((x0 + x1) // 2, y0 + 72), subtext, FONT_BODY, 24, (255, 245, 215), "mm")
    else:
        draw_text(d, ((x0 + x1) // 2, (y0 + y1) // 2), text, FONT_UI, size, CREAM, "mm")
    image.alpha_composite(layer)


def draw_background_page():
    image = make_background(seed=11, with_moon=False)
    return image


def make_blessing_page():
    image = draw_background_page()
    draw_back_button(image)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (100, 100), "森林精灵的祝福", FONT_TITLE, 62, GOLD, stroke=1)
    draw_text(draw, (655, 115), "· 三选一", FONT_TITLE, 46, GOLD, stroke=1)
    draw_text(draw, (102, 190), "古树睁开眼，三份馈赠只能拿走一份。", FONT_BODY, 27, (210, 204, 180))

    blessings = [
        ("命", "生命祝福", "最大生命 +5"),
        ("行", "行动祝福", "最大行动力 +1"),
        ("力", "力量祝福", "普通攻击伤害 +1"),
    ]
    positions = [140, 660, 1180]
    for x, (glyph, name, desc) in zip(positions, blessings):
        panel = (x, 250, x + 480, 770)
        d = ImageDraw.Draw(image)
        d.rounded_rectangle(panel, radius=22, fill=(17, 34, 43, 235), outline=GOLD, width=2)
        cx = x + 240
        d.ellipse((cx - 118, 340, cx + 118, 576), fill=(49, 34, 31, 255), outline=GOLD, width=3)
        d.text((cx, 447), glyph, font=font(FONT_TITLE, 158), fill=GOLD, anchor="mm", stroke_width=1)
        d.text((cx, 655), name, font=font(FONT_TITLE, 47), fill=CREAM, anchor="mm")
        d.text((cx, 712), desc, font=font(FONT_BODY, 30), fill=(220, 214, 193), anchor="mm")

    draw_text(draw, (900, 822), "选定后立即生效 · 已选祝福不可更换", FONT_BODY, 24, GOLD_DIM, "mm")
    image.save(STAGES / "blessing.png")


def make_smith_page():
    image = draw_background_page()
    draw_back_button(image)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (100, 100), "铁匠铺", FONT_TITLE, 78, GOLD, stroke=1)
    draw_text(draw, (102, 195), "选择一张牌，将它打磨得更加锋利。", FONT_BODY, 27, (210, 204, 180))

    # 当前游戏中的五种卡牌
    card_files = [
        ("card3.png", "普通攻击"),
        ("card4.png", "迅捷攻击"),
        ("card1.png", "圆盾"),
        ("card2.png", "神圣攻击"),
        ("card0.png", "穿刺攻击"),
    ]
    target_height = 470
    images = []
    for file_name, _ in card_files:
        card = Image.open(CARDS / file_name).convert("RGBA")
        s = target_height / card.height
        images.append(card.resize((int(card.width * s), target_height), Image.LANCZOS))
    gap = 22
    total_width = sum(im.width for im in images) + gap * (len(images) - 1)
    x = (WIDTH - total_width) // 2
    y = 275
    for card in images:
        # 柔和的投影
        shadow = Image.new("RGBA", (card.width + 40, card.height + 40), (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        sd.rounded_rectangle((10, 10, card.width + 30, card.height + 30), radius=10, fill=(0, 0, 0, 120))
        shadow = shadow.filter(ImageFilter.GaussianBlur(14))
        image.alpha_composite(shadow, (x - 20, y - 16))
        image.alpha_composite(card, (x, y))
        x += card.width + gap

    draw_text(draw, (900, 822), "选择一张牌进行升级 · 一次冒险中每张牌只能升级一次", FONT_BODY, 24, GOLD_DIM, "mm")
    image.save(STAGES / "smith.png")


def make_old_shop_page():
    image = make_background(seed=13, with_moon=False)
    draw_back_button(image)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (100, 100), "旧货摊", FONT_TITLE, 78, GOLD, stroke=1)
    draw_text(draw, (102, 195), "未预料到的商店，或许可以补充物资。", FONT_BODY, 27, (210, 204, 180))

    card_files = ["card3.png", "card1.png", "card2.png", "card4.png"]
    target_height = 430
    images = []
    for file_name in card_files:
        card = Image.open(CARDS / file_name).convert("RGBA")
        scale = target_height / card.height
        images.append(card.resize((int(card.width * scale), target_height), Image.LANCZOS))
    gap = 42
    total_width = sum(im.width for im in images) + gap * (len(images) - 1)
    x = (WIDTH - total_width) // 2
    y = 285
    for card in images:
        shadow = Image.new("RGBA", (card.width + 40, card.height + 40), (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        sd.rounded_rectangle((10, 10, card.width + 30, card.height + 30), radius=10, fill=(0, 0, 0, 120))
        shadow = shadow.filter(ImageFilter.GaussianBlur(14))
        image.alpha_composite(shadow, (x - 20, y - 16))
        image.alpha_composite(card, (x, y))
        x += card.width + gap

    draw_text(draw, (900, 822), "旧货摊 · 旧物未必无用", FONT_BODY, 24, GOLD_DIM, "mm")
    image.save(STAGES / "shop.png")


def make_tree_shop_page():
    image = make_background(seed=17, with_moon=False)
    draw_back_button(image)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (100, 100), "参天枯木", FONT_TITLE, 78, GOLD, stroke=1)
    draw_text(draw, (102, 195), "枯木里传来窸窸窣窣的说话声。", FONT_BODY, 27, (210, 204, 180))

    # 枯木与藏在树洞里的猫头
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((120, 300, 560, 740), fill=(218, 178, 92, 30))
    glow = glow.filter(ImageFilter.GaussianBlur(45))
    image.alpha_composite(glow)

    tree = ImageDraw.Draw(image)
    tree.polygon([(270, 805), (455, 805), (420, 560), (385, 430), (330, 330), (260, 430), (300, 560)],
                 fill=(13, 27, 33, 255), outline=(130, 108, 70, 255))
    tree.line((330, 330, 210, 250), fill=(80, 69, 48, 255), width=10)
    tree.line((385, 430, 500, 300), fill=(80, 69, 48, 255), width=10)
    tree.ellipse((270, 390, 430, 535), fill=(7, 16, 21, 255), outline=(155, 126, 76, 255), width=3)
    tree.polygon([(285, 420), (300, 365), (330, 405)], fill=(13, 27, 33, 255), outline=(155, 126, 76, 255))
    tree.polygon([(385, 420), (410, 365), (430, 410)], fill=(13, 27, 33, 255), outline=(155, 126, 76, 255))
    tree.ellipse((310, 448, 340, 470), fill=(242, 199, 82, 255))
    tree.ellipse((375, 448, 405, 470), fill=(242, 199, 82, 255))
    tree.line((340, 500, 375, 500), fill=(155, 126, 76, 255), width=2)

    card_files = ["card3.png", "card4.png", "card2.png"]
    target_height = 430
    images = []
    for file_name in card_files:
        card = Image.open(CARDS / file_name).convert("RGBA")
        scale = target_height / card.height
        images.append(card.resize((int(card.width * scale), target_height), Image.LANCZOS))
    gap = 40
    total_width = sum(im.width for im in images) + gap * (len(images) - 1)
    x = 610
    y = 285
    for card in images:
        shadow = Image.new("RGBA", (card.width + 40, card.height + 40), (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        sd.rounded_rectangle((10, 10, card.width + 30, card.height + 30), radius=10, fill=(0, 0, 0, 120))
        shadow = shadow.filter(ImageFilter.GaussianBlur(14))
        image.alpha_composite(shadow, (x - 20, y - 16))
        image.alpha_composite(card, (x, y))
        x += card.width + gap

    draw_text(draw, (900, 822), "枯木里的猫头说：挑一样带走吧", FONT_BODY, 24, GOLD_DIM, "mm")
    image.save(STAGES / "tree_shop.png")


def make_team_page():
    image = make_background(seed=31, with_moon=False)
    draw_back_button(image)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (100, 100), "团队介绍", FONT_TITLE, 78, GOLD, stroke=1)
    draw_text(draw, (102, 195), "明羽找妈妈 · 制作团队", FONT_BODY, 27, (210, 204, 180))

    members = [
        ("leader.jpg", "组长 马上就睡"),
        ("shanhu.jpg", "珊瑚海"),
        ("zjay.jpg", "zjay"),
        ("sanluo.jpg", "散落"),
        ("komodo.jpg", "科莫多俊汐"),
        ("xiaolu.jpg", "小炉lulu"),
        ("zaitao.jpg", "在逃水井盖子"),
    ]
    card_w, card_h = 330, 225
    gap = 28
    top_x = (WIDTH - (4 * card_w + 3 * gap)) // 2
    bottom_x = (WIDTH - (3 * card_w + 2 * gap)) // 2
    top_y, bottom_y = 260, 520

    for index, (avatar_file, name) in enumerate(members):
        if index < 4:
            x = top_x + index * (card_w + gap)
            y = top_y
        else:
            x = bottom_x + (index - 4) * (card_w + gap)
            y = bottom_y

        draw.rounded_rectangle((x, y, x + card_w, y + card_h), radius=20, fill=(15, 31, 40, 230),
                               outline=GOLD_DIM, width=2)
        cx = x + card_w // 2
        cy = y + 88
        size = 126
        avatar = Image.open(TEAM_AVATARS / avatar_file).convert("RGB")
        side = min(avatar.size)
        avatar = avatar.crop(((avatar.width - side) // 2, (avatar.height - side) // 2,
                              (avatar.width + side) // 2, (avatar.height + side) // 2))
        avatar = avatar.resize((size, size), Image.LANCZOS).convert("RGBA")
        mask = Image.new("L", (size, size), 0)
        ImageDraw.Draw(mask).ellipse((0, 0, size - 1, size - 1), fill=255)
        avatar.putalpha(mask)

        glow = Image.new("RGBA", (size + 40, size + 40), (0, 0, 0, 0))
        ImageDraw.Draw(glow).ellipse((20, 20, size + 20, size + 20), fill=(0, 0, 0, 130))
        glow = glow.filter(ImageFilter.GaussianBlur(12))
        image.alpha_composite(glow, (cx - size // 2 - 20, cy - size // 2 - 18))
        image.alpha_composite(avatar, (cx - size // 2, cy - size // 2))
        draw.ellipse((cx - size // 2 - 3, cy - size // 2 - 3, cx + size // 2 + 3, cy + size // 2 + 3),
                     outline=GOLD, width=3)
        draw_text(draw, (cx, y + 188), name, FONT_BODY, 29, CREAM, "mm")

    draw_text(draw, (900, 820), "感谢每一位成员，让这个夜晚有了故事", FONT_BODY, 24, GOLD_DIM, "mm")
    image.save(STAGES / "team.png")


def make_menu_page():
    image = make_background(seed=7, with_moon=False)

    # 从旧菜单中裁出主视觉，擦掉旧的“占位”标记
    old = Image.open(BACKUP / "current_menu.png").convert("RGB")
    hero = old.crop((250, 360, 940, 760)).convert("RGBA")
    bg = hero.getpixel((20, 100))[:3]
    ImageDraw.Draw(hero).rectangle((0, 0, 150, 72), fill=bg + (255,))
    hero = hero.resize((720, 417), Image.LANCZOS)
    mask = Image.new("L", hero.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, hero.width - 1, hero.height - 1), radius=24, fill=255)
    hero.putalpha(mask)

    # 标题和主视觉
    draw = ImageDraw.Draw(image)
    draw_text(draw, (80, 105), "明羽找妈妈", FONT_TITLE, 118, GOLD, stroke=2, stroke_fill=(35, 28, 18))
    draw_text(draw, (84, 260), "MINGYU'S SEARCH FOR MOM", FONT_BODY, 22, (141, 152, 152))
    draw_text(draw, (84, 310), "月圆之夜，妈妈不见了。", FONT_BODY, 29, (215, 209, 189))
    draw_text(draw, (84, 352), "带上妈妈的剑和盾，穿过森林去找她。", FONT_BODY, 29, (215, 209, 189))

    # 主视觉画框
    shadow = Image.new("RGBA", hero.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle((8, 8, hero.width - 8, hero.height - 8), radius=26, fill=(0, 0, 0, 130))
    shadow = shadow.filter(ImageFilter.GaussianBlur(18))
    image.alpha_composite(shadow, (70, 395))
    image.alpha_composite(hero, (80, 400))
    draw.rounded_rectangle((80, 400, 800, 817), radius=24, outline=GOLD, width=3)

    # 右侧菜单面板
    panel = Image.new("RGBA", image.size, (0, 0, 0, 0))
    pd = ImageDraw.Draw(panel)
    pd.rounded_rectangle((990, 80, 1740, 835), radius=30, fill=(10, 25, 34, 220), outline=GOLD_DIM, width=2)
    image.alpha_composite(panel)
    draw = ImageDraw.Draw(image)
    draw_text(draw, (1365, 145), "妈妈不见了，你敢踏进森林吗？", FONT_BODY, 32, GOLD, "mm", stroke=1)

    # 保持原有点击坐标
    draw_button(image, (1050, 220, 1680, 312), "开始游戏", start=True, subtext="从月圆之夜出发")
    draw_button(image, (1050, 320, 1680, 384), "继续游戏（存档 1）", size=28)
    draw_button(image, (1050, 392, 1360, 462), "游戏帮助", size=28)
    draw_button(image, (1365, 392, 1680, 456), "团队介绍", size=28)
    draw_button(image, (1050, 500, 1360, 564), "设置", size=28)
    draw_button(image, (1365, 500, 1680, 564), "卡牌图鉴", size=28)
    draw_button(image, (1050, 604, 1680, 684), "退出游戏", size=30)

    draw = ImageDraw.Draw(image)
    draw.line((1090, 575, 1640, 575), fill=(90, 82, 60), width=1)
    draw_text(draw, (1365, 705), "月圆之夜 · 序章", FONT_BODY, 23, GOLD_DIM, "mm")
    draw_text(draw, (1365, 750), "单人卡牌冒险", FONT_BODY, 23, GOLD_DIM, "mm")
    image.save(STAGES / "menu.png")


if __name__ == "__main__":
    make_blessing_page()
    make_smith_page()
    make_old_shop_page()
    make_tree_shop_page()
    make_team_page()
    make_menu_page()
    print("generated blessing.png, smith.png, shop.png, tree_shop.png, team.png, menu.png")
