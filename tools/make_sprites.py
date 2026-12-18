# make_sprites.py -- 把 images/ 下的图片转成 cat_user_sprites.h（标准 RGB565 数组格式）
#  - 每个"状态" = 一张图；GIF 会被拆成多帧作为一个状态（播放动画）
#  - 状态0 = 保留现有 main/cat_user_sprite.h（手调猫，透明处填白）
#  - 后续状态 = images/ 目录里的每张图（按文件名排序，GIF 取全部帧）
#  - RGB565 转换核心使用 GitHub 工具 tools/img2rgb565.py
#    (来源 https://github.com/thaisonho/img2rgb565 , MIT License)
# 用法: python make_sprites.py [图片目录]
import os, re, sys
from PIL import Image

ROOT = r"cat\project-name"
IMG_DIR = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "images")
OUT_H   = os.path.join(ROOT, "main", "cat_user_sprites.h")
KEEP0   = os.path.join(ROOT, "main", "cat_user_sprite.h")

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from img2rgb565 import pil_to_rgb565   # GitHub 工具 (MIT)

MAX_W, MAX_H = 48, 56   # 单帧最大尺寸（超出按比例缩小）

def fit(im):
    """等比缩小到 MAX_W x MAX_H 内（不放大）"""
    w, h = im.size
    s = min(MAX_W / w, MAX_H / h, 1.0)
    if s < 1.0:
        im = im.resize((max(1, int(w * s)), max(1, int(h * s))), Image.LANCZOS)
    return im

def frame_from_image(im):
    """一张 PIL 图 -> (RGB565数组, w, h)。透明合成到白底后按内容裁剪。"""
    im = im.convert("RGBA")
    bg = Image.new("RGBA", im.size, (255, 255, 255, 255))
    comp = Image.alpha_composite(bg, im)
    bbox = comp.getbbox()
    if bbox:
        comp = comp.crop(bbox)
    comp = fit(comp)
    px, w, h = pil_to_rgb565(comp)
    return px, w, h

def gif_frames(path):
    """GIF 拆成多帧（各帧独立合成到白底），返回帧列表"""
    gif = Image.open(path)
    frames = []
    for i in range(gif.n_frames):
        gif.seek(i)
        frames.append(frame_from_image(gif))
    return frames

# --- 状态0：现有手调猫（1 帧，保留颜色，透明处填白） ---
txt = open(KEEP0, encoding='utf-8', errors='replace').read()
w0 = int(re.search(r'CAT_USER_W\s+(\d+)', txt).group(1))
h0 = int(re.search(r'CAT_USER_H\s+(\d+)', txt).group(1))
pal0 = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{4})', txt.split('cat_user_palette')[1].split('};')[0])]
grid0 = re.findall(r'"([.\d]+)"', txt)
px0 = []
for row in grid0:
    for ch in row:
        px0.append(0xFFFF if ch == '.' else pal0[int(ch)])
states = [[(px0, w0, h0)]]
names  = ["state0"]

# --- images/ 下的每张图 = 一个状态 ---
files = sorted([f for f in os.listdir(IMG_DIR)
                if f.lower().endswith(('.png', '.jpg', '.jpeg', '.gif')) and not f.lower().startswith('frame_')]) \
        if os.path.isdir(IMG_DIR) else []
for i, f in enumerate(files):
    path = os.path.join(IMG_DIR, f)
    frames = gif_frames(path) if f.lower().endswith('.gif') else [frame_from_image(Image.open(path))]
    states.append(frames)
    names.append("state%d" % (i + 1))
    print("converted", f, "frames:", len(frames), "first:", states[-1][0][1], "x", states[-1][0][2])

# --- 写出头文件（RGB565 数组格式） ---
L2 = []
L2.append("/* 由 tools/make_sprites.py 自动生成。每个状态=一张图（GIF为多帧）。状态0=手调猫。 */")
L2.append("/* RGB565 转换核心: thaisonho/img2rgb565 (MIT) */")
L2.append("#pragma once")
L2.append("")
L2.append("typedef struct { uint16_t w, h; const uint16_t *pixels; } cat_frame_t;")
L2.append("typedef struct { uint16_t nframes; const cat_frame_t *frames; uint16_t scale; } cat_state_t;")
L2.append("")
for si, frames in enumerate(states):
    n = names[si]
    for fi, (px, w, h) in enumerate(frames):
        fn = "%s_%d" % (n, fi)
        L2.append("static const uint16_t %s[%d] = {" % (fn, len(px)))
        for k in range(0, len(px), 12):
            L2.append("    " + ", ".join("0x%04X" % c for c in px[k:k+12]) + ",")
        L2.append("};")
        L2.append("")
    L2.append("static const cat_frame_t %s_frames[%d] = {" % (n, len(frames)))
    for fi, (px, w, h) in enumerate(frames):
        fn = "%s_%d" % (n, fi)
        L2.append("    { %d, %d, %s }," % (w, h, fn))
    L2.append("};")
    L2.append("")
# 每个状态的缩放倍数：状态0(手调猫)保持3倍；其余状态取最大可完整显示的整数倍(上限6)
state_scales = []
for si, frames in enumerate(states):
    if si == 0:
        state_scales.append(3)
    else:
        w = frames[0][1]
        h = frames[0][2]
        state_scales.append(max(1, min(6, 240 // w, 320 // h)))
L2.append("static const cat_state_t cat_states[] = {")
for si, frames in enumerate(states):
    n = names[si]
    L2.append("    { %d, %s_frames, %d }," % (len(frames), n, state_scales[si]))
L2.append("};")
L2.append("#define CAT_STATE_COUNT (sizeof(cat_states) / sizeof(cat_states[0]))")
open(OUT_H, "w").write("\n".join(L2) + "\n")
print("wrote", OUT_H, "states:", len(states))
