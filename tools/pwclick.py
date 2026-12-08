# dpi-aware clicker: clicks at PHYSICAL pixel coords relative to window client area
import sys, ctypes, time
from ctypes import wintypes

# make dpi aware first (Per-Monitor V2 = -4)
ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32 = ctypes.windll.user32

title = sys.argv[1] if len(sys.argv) > 1 else 'DTS-HD Master Audio Suite'
cx = int(sys.argv[2]); cy = int(sys.argv[3])

hwnd = user32.FindWindowW(None, title)
if not hwnd:
    print('window not found'); sys.exit(1)

# client area origin in screen coords
pt = wintypes.POINT(0, 0)
user32.ClientToScreen(hwnd, ctypes.byref(pt))
sx, sy = pt.x + cx, pt.y + cy

user32.SetCursorPos(sx, sy)
time.sleep(0.15)
user32.mouse_event(2, 0, 0, 0, 0)  # left down
time.sleep(0.05)
user32.mouse_event(4, 0, 0, 0, 0)  # left up
print(f'clicked client({cx},{cy}) screen({sx},{sy})')
