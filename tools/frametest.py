# 测量页面切换动画流畅度（DTS_NAVTEST 钩子自动切换，无需点击）
import ctypes, time, subprocess, sys, hashlib, os
from ctypes import wintypes
ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32, gdi32 = ctypes.windll.user32, ctypes.windll.gdi32

title = 'DTS-HD Master Audio Suite'
env = dict(os.environ); env['DTS_NAVTEST'] = '1'
p = subprocess.Popen(['out/DTS-HD_Encoder.exe'], env=env)
hwnd = 0
for _ in range(100):
    time.sleep(0.05)
    hwnd = user32.FindWindowW(None, title)
    if hwnd: break
if not hwnd: print('no window'); sys.exit(1)

rc = wintypes.RECT()
user32.GetClientRect(hwnd, ctypes.byref(rc))
cw, ch = rc.right, rc.bottom
capw, caph = 500, 300
capx, capy = (cw - capw)//2 + 120, (ch - caph)//2

wrc = wintypes.RECT()
user32.GetWindowRect(hwnd, ctypes.byref(wrc))

def grab():
    hdc = gdi32.CreateDCA(b"DISPLAY", None, None, None) if False else user32.GetDC(0)
    mem = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, capw, caph)
    gdi32.SelectObject(mem, bmp)
    gdi32.BitBlt(mem, 0, 0, capw, caph, hdc, wrc.left + 8 + capx, wrc.top + capy, 0x00CC0020)
    buf = ctypes.create_string_buffer(capw*caph*4)
    gdi32.GetBitmapBits(bmp, len(buf), buf)
    gdi32.DeleteObject(bmp); gdi32.DeleteDC(mem); user32.ReleaseDC(0, hdc)
    return buf.raw

time.sleep(1.2)
grab()
frames = []
t0 = time.perf_counter()
while time.perf_counter() - t0 < 4.5:
    frames.append((time.perf_counter() - t0, hashlib.md5(grab()).hexdigest()))

# 分析每段变化区间
hashes = [h for _, h in frames]
segs = []
i = 0
while i < len(hashes):
    if i + 1 < len(hashes) and hashes[i+1] != hashes[i]:
        j = i + 1
        seen = set([hashes[i]])
        while j + 1 < len(hashes) and hashes[j+1] != hashes[j]:
            seen.add(hashes[j]); j += 1
        segs.append((i, j, len(seen)))
        i = j
    else:
        i += 1
total = len(frames); dur = frames[-1][0] - frames[0][0]
print(f'捕获率 {total/dur:.0f}fps')
for k, (a, b, d) in enumerate(segs[:6]):
    span = frames[b][0] - frames[a][0]
    print(f'过渡段{k+1}: 时长 {span*1000:.0f}ms 不重复帧 {d} 有效帧率 {d/span if span else 0:.0f}fps')
subprocess.run(['taskkill','/F','/IM','DTS-HD_Encoder.exe'], capture_output=True)
