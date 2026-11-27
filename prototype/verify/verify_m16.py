"""Milestone 16 checks: editing notes along time with the handles (start / end handles snap to
grid points or their own location, swap past each other; the middle handle moves the whole note).
Run from prototype/: python3 verify/verify_m16.py

Needs Accessibility and Screen Recording permission for the terminal. Don't touch the mouse or
keyboard while it runs. Screenshots: verify/out/m16/*.png. ONLY=2,4 runs selected criteria;
ORIENT=horizontal runs one orientation.
"""
import atexit, json, os, subprocess, sys
import numpy as np

sys.path.insert(0, os.path.dirname(__file__))
import m3session  # noqa: E402
import m4util  # noqa: E402
from m4util import Session, build_driver, check, results, DOMAIN  # noqa: E402
from gen_test_audio_m2 import write_float_wav  # noqa: E402

OUT = 'verify/out/m16'
os.makedirs(OUT, exist_ok=True)
m3session.OUT = m4util.OUT = OUT
DRIVER = m3session.DRIVER = f'{OUT}/inputdriver'
AUDIO = os.path.abspath(f'{OUT}/audio')
ONLY = set(os.environ.get('ONLY', '').split(',')) - {''}
ORIENTATIONS = tuple(os.environ.get('ORIENT', 'horizontal,vertical').split(','))
SR = 44100
KEYS = ['timeOrientation', 'followPlayhead', 'mainPaneMode', 'showBeats', 'gridKind', 'gridStraight', 'harmonics']
LOWEST = 21
PPS = 14


def run(c):
    return not ONLY or str(c) in ONLY


def kill_leftovers():
    subprocess.run(['pkill', '-f', '^build/TranscribeAndPractice[.]app/'], capture_output=True)


saved = {}
for k in KEYS:
    r = subprocess.run(['defaults', 'read-type', DOMAIN, k], capture_output=True, text=True)
    v = subprocess.run(['defaults', 'read', DOMAIN, k], capture_output=True, text=True)
    if r.returncode == 0 and v.returncode == 0:
        saved[k] = (r.stdout.strip().split()[-1], v.stdout.strip())


def restore_defaults():
    for k in KEYS:
        subprocess.run(['defaults', 'delete', DOMAIN, k], capture_output=True)
        if k in saved:
            kind, v = saved[k]
            flag = {'boolean': '-bool', 'integer': '-int', 'float': '-float'}.get(kind, '-string')
            if flag == '-bool':
                v = 'true' if v == '1' else 'false'
            subprocess.run(['defaults', 'write', DOMAIN, k, flag, v], capture_output=True)


kill_leftovers()
atexit.register(kill_leftovers)
atexit.register(restore_defaults)

os.makedirs(AUDIO, exist_ok=True)
rng = np.random.default_rng(16)
AUDIO_PATH = f'{AUDIO}/notes.wav'
t = np.arange(SR * 20) / SR
sig = 0.2 * np.sin(2 * np.pi * 440 * t) + 0.005 * rng.standard_normal(len(t))
write_float_wav(AUDIO_PATH, sig.astype(np.float32)[:, None], SR)
SIDE = AUDIO_PATH + '.session.json'
from fractions import Fraction as Fr  # noqa: E402

UNIFORM = [0.5 + 0.5 * k for k in range(38)]  # last beat: 19 s
# A tempo change: beats 12 … 21 0.25 s apart.
TEMPO = [0.5 + 0.5 * k for k in range(12)] + [6.25 + 0.25 * k for k in range(10)] + [9.0 + 0.5 * k for k in range(16)]


def write_session(notes, times=UNIFORM):
    json.dump({'beats': [{'sample': int(round(tm * SR)), 'firstBeat': 'auto'} for tm in times], 'notes': notes}, open(SIDE, 'w'))


def saved_notes():
    return json.load(open(SIDE))['notes']


def note(b0, p0, b1, p1, t0='0/1', t1='0/1'):
    return {'start': {'beat': b0, 'tau': t0, 'pitch': p0}, 'end': {'beat': b1, 'tau': t1, 'pitch': p1}}


def fpos(pt):
    """Beat position of a dumped / stored point."""
    return pt['beat'] + Fr(pt['tau'])


