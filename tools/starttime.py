import subprocess, time, ctypes, ctypes.wintypes, sys
user32 = ctypes.windll.user32
WNDENUMPROC = ctypes.WINFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)

def find_window(pid):
    found = []
    def cb(h, extra):
        if user32.IsWindowVisible(h):
            wpid = ctypes.wintypes.DWORD()
            user32.GetWindowThreadProcessId(h, ctypes.byref(wpid))
            if wpid.value == pid and user32.GetWindowTextLengthW(h) > 0:
                found.append(h)
        return True
    user32.EnumWindows(WNDENUMPROC(cb), 0)
    return found[0] if found else 0

times = []
for i in range(4):
    t0 = time.perf_counter()
    p = subprocess.Popen(['out/DTS-HD_Encoder.exe'])
    deadline = time.perf_counter() + 10
    hwnd = 0
    while time.perf_counter() < deadline:
        hwnd = find_window(p.pid)
        if hwnd: break
        time.sleep(0.005)
    t1 = time.perf_counter()
    if hwnd: times.append(t1 - t0)
    subprocess.run(['taskkill', '/F', '/PID', str(p.pid)], capture_output=True)
    time.sleep(0.6)
print('启动到窗口可见:', ['%.0fms' % (t*1000) for t in times])
