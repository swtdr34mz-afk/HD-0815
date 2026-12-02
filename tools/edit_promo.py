#!/usr/bin/env python3
"""The 30-second product film, cut from what tools/film.cpp filmed (the panel at 3x, every frame, and its sound).

  edit_promo.py FILMDIR OUT.mp4 [--stills FRAME ...]

Like a maker's product film: a virtual camera over the real panel - low angles, grazing slides along the keys,
rolls and dollies, never just left to right - depth of field from the camera's tilt, the LEDs blooming, a light
sweep over the hero shots, fine grain, motion-blurred whip cuts, quiet type. The sound gets a mastering chain
(low end, glue compressor on the sum, saturation, limiter). 1920x1080 at 30 fps, rendered in sections.
"""
import csv, math, os, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, H, FPS, BPM = 1920, 1080, 30, 128.0
FPB = FPS * 60.0 / BPM
SRC = 3.0                         # the filmed frames' pixels a panel unit
PW, PH = 1680, 850
RED = (255, 52, 30)
THIN = "/usr/share/fonts/opentype/inter/InterDisplay-Light.otf"
BOLD = "/usr/share/fonts/opentype/inter/InterDisplay-SemiBold.otf"
BLACK = "/usr/share/fonts/opentype/inter/InterDisplay-Black.otf"
VOID = np.array([9.0, 9.0, 11.0])

FILM, OUT = sys.argv[1], sys.argv[2]
STILLS = [int(s) for s in sys.argv[4:]] if len(sys.argv) > 3 and sys.argv[3] == "--stills" else []

def lane(v): return 40 + 164 * v

