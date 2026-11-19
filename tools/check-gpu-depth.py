"""Check the near-blue/far-red GPU probe capture, not general scene correctness."""
import argparse
from pathlib import Path
from PIL import Image


def check(path,moved=False):
    with Image.open(path) as source:
        image = source.convert('RGB')
    assert image.size == (1280, 720), (path, image.size)
    pixels = list(image.get_flattened_data())
    red = sum(r > 240 and g < 10 and b < 10 for r, g, b in pixels)
    blue = sum(r < 10 and g < 10 and b > 240 for r, g, b in pixels)
    if moved:
        background=image.getpixel((0,0))
        # Captures may preserve linear bytes or encode the swapchain as sRGB.
        assert background in ((63,75,89),(13,18,26)), (path,background)
        assert image.getpixel((460,360))==background, (path,'old triangle still visible')
        assert image.getpixel((640,360))==(255,0,0), (path,'previous near depth retained')
        assert image.getpixel((1056,360))==(0,0,255), (path,'moved triangle missing')
        assert blue==18432 and red==73728, (path,'residual geometry',blue,red)
        assert pixels.count(background)+blue+red==len(pixels), (path,'unexpected colors')
        print(f'{path}: color and depth cleared between frames PASS')
        return
    assert red == 0, (path, 'far triangle leaked through', red)
    assert .30 < blue / len(pixels) < .34, (path, 'near triangle coverage', blue)
    assert image.getpixel((640, 360)) == (0, 0, 255), (path, 'center')
    assert max(image.getpixel((0, 0))) < 128, (path, 'background')
    print(f'{path}: depth occlusion PASS, blue={blue}, red={red}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--clear',action='store_true')
    parser.add_argument('captures', nargs='+', type=Path)
    args=parser.parse_args()
    for capture in args.captures:
        check(capture,args.clear)
