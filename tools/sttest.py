import io, os, subprocess, time, sys

ROOT = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C'

def seed(lines, path='D:/tw/stseed_t.txt'):
    io.open(path, 'w', encoding='ascii', newline='\n').write('\n'.join(lines) + '\n')

def run(act, seedlines, wait=8, shot=None):
    sp = 'D:/tw/stseed_t.txt'
    seed(seedlines, sp)
    env = dict(os.environ)
    env['DTS_PAGE'] = '1'
    env['DTS_SEED_TF'] = sp
    env['DTS_ST_ACT'] = act
    env['DTS_STLOGFILE'] = 'D:/tw/stlog.txt'
    subprocess.Popen(['out/DTS-HD_Encoder.exe'], env=env, cwd=ROOT,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(wait)
    if shot:
        r = subprocess.run(['powershell', '-ExecutionPolicy', 'Bypass', '-File',
                            'tools/pwcap.ps1', '-Out', shot], cwd=ROOT, capture_output=True, text=True)
        print('cap:', r.stdout.strip())
    subprocess.run(['taskkill', '/IM', 'DTS-HD_Encoder.exe', '/F'], capture_output=True)
    time.sleep(0.5)

def check(path):
    ok = os.path.exists(path)
    return ok, (os.path.getsize(path) if ok else 0)

TAB = '\t'
TW = 'D:' + chr(92) + 'tw' + chr(92)

def P(name):
    return TW + name

if __name__ == '__main__':
    which = sys.argv[1] if len(sys.argv) > 1 else 'join'
    if which == 'join':
        if os.path.exists(P('joined.dtshd')):
            os.remove(P('joined.dtshd'))
        run('join', ['42' + TAB + P('s1.dtshd'), '43' + TAB + P('s2.dtshd'), '44' + TAB + P('joined.dtshd')],
            shot='shots/st_join.png')
        print('join:', *check(P('joined.dtshd')))
    elif which == 'sil':
        if os.path.exists(P('sil.dtshd')):
            os.remove(P('sil.dtshd'))
        run('sil', ['49' + TAB + P('out.dtshd'), '50' + TAB + '00:00:01:00', '51' + TAB + '00:00:00:00',
                    '52' + TAB + '00:00:00:00', '53' + TAB + P('sil.dtshd')], shot='shots/st_sil.png')
        print('sil:', *check(P('sil.dtshd')))
    elif which == 'restripe':
        run('restripe', ['54' + TAB + P('out.dtshd'), '55' + TAB + '00:00:00:00'], shot='shots/st_re.png')
        print('restripe shot taken')
    elif which == 'meta':
        run('meta', ['56' + TAB + P('out.dtshd'), '57' + TAB + '00:00:00:00', '58' + TAB + '0'], shot='shots/st_meta.png')
        print('meta shot taken')
    elif which == 'pbr':
        run('pbr', ['60' + TAB + P('out.dtshd')], shot='shots/st_pbr.png', wait=12)
        print('pbr shot taken')
