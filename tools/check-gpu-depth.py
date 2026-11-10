"""Check the near-blue/far-red GPU probe capture, not general scene correctness."""
import argparse
from pathlib import Path
from PIL import Image


def check(path):
    with Image.open(path) as source:
        image = source.convert('RGB')
    assert image.size == (1280, 720), (path, image.size)
    pixels = list(image.get_flattened_data())
    red = sum(r > 240 and g < 10 and b < 10 for r, g, b in pixels)
    blue = sum(r < 10 and g < 10 and b > 240 for r, g, b in pixels)
    assert red == 0, (path, 'far triangle leaked through', red)
    assert .30 < blue / len(pixels) < .34, (path, 'near triangle coverage', blue)
    assert image.getpixel((640, 360)) == (0, 0, 255), (path, 'center')
    assert max(image.getpixel((0, 0))) < 128, (path, 'background')
    print(f'{path}: depth occlusion PASS, blue={blue}, red={red}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('captures', nargs='+', type=Path)
    for capture in parser.parse_args().captures:
        check(capture)
