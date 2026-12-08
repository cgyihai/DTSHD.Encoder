import ctypes, ctypes.wintypes as wt, os, subprocess, time

u = ctypes.windll.user32
LOGP = 'D:/tw/tiplog.txt'

def read_log():
    try:
        return open(LOGP, encoding='utf-8', errors='replace').read()
    except OSError:
        return ''

subprocess.run(['powershell', '-c', "Stop-Process -Name 'DTS-HD_Encoder' -Force -ErrorAction SilentlyContinue"], capture_output=True)
try:
    os.remove(LOGP)
except OSError:
    pass
time.sleep(0.5)
env = dict(os.environ)
env['DTS_SEED'] = 'D:/tw/seed.txt'
env['DTS_TIPLOG'] = '1'
proc = subprocess.Popen(['out/DTS-HD_Encoder.exe'], env=env, creationflags=0x00000008)
time.sleep(3)

# find window
res = []
EP = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
def cb(hwnd, lp):
    p = wt.DWORD()
    u.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
    if p.value == proc.pid and u.IsWindowVisible(hwnd):
        res.append(hwnd)
    return True
u.EnumWindows(EP(cb), 0)
if not res:
    print('no window'); raise SystemExit(1)
hwnd = res[0]

u.ShowWindow(hwnd, 9)
time.sleep(0.3)
u.MoveWindow(hwnd, 0, 0, 2210, 1250, True)
u.SetWindowPos(hwnd, -1, 0, 0, 0, 0, 3)
time.sleep(1.0)

# sweep a vertical strip over the layout combo area slowly, then dwell on hit
mark = len(read_log())
hit = None
for lx in range(150, 500, 20):
    for ly in (92, 95, 88):
        sx = int(7 + lx * 1.75); sy = int(ly * 1.75)
        u.SetCursorPos(sx, sy)
        time.sleep(0.07)
    new = read_log()[mark:]
    for line in new.splitlines():
        if line.startswith('hover') and 'null' not in line:
            hit = (lx, line)
            break
    if hit:
        break

if not hit:
    print('no text hit; sample of log tail:')
    print(read_log()[mark:mark+600])
    u.SetWindowPos(hwnd, -2, 0, 0, 0, 0, 3)
    raise SystemExit(1)

print('hit:', hit[1][:90])
# dwell precisely at hit position
sx = int(7 + hit[0] * 1.75); sy = int(92 * 1.75)
u.SetCursorPos(sx - 2, sy)  # small move then settle
time.sleep(0.1)
u.SetCursorPos(sx, sy)
mark2 = len(read_log())
time.sleep(2.2)
tail = read_log()[mark2:]
print('--- dwell phase log:')
out = []
for l in tail.splitlines():
    if 'timer' in l or 'show' in l or 'hover' in l:
        out.append(l)
if out:
    for l in out[:12]:
        print(' ', l[:110])
else:
    print('  (no events during dwell)')
# popup present?
found = []
def cb2(h2, lp):
    cls = ctypes.create_unicode_buffer(64)
    u.GetClassNameW(h2, cls, 64)
    if cls.value == 'FluxPopupClass' and u.IsWindowVisible(h2):
        found.append(h2)
    return True
u.EnumWindows(EP(cb2), 0)
print('POPUP VISIBLE' if found else 'NO_POPUP')
u.SetWindowPos(hwnd, -2, 0, 0, 0, 0, 3)
