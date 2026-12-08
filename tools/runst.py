import io, os, subprocess, time

ROOT = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C'

def seed(lines, path):
    io.open(path, 'w', encoding='ascii', newline='\n').write('\n'.join(lines) + '\n')

def run(act, seedlines, wait=8):
    sp = 'D:/tw/stseed_t.txt'
    seed(seedlines, sp)
    env = dict(os.environ)
    env['DTS_PAGE'] = '1'
    env['DTS_SEED_TF'] = sp
    env['DTS_ST_ACT'] = act
    p = subprocess.Popen(['out/DTS-HD_Encoder.exe'], env=env, cwd=ROOT,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(wait)
    subprocess.run(['taskkill', '/IM', 'DTS-HD_Encoder.exe', '/F'], capture_output=True)
    time.sleep(0.5)

def check(path):
    ok = os.path.exists(path)
    return ok, (os.path.getsize(path) if ok else 0)

# join: s1 + s2 -> joined
if os.path.exists('D:/tw/joined.dtshd'):
    os.remove('D:/tw/joined.dtshd')
run('join', ['42\tD:\\tw\\s1.dtshd', '43\tD:\\tw\\s2.dtshd', '44\tD:\\tw\\joined.dtshd'])
ok, sz = check('D:/tw/joined.dtshd')
print('join:', ok, sz)

# trim: out.dtshd 1s..2s -> trimmed
if os.path.exists('D:/tw/trimmed.dtshd'):
    os.remove('D:/tw/trimmed.dtshd')
run('trim', ['45\tD:\\tw\\out.dtshd', '46\t00:00:01:00', '47\t00:00:02:00', '48\tD:\\tw\\trimmed.dtshd'])
ok, sz = check('D:/tw/trimmed.dtshd')
print('trim:', ok, sz)

# silence: 1s head silence
if os.path.exists('D:/tw/sil.dtshd'):
    os.remove('D:/tw/sil.dtshd')
run('sil', ['49\tD:\\tw\\out.dtshd', '50\t1', '51\t0', '52\t00:00:00:00', '53\tD:\\tw\\sil.dtshd'])
ok, sz = check('D:/tw/sil.dtshd')
print('sil:', ok, sz)
