# 检查 GIF 帧信息（结果/错误写入 gif_info.txt）
from PIL import Image

OUT = r"cat\project-name\gif_info.txt"
p = r"cat\project-name\e6fbaa4edc14069c075ae7d4b1aaffa4.gif"
try:
    im = Image.open(p)
    n = getattr(im, "n_frames", 1)
    lines = ["size: %s mode: %s n_frames: %d" % (im.size, im.mode, n)]
    for i in range(min(n, 30)):
        im.seek(i)
        lines.append("frame %d %s %s bbox %s" % (i, im.size, im.mode, im.getbbox()))
except Exception as e:
    lines = ["ERROR: %r" % (e,)]
open(OUT, "w").write("\n".join(lines) + "\n")
