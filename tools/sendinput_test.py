import ctypes, ctypes.wintypes as wt, time

u = ctypes.windll.user32
LOGP = 'D:/tw/tiplog.txt'

class MOUSEINPUT(ctypes.Structure):
    _fields_ = [('dx', ctypes.c_long), ('dy', ctypes.c_long), ('mouseData', wt.DWORD),
                ('dwFlags', wt.DWORD), ('time', wt.DWORD), ('dwExtraInfo', ctypes.POINTER(ctypes.c_ulong))]

class INPUT(ctypes.Structure):
    _fields_ = [('type', wt.DWORD), ('mi', MOUSEINPUT)]

def send_move(x, y):
    nx = int(x * 65535 / 3439)
    ny = int(y * 65535 / 1439)
    inp = INPUT()
    inp.type = 0
    inp.mi.dx = nx
    inp.mi.dy = ny
    inp.mi.dwFlags = 0x8000 | 0x0001  # ABSOLUTE | MOVE
    inp.mi.mouseData = 0
    inp.mi.time = 0
    inp.mi.dwExtraInfo = None
    u.SendInput(1, ctypes.byref(inp), ctypes.sizeof(inp))

mark = len(open(LOGP, encoding='utf-8', errors='replace').read())

# topmost
res = []
EP = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
def cb(hwnd, lp):
    t = ctypes.create_unicode_buffer(64)
    u.GetWindowTextW(hwnd, t, 64)
    if 'DTS-HD' in t.value and u.IsWindowVisible(hwnd):
        res.append(hwnd)
    return True
u.EnumWindows(EP(cb), 0)
if res:
    u.SetWindowPos(res[0], -1, 0, 0, 0, 0, 3)
    time.sleep(0.2)

send_move(300, 600)
time.sleep(0.2)
send_move(522, 158)
print('moved via SendInput, waiting 2.5s')
time.sleep(2.5)

tail = open(LOGP, encoding='utf-8', errors='replace').read()[mark:]
lines = tail.splitlines()
print('events:', len(lines))
for l in lines[:25]:
    print(' ', l[:105])

found = []
def cb2(h2, lp):
    cls = ctypes.create_unicode_buffer(64)
    u.GetClassNameW(h2, cls, 64)
    if cls.value == 'FluxPopupClass' and u.IsWindowVisible(h2):
        found.append(h2)
    return True
u.EnumWindows(EP(cb2), 0)
print('POPUP VISIBLE' if found else 'NO_POPUP')
if res:
    u.SetWindowPos(res[0], -2, 0, 0, 0, 0, 3)
