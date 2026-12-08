# posts WM_LBUTTONDOWN/UP directly to the window at LOGICAL client coords
import sys, ctypes, time
ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32 = ctypes.windll.user32
hwnd = user32.FindWindowW(None, 'DTS-HD Master Audio Suite')
if not hwnd: print('no window'); sys.exit(1)
x, y = int(sys.argv[1]), int(sys.argv[2])
lp = (y << 16) | (x & 0xFFFF)
user32.PostMessageW(hwnd, 0x0201, 1, lp)  # WM_LBUTTONDOWN
time.sleep(0.05)
user32.PostMessageW(hwnd, 0x0202, 0, lp)  # WM_LBUTTONUP
print(f'posted click at logical({x},{y})')
