from pathlib import Path
from PIL import Image
import shutil


ROOT = Path(__file__).resolve().parents[1]
CARDS = ROOT / "setpicture" / "cards"
BACKUP = CARDS / "full_original"


def main():
    BACKUP.mkdir(parents=True, exist_ok=True)

    for name in ("card0.png", "card1.png", "card2.png"):
        target = CARDS / name
        original = BACKUP / name

        if not original.exists():
            shutil.copy2(target, original)

        image = Image.open(original).convert("RGBA")
        bbox = image.getbbox()
        if bbox is None:
            raise RuntimeError(f"{name}: no opaque pixels found")

        cropped = image.crop(bbox)
        cropped.save(target)
        print(f"{name}: {image.size} -> {cropped.size}, bbox={bbox}")


if __name__ == "__main__":
    main()
