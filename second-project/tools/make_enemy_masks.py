from pathlib import Path

import numpy as np
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
STAGES = ROOT / "setpicture" / "stages"


def main():
    for i in range(5):
        source = STAGES / f"enemy{i}.png"
        if not source.exists():
            print(f"skip missing {source.name}")
            continue

        image = Image.open(source).convert("RGBA")
        pixels = np.array(image)
        alpha = pixels[:, :, 3]
        # SRCAND 掩码方案要求彩色图的透明区域为纯黑，否则 SRCPAINT 会把残留颜色叠回来。
        pixels[alpha == 0, :3] = 0
        image = Image.fromarray(pixels, "RGBA")
        image.save(source)

        # SRCAND 用掩码：角色区域为黑色，背景为白色。
        mask = np.where(alpha > 0, 0, 255).astype("uint8")
        mask_rgb = np.dstack([mask, mask, mask])
        target = STAGES / f"enemy{i}_mask.png"
        Image.fromarray(mask_rgb, "RGB").save(target)
        print(f"{source.name} -> {target.name} ({image.width}x{image.height})")


if __name__ == "__main__":
    main()
