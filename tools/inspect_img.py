# 检查图片信息，并生成一张缩小预览，便于决定转换策略
import sys
from PIL import Image

src = r"cat\project-name\f927a8cf9ea33536ba255a8c4b16ec5b.jpg"
im = Image.open(src).convert("RGB")
print("size:", im.size, "mode:", im.mode)

# 缩小预览（宽 64）
w, h = im.size
scale = 64.0 / max(w, h)
nw, nh = int(w * scale), int(h * scale)
prev = im.resize((nw, nh), Image.LANCZOS)
prev.save(r"cat\project-name\preview.png")
print("preview:", nw, nh)

# 四个角的颜色（用于判断背景）
w2, h2 = im.size
px = im.load()
print("corners:", px[3, 3], px[w2 - 4, 3], px[3, h2 - 4], px[w2 - 4, h2 - 4])
