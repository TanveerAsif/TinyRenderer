#!/usr/bin/env python3
"""Assemble the TinyRenderer showcase video from the frames written by TinyRendererDemo.

  cmake --build build
  ./build/TinyRendererDemo build/video_frames
  python3 tools/make_video.py build/video_frames out/video/tinyrenderer.mp4

Needs Pillow and an ffmpeg binary (PATH, or the one bundled with the imageio-ffmpeg pip package).
"""
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H, FPS = 1920, 1080, 30
FONT_DIR = Path('/usr/share/fonts/truetype/dejavu')
BOLD = str(FONT_DIR / 'DejaVuSans-Bold.ttf')
REGULAR = str(FONT_DIR / 'DejaVuSans.ttf')
MONO = str(FONT_DIR / 'DejaVuSansMono.ttf')
BG = (18, 20, 26)


def font(path, size):
    return ImageFont.truetype(path, size)


def ffmpeg_exe():
    exe = shutil.which('ffmpeg')
    if exe:
        return exe
    import imageio_ffmpeg  # pip install --user imageio-ffmpeg
    return imageio_ffmpeg.get_ffmpeg_exe()


# ---------------------------------------------------------------- overlays
# Plain style: small white text with a soft shadow, no boxes, no colours.
def shadow_text(draw, xy, text, fnt, dark=False):
    if dark:   # on a light background
        draw.text(xy, text, font=fnt, fill=(30, 30, 30))
    else:      # white with a thin black outline: readable on any picture
        draw.text(xy, text, font=fnt, fill=(255, 255, 255), stroke_width=3, stroke_fill=(0, 0, 0))


def caption(img, title, note='', dark=False):
    d = ImageDraw.Draw(img)
    shadow_text(d, (48, 36), title, font(BOLD, 46), dark)
    if note:
        shadow_text(d, (50, 98), note, font(REGULAR, 32), dark)


def label(img, cx, text):
    d = ImageDraw.Draw(img)
    fnt = font(REGULAR, 36)
    w = d.textlength(text, font=fnt)
    shadow_text(d, (cx - w / 2, H - 80), text, fnt)


def text_centered(draw, y, text, fnt, fill=(255, 255, 255)):
    w = draw.textlength(text, font=fnt)
    draw.text(((W - w) / 2, y), text, font=fnt, fill=fill)


def fade(img, i, n, frames=8):
    k = min(1.0, (i + 1) / frames, (n - i) / frames)
    return img if k >= 1.0 else Image.blend(Image.new('RGB', img.size, (0, 0, 0)), img, k)


# ---------------------------------------------------------------- segments
def clip_frames(frames_dir, name):
    files = sorted((frames_dir / name).glob('f_*.ppm'))
    if not files:
        sys.exit(f'no frames for clip "{name}" in {frames_dir}')
    return files


def upscale(path):
    img = Image.open(path).convert('RGB')
    return img.resize((W, H), Image.NEAREST)


def raster_frame(path):
    img = upscale(path)   # 64 x 36 -> 30 x 30 screen pixels per framebuffer pixel
    d = ImageDraw.Draw(img)
    for x in range(0, W, 30):
        d.line([(x, 0), (x, H)], fill=(190, 190, 190), width=1)
    for y in range(0, H, 30):
        d.line([(0, y), (W, y)], fill=(190, 190, 190), width=1)
    return img


def card(lines, n_frames):
    """lines: list of (text, font, colour, y)."""
    base = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(base)
    for text, fnt, colour, y in lines:
        text_centered(d, y, text, fnt, colour)
    for i in range(n_frames):
        yield fade(base, i, n_frames)


def terminal(test_lines, n_frames):
    """A plain terminal: the test run scrolls by and ends with the summary line."""
    passes = [l for l in test_lines if l.startswith('PASS')]
    summary = next((l for l in test_lines if l.endswith('failures')), '0 failures')
    mono = font(MONO, 28)
    rows = 26
    for i in range(n_frames):
        img = Image.new('RGB', (W, H), (16, 16, 16))
        d = ImageDraw.Draw(img)
        shown = min(len(passes), int(len(passes) * i / (n_frames * 0.75)))
        lines = ['$ ./build/TinyRendererTests'] + passes[:shown]
        if shown >= len(passes):
            lines.append(summary)
        for k, line in enumerate(lines[-rows:]):
            d.text((80, 60 + k * 37), line[:110], font=mono, fill=(210, 210, 210))
        yield fade(img, i, n_frames)


def video_segment(files, make, overlay):
    n = len(files)
    for i, f in enumerate(files):
        img = make(f)
        overlay(img)
        yield fade(img, i, n)


# ---------------------------------------------------------------- main
def main():
    frames_dir = Path(sys.argv[1] if len(sys.argv) > 1 else 'build/video_frames')
    out = Path(sys.argv[2] if len(sys.argv) > 2 else 'out/video/tinyrenderer.mp4')
    out.parent.mkdir(parents=True, exist_ok=True)
    tests_exe = Path('build/TinyRendererTests')
    test_lines = []
    if tests_exe.exists():
        res = subprocess.run([str(tests_exe)], capture_output=True, text=True)
        test_lines = [l.strip() for l in res.stdout.splitlines()]

    def split(left, right):
        return lambda img: (label(img, W / 4, left), label(img, 3 * W / 4, right))

    def chapter(title, note='', extra=None, dark=False):
        def apply(img):
            caption(img, title, note, dark)
            if extra:
                extra(img)
        return apply

    up = upscale
    nothing = lambda img: None
    segments = [
        card([('TinyRenderer', font(BOLD, 110), (255, 255, 255), 400),
              ('a software rasterizer in C++', font(REGULAR, 44), (190, 190, 190), 560)], 90),
        video_segment(clip_frames(frames_dir, 'hook'), up, nothing),
        video_segment(clip_frames(frames_dir, 'raster'), raster_frame,
                      chapter('Rasterization', 'top-left fill rule: shared edge, no gaps, no overlap', dark=True)),
        video_segment(clip_frames(frames_dir, 'clipping'), up, chapter('Near-plane clipping')),
        video_segment(clip_frames(frames_dir, 'depth'), up, chapter('Depth test', extra=split('off', 'on'))),
        video_segment(clip_frames(frames_dir, 'texture'), up, chapter('Texture filtering', extra=split('nearest', 'bilinear'))),
        video_segment(clip_frames(frames_dir, 'moire'), up,
                      chapter('Moiré', 'far away, one pixel covers many texels', split('moiré (no mipmaps)', 'fixed (mipmaps)'))),
        video_segment(clip_frames(frames_dir, 'mipmap'), up, chapter('Mipmaps', extra=split('bilinear', 'trilinear'))),
        video_segment(clip_frames(frames_dir, 'levels'), up,
                      chapter('Mip level per pixel', 'one colour per mip level', split('nearest level', 'trilinear'))),
        video_segment(clip_frames(frames_dir, 'blend'), up, chapter('Transparency', extra=split('wrong order', 'back faces first'))),
        terminal(test_lines, 120),
        video_segment(clip_frames(frames_dir, 'outro'), up, nothing),
    ]

    cmd = [ffmpeg_exe(), '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(FPS),
           '-i', '-', '-c:v', 'libx264', '-preset', 'medium', '-crf', '18', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(out)]
    proc = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    count = 0
    for segment in segments:
        for img in segment:
            proc.stdin.write(img.tobytes())
            count += 1
    proc.stdin.close()
    proc.wait()
    print(f'wrote {out}: {count} frames, {count / FPS:.1f} s')


if __name__ == '__main__':
    main()