def fr(x):
    """A Fraction as the stored (beat, tau)."""
    b = int(x // 1)
    t = x - b
    return b, f'{t.numerator}/{t.denominator}'


def P(xy):
    return f'{xy[0]:.1f} {xy[1]:.1f}'


def session(name, o, view):
    s = Session(name, opens=[AUDIO_PATH], orientation=o)
    s.command('resize 1000,700')
    s.command('follow off')
    s.command('mode spectrogram')
    s.command('beats on')
    s.command('grid straight 8')  # grid points at the beats and halfway between them
    s.command('harmonics 1')
    s.command(f'view {view}')
    s.command('playhead 1')
    s.dump()
    return s


r = subprocess.run(['./build.sh'], capture_output=True, text=True)
check(1, 'builds', r.returncode == 0 and 'error' not in r.stdout + r.stderr, r.stdout[-400:] + r.stderr[-400:])
build_driver()
for k in KEYS:
    subprocess.run(['defaults', 'delete', DOMAIN, k], capture_output=True)

# The editing session (uniform beats, 0.5 s apart from 0.5 s).
EDIT = [
    note(6, 60, 10, 60, '1/3'),           # T: 6⅓ … 10 (3.67–5.5 s), start off the grid
    note(14, 58, 14, 58, '0/1', '1/8'),   # S: an ellipse at 7.5 s
    note(16, 55, 16, 55, '0/1', '5/8'),   # D: ⅝ beat at 8.5 s: one handle
]

for o in ORIENTATIONS:
    hz = o == 'horizontal'

    def main(s):
        return s.state['waveforms']['main']

    def notes_of(s):
        return main(s)['notes']

    def sel(s):
        return main(s)['selectedNotes']

    def scr(s, p):
        fv = s.state['screenFrames']['main']
        return fv['x'] + p[0], fv['y'] + p[1]

    def time_at(s, p):
        v0, v1 = s.view()
        return v0 + (p[0] if hz else p[1]) / s.length('main') * (v1 - v0)

    def axis_of(s, tm):
        v0, v1 = s.view()
        return (tm - v0) / (v1 - v0) * s.length('main')

    def pos_at(times, tm):
        """Fractional beat position of a time."""
        for i in range(len(times) - 1):
            if tm < times[i + 1]:
                return i + (tm - times[i]) / (times[i + 1] - times[i])
        return len(times) - 1

    def time_of_pos(times, p):
        i = min(int(p), len(times) - 2)
        return times[i] + (p - i) * (times[i + 1] - times[i])

    def shifted(s, times, h, dpos, semis=0):
        """The view point `dpos` beat positions (from the point's own position) and `semis` up from h."""
        p0 = pos_at(times, time_at(s, h))
        da = axis_of(s, time_of_pos(times, p0 + dpos)) - axis_of(s, time_of_pos(times, p0))
        dc = semis * PPS
        return (h[0] + da, h[1] - dc) if hz else (h[0] + dc, h[1] + da)

    def handles(s, i):
        return notes_of(s)[i]['shape']['handles']

    def drag(s, h, *targets):
        s.input(f'down {P(scr(s, h))}', *[f'dragto {P(scr(s, t))}' for t in targets])

    def up(s, t):
        s.input(f'up {P(scr(s, t))}')

    def pts(n):
        return (fpos(n['start']), n['start']['pitch'], fpos(n['end']), n['end']['pitch'])

    def he(s):
        return main(s)['handleEdit']

    EDIT_VIEW = '2,10' if hz else '2,12'
    need_edit = run(2) or run(3) or run(5) or run(6) or run(7)
    if need_edit:
        write_session(EDIT)
        s = session(f'{o}_edit', o, EDIT_VIEW)
        T0 = pts(notes_of(s)[0])

    # 2. Start and end handles along time.
    if run(2) or run(3) or run(6) or run(7):
        h = handles(s, 0)[0]
        seq = [(Fr(7, 10) + Fr(1, 30), Fr(7)), (Fr(32, 30), Fr(15, 2)), (Fr(1, 15), Fr(19, 3)), (Fr(4, 30) - Fr(1, 60), Fr(13, 2))]
        # (offset → expected start): 7.1 → 7; 7.4 → 7.5; 6.4 → its own 6⅓; 6.45 → 6.5
        got = []
        first = True
        for d, want in seq:
            t = shifted(s, UNIFORM, h, float(d))
            if first:
                drag(s, h, t)
                first = False
            else:
                s.input(f'dragto {P(scr(s, t))}')
            n = notes_of(s)[0]
            got.append((fpos(n['start']), want, n['end'] == notes_of(s)[0]['end'] and fpos(n['end']) == 10 and n['start']['pitch'] == 60
                        and n['end']['pitch'] == 60))
        if run(2):
            check(2, f'{o}: the start handle along time: on grid points (the nearer one) or back on its own τ 1/3; the end and pitches stay',
                  all(a == b and k for a, b, k in got), str([(str(a), str(b), k) for a, b, k in got]))
        if run(7):
            s.snapshot('start_handle_drag')
        others = [pts(n) for n in notes_of(s)[1:]]
        t = shifted(s, UNIFORM, h, 0.6, 2)
        s.input(f'dragto {P(scr(s, t))}')
        up(s, t)
        if run(2):
            check(2, f'{o}: along time and 2 semitones up in one drag: start at 7 with pitch 62; saved; the other notes stay',
                  saved_notes()[0] == note(7, 62, 10, 60) and [pts(n) for n in notes_of(s)[1:]] == others and sel(s) == [0],
                  json.dumps(saved_notes()[0]))
        h = handles(s, 0)[2]
        t = shifted(s, UNIFORM, h, 0.3, -1)
        drag(s, h, t)
        if run(7):
            s.snapshot('end_handle_drag')
        up(s, t)
        if run(2):
            check(2, f'{o}: the end handle +0.3 beats and 1 semitone down: end at 10½ (the nearer grid point), pitch 59; saved',
                  saved_notes()[0] == note(7, 62, 10, 59, '0/1', '1/2'), json.dumps(saved_notes()[0]))

    # 3. Swapping and coinciding (T: 7 @62 … 10½ @59).
    if run(3) or run(7):
        h = handles(s, 0)[0]
        t1 = shifted(s, UNIFORM, h, 4.3)
        drag(s, h, t1)
        a = pts(notes_of(s)[0]), he(s)
        if run(7):
            s.snapshot('swapped')
        t2 = shifted(s, UNIFORM, h, 3.5)
        s.input(f'dragto {P(scr(s, t2))}')
        b = pts(notes_of(s)[0])
        t3 = shifted(s, UNIFORM, h, 0.6)
        s.input(f'dragto {P(scr(s, t3))}')
        c = pts(notes_of(s)[0]), he(s)
        s.input('key escape')
        up(s, t3)
    if run(3):
        check(3, f'{o}: the start dragged past the end: the old end (10½ @59) is the start, the dragged point the end (11½ @62)',
              a[0] == (Fr(21, 2), 59, Fr(23, 2), 62) and a[1]['dragged'] == 'end', f'{a}')
        check(3, f'{o}: the pointer exactly at the other point: the dragged point on a neighbouring grid point, not on 10½',
              b[2] == Fr(21, 2) and b[3] == 59 and b[0] in (Fr(10), Fr(11)) or b[0] == Fr(21, 2) and b[1] == 59 and b[2] == Fr(11),
              str(b))
        check(3, f'{o}: and back: start 7½ @62, end 10½ @59 again', c[0] == (Fr(15, 2), 62, Fr(21, 2), 59) and c[1]['dragged'] == 'start',
              f'{c}')

    # 6a. Escape mid-drag restores.
    if run(6):
        before = saved_notes()
        n0 = pts(notes_of(s)[0])
        h = handles(s, 0)[2]
        t = shifted(s, UNIFORM, h, 1.0, 2)
        drag(s, h, t)
        moved = pts(notes_of(s)[0])
        s.input('key escape')
        back = pts(notes_of(s)[0])
        up(s, t)
        check(6, f'{o}: Escape mid-drag (end handle) restores the location and the pitch',
              moved != n0 and back == n0 and saved_notes() == before and he(s) is None, f'{moved} {back}')
        h = handles(s, 0)[1]
        t = shifted(s, UNIFORM, h, -1.5, 3)
        drag(s, h, t)
        moved = pts(notes_of(s)[0])
        s.input('key escape')
        back = pts(notes_of(s)[0])
        up(s, t)
        check(6, f'{o}: Escape mid-drag (middle handle) restores the locations and the pitches',
              moved == (n0[0] - Fr(3, 2), n0[1] + 3, n0[2] - Fr(3, 2), n0[3] + 3) and back == n0 and saved_notes() == before,
              f'{moved} {back}')

    # 5. Short notes and ellipses (S, D).
    if run(5) or run(6) or run(7):
        S = notes_of(s)[1]
        eb = S['shape']['ellipseBox']
        hs = S['shape']['handles']
        centre = (eb[0] + eb[2] / 2, eb[1] + eb[3] / 2)
        s.input(f'move {P(scr(s, hs[0] if hs else centre))}')
        if run(7):
            s.snapshot('ellipse_handle')
        if run(5):
            check(5, f'{o}: the ellipse shows one handle at its centre, the open hand over it',
                  len(hs) == 1 and abs(hs[0][0] - centre[0]) < 0.01 and abs(hs[0][1] - centre[1]) < 0.01
                  and main(s)['cursor'] == 'openHand', f'{hs} {centre} {main(s)["cursor"]}')
            check(5, f'{o}: the short note shows only the middle handle', len(handles(s, 2)) == 1, str(handles(s, 2)))
        h = hs[0]
        t = shifted(s, UNIFORM, h, 1.0, 2)
        drag(s, h, t)
        mid = he(s)
        up(s, t)
        h = handles(s, 2)[0]
        t = shifted(s, UNIFORM, h, 0.5, -1)
        drag(s, h, t)
        if run(7):
            s.snapshot('short_move')
        up(s, t)
        if run(5):
            check(5, f'{o}: dragging the ellipse\'s handle 1 beat later and 2 up moves the whole note (15 … 15⅛ @60); saved',
                  mid is not None and mid['kind'] == 'middle' and saved_notes()[1] == note(15, 60, 15, 60, '0/1', '1/8'),
                  json.dumps(saved_notes()[1]))
            check(5, f'{o}: the short note\'s handle ½ beat later and 1 down moves the whole note (16½ … 17⅛ @54); saved',
                  saved_notes()[2] == note(16, 54, 17, 54, '1/2', '1/8'), json.dumps(saved_notes()[2]))
    # 6b. Beats follow the moved notes: S left beat 14 (it uses 15 … 16 now).
    if run(6):
        beeps = s.state['beepCount']
        s.command('beatsel 15'); s.command('beatmenu Delete'); s.dump()
        refused = len(s.state['beats']) == 38 and s.state['beepCount'] > beeps
        s.command('beatsel 14'); s.command('beatmenu Delete'); s.dump()
        check(6, f'{o}: after moving S: beat 15 it uses now can\'t be deleted, beat 14 it left can',
              refused and len(s.state['beats']) == 37, f"{len(s.state['beats'])} {s.state['beepCount']} {beeps}")
    if need_edit:
        s.quit()

    # 4. Moving the whole note with the middle handle (beats 12 … 21 0.25 s apart).
    if run(4) or run(7):
        write_session([note(7, 55, 9, 55, '1/3')], TEMPO)  # 7⅓ … 9 (4.17–5 s): the start off the grid
        s = session(f'{o}_move', o, '3,9')
        h = handles(s, 0)[1]
        res = []
        for d, want in ((0.2, Fr(1, 6)), (0.45, Fr(1, 2)), (0.05, Fr(0)), (-0.3, Fr(-1, 3))):
            t = shifted(s, TEMPO, h, d)
            if not res:
                drag(s, h, t)
            else:
                s.input(f'dragto {P(scr(s, t))}')
            res.append((pts(notes_of(s)[0]), want, he(s)['move']))
        check(4, f'{o}: the middle handle: offsets putting the start (+⅙, −⅓) or the end (+½) on a grid point, or back (0)',
              all(p == (Fr(22, 3) + w, 55, Fr(9) + w, 55) for p, w, _ in res), str([(str(p[0]), str(p[2]), str(w), m) for p, w, m in res]))
        sec0 = notes_of(s)[0]['endTime'] - notes_of(s)[0]['startTime']
        t = shifted(s, TEMPO, h, 5.0, 2)
        s.input(f'dragto {P(scr(s, t))}')
        n = notes_of(s)[0]
        if run(7):
            s.snapshot('whole_move')
        up(s, t)
        sec1 = n['endTime'] - n['startTime']
        check(4, f'{o}: 5 beats later and 2 up into the 0.25 s stretch: 12⅓ … 14 @57, same length in beats, half in seconds; saved',
              saved_notes()[0] == note(12, 57, 14, 57, '1/3') and abs(sec1 - sec0 / 2) < 1e-6, f'{json.dumps(saved_notes()[0])} {sec0} {sec1}')
        s.quit()
    if run(4):
        write_session([note(1, 55, 3, 55), note(33, 55, 35, 55)], TEMPO)
        s = session(f'{o}_bounds_end', o, '13,18' if hz else '13,19.5')
        h = handles(s, 1)[1]
        far = (axis_of(s, 17.3), h[1]) if hz else (h[0], axis_of(s, 17.3))
        drag(s, h, far)
        n = pts(notes_of(s)[1])
        up(s, far)
        check(4, f'{o}: the pointer after the last beat: the note ends at the last beat (35 … 37)', n == (35, 55, 37, 55), str(n))
        s.quit()
        s = session(f'{o}_bounds_start', o, '0,4')
        h = handles(s, 0)[1]
        far = (axis_of(s, 0.2), h[1]) if hz else (h[0], axis_of(s, 0.2))
        drag(s, h, far)
        n = pts(notes_of(s)[0])
        up(s, far)
        check(4, f'{o}: the pointer before the first beat: the note starts at the first beat (0 … 2)', n == (0, 55, 2, 55), str(n))
        s.quit()

print(f'{sum(results)}/{len(results)} passed')