# ------------------------------------------------------------------------------------------------ the camera
# a camera: (centre x, centre y, width seen (panel units, head-on), yaw, pitch, roll (degrees))
# a shot: (beat from, beat to, camera at the start, camera at the end, sweep)
L1, L2, L3, L4 = lane(0), lane(1), lane(2), lane(3)
SHOTS = [
    (0, 4,    (430, L2 + 80, 250, 28, -32, -5),  (470, L2 + 84, 220, 18, -26, -2), 0),     # knobs from below, creeping in
    (4, 8,    (660, L1 + 74, 360, -38, 42, 7),   (1120, L1 + 74, 360, -30, 40, 4), 0),     # sliding along the keys
    (8, 10,   (1520, 128, 330, 30, 18, -9),      (1530, 128, 260, 24, 14, -5), 0),         # the clock
    (10, 12,  (930, L3 + 74, 520, 0, 34, 10),    (900, L3 + 74, 470, 0, 30, 6), 0),        # steps, rolled
    (12, 14,  (190, L1 + 60, 340, -24, 20, 3),   (210, L1 + 60, 300, -18, 16, 1), 0),      # the engine window
    (14, 16,  (720, 380, 1250, 34, 32, -12),     (760, 380, 1150, 26, 28, -6), 1),         # all four lanes, a diagonal
    (16, 18,  (440, L3 + 80, 260, -26, -30, 6),  (420, L3 + 82, 230, -20, -26, 3), 0),
    (18, 19,  (1180, L2 + 74, 300, 40, 36, -8),  (1100, L2 + 74, 300, 40, 36, -8), 0),
    (19, 20,  (180, L3 + 60, 330, 20, -18, -4),  (190, L3 + 60, 300, 16, -14, -2), 0),
    (20, 22,  (930, 300, 900, -20, 46, 0),       (930, 330, 760, -12, 42, 0), 0),          # the step grid from above
    (22, 24,  (440, L4 + 80, 250, 30, -36, -6),  (460, L4 + 84, 220, 22, -30, -3), 0),
    (24, 26,  (300, 752, 560, -32, 30, 5),       (520, 752, 560, -26, 30, 3), 0),          # the bar, sliding
    (26, 28,  (1150, L3 + 74, 420, 36, 30, 9),   (1080, L3 + 74, 380, 30, 26, 6), 0),
    (28, 30,  (700, L1 + 74, 420, -36, 34, -7),  (780, L1 + 74, 380, -30, 30, -4), 0),
    (30, 32,  (190, L4 + 60, 340, 18, 22, -3),   (200, L4 + 60, 300, 14, 18, -1), 0),
    (32, 36,  (1505, 380, 360, -34, 24, 8),      (1505, 470, 300, -24, 20, 4), 1),         # the column: echo, wobble
    (36, 40,  (430, L3 + 80, 300, 0, -40, -14),  (440, L3 + 80, 240, 0, -32, -6), 0),
    (40, 44,  (840, 425, 1500, 40, 38, -14),     (840, 425, 1700, 20, 26, -6), 1),         # the hero, swinging round
    (44, 45,  (440, L1 + 80, 260, 30, -30, -6),  (450, L1 + 80, 240, 30, -30, -6), 0),
    (45, 46,  (440, L2 + 80, 260, -30, -30, 6),  (450, L2 + 80, 240, -30, -30, 6), 0),
    (46, 47,  (440, L3 + 80, 260, 30, 30, -6),   (450, L3 + 80, 240, 30, 30, -6), 0),
    (47, 47.5, (440, L4 + 80, 260, -30, 30, 6),  (450, L4 + 80, 240, -30, 30, 6), 0),
    (47.5, 48, (1505, 470, 340, 0, 0, 0),        (1505, 470, 280, 0, 0, 0), 0),
    (48, 50,  (840, 425, 1850, 0, 30, -8),       (840, 425, 1720, 0, 18, -3), 1),          # the drop: the whole desk
    (50, 51,  (900, L1 + 74, 520, 40, 34, -6),   (860, L1 + 74, 480, 40, 34, -6), 0),
    (51, 52,  (440, L2 + 80, 260, -34, -30, 8),  (450, L2 + 80, 230, -34, -30, 8), 0),
    (52, 53,  (1505, 628, 330, 30, 24, -8),      (1505, 628, 290, 30, 24, -8), 0),
    (53, 54,  (930, L3 + 74, 560, -38, 36, 6),   (980, L3 + 74, 520, -38, 36, 6), 0),
    (54, 56,  (760, 380, 1300, -30, 34, 10),     (760, 380, 1150, -22, 30, 5), 1),
    (56, 57,  (440, L4 + 80, 260, 36, -28, -8),  (450, L4 + 80, 230, 36, -28, -8), 0),
    (57, 58,  (1100, L4 + 74, 420, 40, 36, 8),   (1040, L4 + 74, 400, 40, 36, 8), 0),
    (58, 59,  (1440, 766, 260, -30, 26, 6),      (1440, 766, 230, -30, 26, 6), 0),
    (59, 60,  (560, 752, 600, 34, 32, -6),       (600, 752, 560, 34, 32, -6), 0),
    (60, 64,  (840, 425, 1640, 0, 22, 0),        (840, 425, 1760, 0, 12, 0), 1),           # the end: the desk, settling
]
WORDS = [   # (beat from, beat to, big line, small line)
    (1.0, 7.4, "Out of the dark.", "A drone. The wobble turning."),
    (8.2, 15.4, "Four voices. Thirty-six engines.", "Fold, wavetable, FM, slap, string, metal."),
    (16.2, 23.4, "Drum. Drone. Thunder.", "Filter, dirt and drones in every voice."),
    (24.2, 31.4, "Ratchets. Odds. Locks.", "A 4 x 16 sequencer made for playing live."),
    (32.2, 39.4, "An echo that sings.", "Send it, feed it back, let it run."),
    (40.2, 47.4, "A desk of its own.", "Every key, every knob, lit by your lamp."),
]

FOV = math.radians(38.0)
def rot(yaw, pitch, roll):
    y, p, r = (math.radians(a) for a in (yaw, pitch, roll))
    Ry = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
    Rx = np.array([[1, 0, 0], [0, math.cos(p), -math.sin(p)], [0, math.sin(p), math.cos(p)]])
    Rz = np.array([[math.cos(r), -math.sin(r), 0], [math.sin(r), math.cos(r), 0], [0, 0, 1]])
    return Ry @ Rx @ Rz

def project(cam, pts):
    """the panel points (and distances) seen through the output pixels pts (N x 2)"""
    cx, cy, wd, yaw, pitch, roll = cam
    R = rot(yaw, pitch, roll)
    t = math.tan(FOV / 2)
    d = (wd / 2) / t
    P = np.array([cx, cy, 0.0]) - R @ np.array([0.0, 0.0, d])
    u = (pts[:, 0] / W * 2 - 1) * t
    v = (pts[:, 1] / H * 2 - 1) * t * H / W
    dirs = (R @ np.stack([u, v, np.ones_like(u)])).T
    s = -P[2] / dirs[:, 2]
    hit = P[None, :] + s[:, None] * dirs
    return hit[:, :2], s

def persp_coeffs(dst, src):
    A, B = [], []
    for (x, y), (X, Y) in zip(dst, src):
        A += [[x, y, 1, 0, 0, 0, -X * x, -X * y], [0, 0, 0, x, y, 1, -Y * x, -Y * y]]
        B += [X, Y]
    return np.linalg.solve(np.array(A, float), np.array(B, float))

