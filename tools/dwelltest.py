import ctypes, os, subprocess, time, sys

u = ctypes.windll.user32
LOGP = 'D:/tw/tiplog.txt'

def read_log():
    try:
        return open(LOGP, encoding='utf-8', errors='replace').read()
    except OSError:
        return ''

def find_main_window(pid):
    import ctypes.wintypes as wt
    result = []
    EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
    def cb(hwnd, lp):
        p = wt.DWORD()
        u.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid and u.IsWindowVisible(hwnd) and u.GetWindowTextLengthW(hwnd) > 0:
            result.append(hwnd)
        return True
    u.EnumWindows(EnumWindowsProc(cb), 0)
    return result[0] if result else None

# clean + launch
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

hwnd = find_main_window(proc.pid)
if not hwnd:
    print('no window'); sys.exit(1)

# normalize position
u.ShowWindow(hwnd, 9)
time.sleep(0.3)
u.MoveWindow(hwnd, 0, 0, 2210, 1250, True)
u.SetWindowPos(hwnd, -1, 0, 0, 0, 0, 3)  # topmost
time.sleep(0.8)

# mark log position
base = len(read_log())
print('log baseline', base)

# sweep rows until a text hit, then dwell
hit = None
for ly in (117, 160, 200, 57, 330):
    lx = 100
    while lx <= 1200:
        sx = int(7 + lx * 1.75); sy = int(ly * 1.75)
        u.SetCursorPos(sx, sy)
        time.sleep(0.09)
        new = read_log()[base:]
        for line in new.splitlines():
            if line.startswith('hover') and 'text=(null)' not in line:
                hit = (lx, ly, line)
                break
        if hit:
            break
        lx += 25
    if hit:
        break

if not hit:
    print('NO_TEXT_HIT anywhere')
    u.SetWindowPos(hwnd, -2, 0, 0, 0, 0, 3)
    sys.exit(1)

print('HIT at logical', hit[0], hit[1], '->', hit[2][:80])
# dwell exactly here
sx = int(7 + hit[0] * 1.75); sy = int(hit[1] * 1.75)
u.SetCursorPos(sx, sy)
mark = len(read_log())
time.sleep(2.0)
tail = read_log()[mark:]
print('--- during dwell:')
interesting = [l for l in tail.splitlines() if 'timer' in l or 'show' in l]
if interesting:
    for l in interesting[:10]:
        print(' ', l[:100])
else:
    nl = tail.count('hover')
    print(f'  no timer/show lines; {nl} hover lines during dwell')
u.SetWindowPos(hwnd, -2, 0, 0, 0, 0, 3)
print('done')
