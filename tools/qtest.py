import io, os, subprocess, time, sys

ROOT = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C'
BS = chr(92)
TW = 'D:' + BS + 'tw' + BS

seednames = ['movie_L.wav', 'movie_R.wav', 'movie_C.wav', 'movie_LFE.wav',
             'movie_Lss.wav', 'movie_Rss.wav', 'movie_Lsr.wav', 'movie_Rsr.wav']
seedlines = [TW + n for n in seednames]
io.open('D:/tw/seed.txt', 'w', encoding='ascii', newline='\n').write('\n'.join(seedlines) + '\n')

env = dict(os.environ)
env['DTS_SEED'] = 'D:/tw/seed.txt'
env['DTS_SEED_OUT'] = 'D:/tw/qtest.dtshd'
env['DTS_AUTO_START'] = '1'
env['DTS_PAGE'] = '0'
env['DTS_LOGFILE'] = 'D:/tw/enclog.txt'

outp = 'D:/tw/qtest.dtshd'
if os.path.exists(outp):
    os.remove(outp)
if os.path.exists('D:/tw/enclog.txt'):
    os.remove('D:/tw/enclog.txt')

subprocess.Popen(['out/DTS-HD_Encoder.exe'], env=env, cwd=ROOT,
                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(4)
r = subprocess.run(['powershell', '-ExecutionPolicy', 'Bypass', '-File', 'tools/pwcap.ps1',
                    '-Out', 'shots/enc_progress.png'], cwd=ROOT, capture_output=True, text=True)
print('mid:', r.stdout.strip())
time.sleep(8)
subprocess.run(['taskkill', '/IM', 'DTS-HD_Encoder.exe', '/F'], capture_output=True)
ok = os.path.exists(outp)
print('output:', ok, os.path.getsize(outp) if ok else 0)
if os.path.exists('D:/tw/enclog.txt'):
    lines = io.open('D:/tw/enclog.txt', encoding='utf-8', errors='replace').read().strip().split('\n')
    print('--- log tail ---')
    for ln in lines[-8:]:
        print(ln)