CORNERS = np.array([[0, 0], [W, 0], [W, H], [0, H]], float)
GX, GY = np.meshgrid(np.linspace(0, W, 33), np.linspace(0, H, 19))
GRID = np.stack([GX.ravel(), GY.ravel()], 1)

def ease(t): return t * t * (3 - 2 * t)
def lerp(a, b, t): return tuple(x + (y - x) * t for x, y in zip(a, b))

# ------------------------------------------------------------------------------------------------ the meters
meters = []
with open(os.path.join(FILM, "meters.csv")) as f:
    for row in csv.DictReader(f):
        meters.append([float(row["v1"]), float(row["v2"]), float(row["v3"]), float(row["v4"])])
N = len(meters)
kick = np.zeros(N)
for i in range(1, N):
    rise = meters[i][0] - meters[i - 1][0]
    kick[i] = max(kick[i - 1] * 0.72, min(1.0, rise * 3.0) if rise > 0.05 else 0.0)

cache = {}
def src(i):
    i = max(0, min(N - 1, i))
    if i not in cache:
        if len(cache) > 4:
            cache.pop(next(iter(cache)))
        cache[i] = Image.open(os.path.join(FILM, "f%05d.jpg" % i)).convert("RGB")
    return cache[i]

rng = np.random.default_rng(7)
GRAIN = [rng.normal(0, 1, (H // 2, W // 2)).astype(np.float32) for _ in range(6)]
yy, xx = np.ogrid[:H, :W]
VIG = (1.0 - 0.34 * (((xx - W / 2) / (W / 2)) ** 2 + ((yy - H / 2) / (H / 2)) ** 2) ** 1.5).astype(np.float32)

GRAD = (np.clip((yy / H - 0.5) / 0.5, 0, 1) ** 1.2 * np.ones((1, W))).astype(np.float32)

def word_alpha(beat):
    for (b0, b1, _, _) in WORDS:
        if b0 - 0.3 <= beat < b1 + 0.3:
            return ease(max(0.0, min(1.0, (beat - b0 + 0.3) / 0.6, (b1 + 0.3 - beat) / 0.6)))
    return 0.0

def shot_at(beat):
    for s in SHOTS:
        if s[0] <= beat < s[1]:
            return s
    return SHOTS[-1]

def shoot(i, cam):
    """the panel through the camera: perspective, the void around it, the depth of field"""
    quad, _ = project(cam, CORNERS)
    q = quad * SRC
    x0, y0 = np.floor(q.min(0) - 8).astype(int)
    x1, y1 = np.ceil(q.max(0) + 8).astype(int)
    img = src(i)
    x0c, y0c, x1c, y1c = max(0, x0), max(0, y0), min(img.width, x1), min(img.height, y1)
    if x1c <= x0c or y1c <= y0c:
        return np.tile(VOID, (H, W, 1)).astype(np.float32)
    crop = img.crop((x0c, y0c, x1c, y1c))
    # the crop shrunk first when it is much bigger than the output (quality and speed)
    k = max(1.0, min(crop.width / (W * 1.4), crop.height / (H * 1.4)))
    if k > 1.05:
        crop = crop.resize((int(crop.width / k), int(crop.height / k)), Image.LANCZOS)
    srcq = (q - [x0c, y0c]) / k
    co = persp_coeffs(CORNERS, srcq)
    out = crop.transform((W, H), Image.PERSPECTIVE, tuple(co), Image.BICUBIC, fillcolor=(9, 9, 11))
    a = np.asarray(out).astype(np.float32)
    pts, dist = project(cam, GRID)
    # depth of field: sharp at the centre's distance, softer nearer and further
    _, dc = project(cam, np.array([[W / 2, H / 2]]))
    blurmask = np.clip(np.abs(dist / dc[0] - 1.0) * 5.5 - 0.12, 0, 1).reshape(19, 33)
    if blurmask.max() > 0.05:
        m = np.asarray(Image.fromarray((blurmask * 255).astype(np.uint8)).resize((W, H), Image.BILINEAR)).astype(np.float32)[..., None] / 255.0
        small = out.resize((W // 4, H // 4), Image.BILINEAR).filter(ImageFilter.GaussianBlur(3.2))
        b = np.asarray(small.resize((W, H), Image.BICUBIC)).astype(np.float32)
        a = a * (1 - m) + b * m
    return a

def whip(a, amount, direction):
    """motion blur along the cut's direction"""
    n = 7
    acc = np.zeros_like(a)
    dx, dy = direction
    for k in range(n):
        s = (k - n // 2) * amount
        acc += np.roll(np.roll(a, int(s * dx), axis=1), int(s * dy), axis=0)
    return acc / n

fthin = {s: ImageFont.truetype(THIN, s) for s in (34, 40)}
fbold = {s: ImageFont.truetype(BOLD, s) for s in (72, 84)}
fblack = ImageFont.truetype(BLACK, 230)

def spaced(d, xy, s, f, fill, track):
    x, y = xy
    for ch in s:
        d.text((x, y), ch, font=f, fill=fill)
        x += d.textlength(ch, font=f) + track

def spaced_w(d, s, f, track): return sum(d.textlength(ch, font=f) + track for ch in s) - track

def words(layer, beat):
    d = ImageDraw.Draw(layer)
    for (b0, b1, big, small) in WORDS:
        if not (b0 <= beat < b1):
            continue
        a_in = ease(min(1.0, (beat - b0) / 0.6))
        a_out = ease(min(1.0, (b1 - beat) / 0.45))
        a = min(a_in, a_out)
        f = fbold[84] if len(big) < 26 else fbold[72]
        tw = spaced_w(d, big, f, 2)
        x = (W - tw) / 2
        y = H - 250 + 26 * (1 - a_in)
        spaced(d, (x + 2, y + 3), big, f, (0, 0, 0, int(120 * a)), 2)
        spaced(d, (x, y), big, f, (255, 255, 255, int(255 * a)), 2)
        if small:
            a2 = ease(max(0.0, min(1.0, (beat - b0 - 0.35) / 0.6))) * a_out
            sw = spaced_w(d, small.upper(), fthin[34], 6)
            spaced(d, ((W - sw) / 2, y + f.size + 22), small.upper(), fthin[34], (235, 235, 235, int(230 * a2)), 6)
        lw = 70 * ease(min(1.0, (beat - b0) / 0.9)) * a_out
        d.rectangle((W / 2 - lw, y - 34, W / 2 + lw, y - 31), fill=RED + (int(255 * a),))

def end_card(layer, beat):
    t = (beat - 60.0) / 4.0
    a = ease(min(1.0, t / 0.3))
    d = ImageDraw.Draw(layer)
    d.rectangle((0, 0, W, H), fill=(4, 4, 6, int(205 * a)))
    s = "HD-0815"
    tw = spaced_w(d, s, fblack, 6)
    spaced(d, ((W - tw) / 2, 250), s, fblack, (255, 255, 255, int(255 * a)), 6)
    d.rectangle((W / 2 - tw / 2 * a, 528, W / 2 + tw / 2 * a, 532), fill=RED + (int(255 * a),))
    for k, (line, f, col) in enumerate([("DRUM & DRONE SYNTH", fthin[40], (255, 255, 255)),
                                        ("FREE  ·  VST3  ·  AU  ·  LV2  ·  WINDOWS  ·  MAC  ·  LINUX", fthin[34], (205, 205, 205)),
                                        ("swtdr34mz-afk.github.io", fthin[34], RED)]):
        aa = ease(max(0.0, min(1.0, (t - 0.15 - 0.08 * k) / 0.25)))
        lw = spaced_w(d, line, f, 5)
        spaced(d, ((W - lw) / 2, 578 + 60 * k), line, f, col + (int(255 * aa),), 5)

def frame(i):
    beat = i / FPB
    b0, b1, ca, cb, sweep = shot_at(beat)
    t = (beat - b0) / max(1e-6, b1 - b0)
    cam = list(lerp(ca, cb, ease(t) * 0.5 + t * 0.5))
    # the kick pushes the camera in (more after the drop), a breath of handheld
    k = kick[min(i, N - 1)] * (0.05 if beat >= 48 else 0.025)
    cam[2] *= (1 - k)
    cam[5] += 0.35 * math.sin(beat * 1.7) + 0.2 * math.sin(beat * 0.9 + 1.0)
    a = shoot(i, cam)
    # the grade: lifted contrast, the blacks a hair cool, the highlights warm
    a = (a - 120.0) * 1.08 + 118.0
    a[..., 2] += 3.0 * (1 - a[..., 0] / 255.0)
    # the LEDs bloom
    lum = a.max(axis=2)
    hot = np.clip((a - 170.0) * 1.6, 0, 255) * (lum[..., None] > 170)
    if hot.max() > 1:
        hb = Image.fromarray(np.clip(hot, 0, 255).astype(np.uint8)).resize((W // 4, H // 4), Image.BILINEAR).filter(ImageFilter.GaussianBlur(5))
        a += np.asarray(hb.resize((W, H), Image.BILINEAR)).astype(np.float32) * 0.55
    # a light sweep over the hero shots
    if sweep:
        p = (t * 1.5 - 0.25) * (W + H)
        band = np.exp(-(((xx * 0.8 + yy) - p) / 160.0) ** 2).astype(np.float32)
        a += band[..., None] * np.array([34.0, 32.0, 28.0])
    a *= VIG[..., None]
    # under the words a dark fall from the bottom, so they read on the light panel
    wa = word_alpha(beat)
    if wa > 0:
        a *= (1.0 - 0.72 * wa * GRAD)[..., None]
    # whip cuts: motion blur and a short RGB split on the first frames of a shot
    since = (beat - b0) * FPB
    if since < 3 and b0 > 0:
        amt = (3 - since) * 9.0
        dirn = (1, 0) if (int(b0 * 2) % 2 == 0) else (0.7, 0.7)
        a = whip(a, amt, dirn)
        sh = int(amt)
        a[:, :, 0] = np.roll(a[:, :, 0], sh, axis=1)
        a[:, :, 2] = np.roll(a[:, :, 2], -sh, axis=1)
    # grain
    g = GRAIN[i % len(GRAIN)]
    a += np.kron(g, np.ones((2, 2), np.float32))[..., None] * 3.2
    # in from black; the drop's flash
    if beat < 1.5:
        a *= ease(min(1.0, beat / 1.5))
    if 48.0 <= beat < 48.7:
        f = 1.0 - (beat - 48.0) / 0.7
        a = a + (255.0 - a) * f * 0.85
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).convert("RGBA")
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    words(layer, beat)
    if beat >= 60.0:
        end_card(layer, beat)
    im.alpha_composite(layer)
    # letterbox bars (cinema), in for the intro and the end
    d = ImageDraw.Draw(im)
    bar = 0
    if beat < 8:
        bar = 96 * (1 - ease(max(0.0, (beat - 6.0) / 2.0)))
    if bar > 0.5:
        d.rectangle((0, 0, W, bar), fill=(0, 0, 0, 255))
        d.rectangle((0, H - bar, W, H), fill=(0, 0, 0, 255))
    if beat > 63.0:
        im = Image.blend(Image.new("RGBA", (W, H), (0, 0, 0, 255)), im, max(0.0, 1.0 - (beat - 63.0)))
    return im.convert("RGB")

if STILLS:
    for i in STILLS:
        frame(i).save("still_%05d.jpg" % i, quality=90)
    sys.exit(0)

# ------------------------------------------------------------------------------------------------ render
sec = int(round(FPB * 8))
parts = []
for p, s0 in enumerate(range(0, N, sec)):
    s1 = min(N, s0 + sec)
    name, tmp = "part%02d.mp4" % p, "part%02d.tmp.mp4" % p
    parts.append(name)
    if os.path.exists(name):
        continue
    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H), "-r", str(FPS),
           "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "16", "-pix_fmt", "yuv420p", tmp]
    pr = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    for i in range(s0, s1):
        pr.stdin.write(frame(i).tobytes())
    pr.stdin.close()
    if pr.wait() == 0:
        os.replace(tmp, name)
    print("section", p, s0, s1, flush=True)
with open("parts.txt", "w") as f:
    for n in parts:
        f.write("file '%s'\n" % n)
subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", "parts.txt", "-c", "copy", "video.mp4"], check=True)
# the sound, mastered: rumble out, the low end and the air up, a glue compressor on the sum, warm saturation,
# then a limiter and loud (about -9 LUFS), the drop lifted a little
MASTER = ("highpass=f=28,"
          "equalizer=f=62:t=q:w=0.9:g=3.5,equalizer=f=320:t=q:w=1.2:g=-2,equalizer=f=9000:t=h:w=0.7:g=2.5,"
          "acompressor=threshold=-20dB:ratio=3.5:attack=12:release=140:knee=6:makeup=3,"
          "asoftclip=type=tanh:threshold=0.85,"
          "volume=1.3,alimiter=limit=0.84:attack=3:release=60:level=disabled,"
          "afade=t=out:st=29.0:d=1.0")
subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", "video.mp4", "-i", os.path.join(FILM, "audio.wav"),
                "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "320k", "-af", MASTER, "-shortest", OUT], check=True)
print("done", OUT)
