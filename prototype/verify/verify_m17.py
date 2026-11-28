"""Milestone 17 checks: MusicXML export (menu, dialog, save panel; bars, rhythm with exact
tuplets, pitches, clefs, keys, chords, voices, glides; MuseScore converts the files).
Run from prototype/: python3 verify/verify_m17.py

Needs Accessibility and Screen Recording permission for the terminal. Don't touch the mouse or
keyboard while it runs. Screenshots: verify/out/m17/*.png. ONLY=2,4 runs selected criteria;
"""
import atexit, json, os, subprocess, sys, time
import numpy as np

sys.path.insert(0, os.path.dirname(__file__))
import m3session  # noqa: E402
import m4util  # noqa: E402
from m4util import Session, build_driver, check, results, DOMAIN  # noqa: E402
from gen_test_audio_m2 import write_float_wav  # noqa: E402

OUT = 'verify/out/m17'
os.makedirs(OUT, exist_ok=True)
m3session.OUT = m4util.OUT = OUT
DRIVER = m3session.DRIVER = f'{OUT}/inputdriver'
AUDIO = os.path.abspath(f'{OUT}/audio')
ONLY = set(os.environ.get('ONLY', '').split(',')) - {''}
SR = 44100
KEYS = ['timeOrientation', 'followPlayhead', 'mainPaneMode', 'showBeats', 'gridKind', 'gridStraight', 'harmonics', 'exportClef', 'exportFifths']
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
rng = np.random.default_rng(17)
AUDIO_PATH = f'{AUDIO}/notes.wav'
t = np.arange(SR * 20) / SR
sig = 0.2 * np.sin(2 * np.pi * 440 * t) + 0.005 * rng.standard_normal(len(t))
write_float_wav(AUDIO_PATH, sig.astype(np.float32)[:, None], SR)
SIDE = AUDIO_PATH + '.session.json'
import xml.etree.ElementTree as ET  # noqa: E402
from fractions import Fraction as F  # noqa: E402

MSCORE = '/Applications/MuseScore 4.app/Contents/MacOS/mscore'
XML = os.path.abspath(f'{OUT}/xml')
os.makedirs(XML, exist_ok=True)


def beat(k, ts=None, first='auto'):
    d = {'sample': 22050 * (k + 1), 'firstBeat': first}  # 0.5 s apart from 0.5 s
    if ts:
        d['timeSignature'] = ts
    return d


def note(p0, p1, s, e):
    """A note from beat position s to e (fractions as strings)."""
    def loc(x, p):
        x = F(x)
        i = x.numerator // x.denominator
        t = x - i
        return {'beat': i, 'tau': f'{t.numerator}/{t.denominator}', 'pitch': p}
    return {'start': loc(s, p0), 'end': loc(e, p1)}


def write_session(beats, notes):
    json.dump({'beats': beats, 'notes': notes}, open(SIDE, 'w'))


# Criterion 3: a pickup beat (bar 0), 4/4 from beat 1, 3/4 at beat 13, 5/8 at beat 16.
SIMPLE_BEATS = [beat(0), beat(1, first='start')] + [beat(k) for k in range(2, 30)]
SIMPLE_BEATS[13]['timeSignature'] = '3/4'
SIMPLE_BEATS[16]['timeSignature'] = '5/8'
SIMPLE = [note(67, 67, '1/2', 1), note(60, 60, 1, 2), note(62, 62, 2, 4), note(64, 64, 4, '11/2'), note(65, 65, '11/2', 6),
          note(67, 67, 13, 15), note(69, 69, '35/2', '37/2')]
PLAIN_BEATS = [beat(k, first='start' if k == 0 else 'auto') for k in range(20)]
TUPLETS = [note(60, 60, 0, '1/3'), note(62, 62, '1/3', '4/3'), note(64, 64, 2, '11/5'), note(65, 65, '11/5', 3),
           note(67, 67, 3, '19/6'), note(69, 69, '19/6', '7/2'), note(71, 71, 4, '29/7'), note(72, 72, '30/7', 5)]
PITCHES = [note(60, 60, 0, 1), note(61, 61, 1, 2), note(70, 70, 2, 3), note(59, 59, 3, 4), note(62.4, 62.4, 4, 5)]
VOICES = [note(60, 60, 0, 2), note(64, 64, 0, 2), note(67, 67, 1, 3), note(60, 64, 4, 6), note(70, 70, 6, 7)]

STEP = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def parse(path):
    """Measures: number, implicit, attributes, and per voice the notes (in order)."""
    root = ET.parse(path).getroot()
    div = None
    out = []
    time = None
    for m in root.iter('measure'):
        at = m.find('attributes')
        info = {'number': m.get('number'), 'implicit': m.get('implicit') == 'yes', 'time': None, 'clef': None, 'fifths': None,
                'voices': {}, 'backups': len(m.findall('backup')), 'tempo': None}
        if at is not None:
            if at.find('divisions') is not None:
                div = int(at.find('divisions').text)
            if at.find('key/fifths') is not None:
                info['fifths'] = int(at.find('key/fifths').text)
            if at.find('time') is not None:
                time = (int(at.find('time/beats').text), int(at.find('time/beat-type').text))
                info['time'] = time
            c = at.find('clef')
            if c is not None:
                oc = c.find('clef-octave-change')
                info['clef'] = (c.find('sign').text, int(c.find('line').text), int(oc.text) if oc is not None else 0)
        snd = m.find('sound')
        if snd is not None:
            info['tempo'] = float(snd.get('tempo'))
        info['sig'] = time
        for n in m.findall('note'):
            p = n.find('pitch')
            tm = n.find('time-modification')
            d = {'rest': n.find('rest') is not None, 'measureRest': n.find('rest') is not None and n.find('rest').get('measure') == 'yes',
                 'chord': n.find('chord') is not None, 'grace': n.find('grace') is not None,
                 'dur': F(int(n.find('duration').text), div) if n.find('duration') is not None else F(0),  # in quarters
                 'pitch': None, 'name': None,
                 'type': n.find('type').text if n.find('type') is not None else None, 'dots': len(n.findall('dot')),
                 'tm': (int(tm.find('actual-notes').text), int(tm.find('normal-notes').text)) if tm is not None else None,
                 'tieStart': any(t.get('type') == 'start' for t in n.findall('tie')),
                 'tieStop': any(t.get('type') == 'stop' for t in n.findall('tie')),
                 'tupletStart': any(t.get('type') == 'start' for t in n.findall('notations/tuplet')),
                 'tupletStop': any(t.get('type') == 'stop' for t in n.findall('notations/tuplet')),
                 'slide': [(s.get('type'), s.get('number')) for s in n.findall('notations/slide')],
                 'stem': n.find('stem').text if n.find('stem') is not None else None}
            if p is not None:
                alt = int(p.find('alter').text) if p.find('alter') is not None else 0
                st, octv = p.find('step').text, int(p.find('octave').text)
                d['pitch'] = (octv + 1) * 12 + STEP[st] + alt
                d['name'] = st + {0: '', 1: '#', -1: 'b'}[alt] + str(octv)
            info['voices'].setdefault(int(n.find('voice').text), []).append(d)
        out.append(info)
    return out


def bar_len(m):
    """Quarters in the bar's signature."""
    b, t = m['sig']
    return F(4 * b, t)


def voice_sum(notes):
    return sum((n['dur'] for n in notes if not n['chord'] and not n['grace']), F(0))


def sounding(notes):
    """(onset, pitch, total duration in quarters) of each note, tied pieces joined; chords and graces skipped."""
    out, t, cur = [], F(0), None
    for n in notes:
        if n['chord'] or n['grace']:
            continue
        if not n['rest']:
            if n['tieStop'] and cur is not None and cur[1] == n['pitch']:
                cur[2] += n['dur']
            else:
                cur = [t, n['pitch'], n['dur']]
                out.append(cur)
        t += n['dur']
    return out


class NoFront(Session):
    def bring_to_front(self):
        pass


def export(s, name, clef='treble', fifths=0):
    path = f'{XML}/{name}.musicxml'
    if os.path.exists(path):
        os.remove(path)
    s.command(f'exportxml {path} {clef} {fifths}')
    s.dump()
    return path


r = subprocess.run(['./build.sh'], capture_output=True, text=True)
check(1, 'builds', r.returncode == 0 and 'error' not in r.stdout + r.stderr, r.stdout[-400:] + r.stderr[-400:])
build_driver()
for k in KEYS:
    subprocess.run(['defaults', 'delete', DOMAIN, k], capture_output=True)
files = []


def mn(s):
    return s.state['exportDialog']


# 2. Menu, dialog, save panel.
if run(2):
    written = AUDIO_PATH[:-4] + '.musicxml'
    if os.path.exists(written):
        os.remove(written)
    write_session(PLAIN_BEATS, [])
    s = Session('menu_empty', opens=[AUDIO_PATH])
    item = mn(s)['menuItem']
    s.input('key e cmd')
    check(2, 'without notes: File → Export MusicXML… (⌘E) is disabled and ⌘E shows nothing',
          item is not None and not item['enabled'] and item['key'] == 'e' and item['cmd'] and not mn(s)['shown']
          and s.state['savePanel'] is None, json.dumps(item))
    s.quit()
    write_session(PLAIN_BEATS, TUPLETS)
    s = Session('menu', opens=[AUDIO_PATH])
    item = mn(s)['menuItem']
    s.input('key e cmd')
    for _ in range(20):  # the sheet attaches after its animation starts
        if mn(s)['sheet']:
            break
        time.sleep(0.1)
        s.dump()
    d = mn(s)
    check(2, 'with notes: the item is enabled; ⌘E shows the dialog (a sheet) with 4 clefs and 15 keys, defaults Treble and C/Am',
          item['enabled'] and d['shown'] and d['sheet']
          and d['clefOptions'] == ['Treble', 'Treble 8va bassa', 'Bass', 'Bass 8va bassa'] and len(d['keyOptions']) == 15
          and d['keyOptions'][0] == 'C♭/A♭m' and d['keyOptions'][7] == 'C/Am' and d['keyOptions'][14] == 'C♯/A♯m'
          and d['clef'] == 'treble' and d['key'] == 'C/Am', json.dumps(d))
    s.command('exportdialog clef bass8vb')
    s.command('exportdialog key -3')
    s.dump()
    s.snapshot('dialog')
    s.input('key escape')
    check(2, 'Escape (Cancel) closes the dialog, no save panel, nothing written',
          not mn(s)['shown'] and s.state['savePanel'] is None and not os.path.exists(written), '')
    s.input('key e cmd')
    s.input('sleep 400')
    s.input('key return')
    s.input('sleep 800')
    sp = s.state['savePanel']
    check(2, 'OK (Return) opens the save panel: notes.musicxml in the audio file\'s folder',
          sp is not None and sp['shown'] and sp['name'] == 'notes.musicxml'
          and os.path.realpath(sp['directory']) == os.path.realpath(AUDIO), json.dumps(sp))
    s.snapshot('save_panel')
    s.input('key escape')
    s.input('sleep 600')
    check(2, 'Cancel in the save panel writes nothing', s.state['savePanel'] is None and not os.path.exists(written), '')
    s.input('key e cmd', 'sleep 400', 'key return', 'sleep 800', 'key return', 'sleep 800')
    ok = os.path.exists(written)
    m = parse(written) if ok else []
    check(2, 'Save writes the file with the chosen clef (Bass 8va bassa) and key (E♭/Cm: −3)',
          ok and m[0]['clef'] == ('F', 4, -1) and m[0]['fifths'] == -3 and s.state['savePanel'] is None,
          json.dumps(m[0]['clef'] if m else None))
    if ok:
        files.append(written)
    s.quit()
    s = NoFront('menu_relaunch', opens=[AUDIO_PATH])
    s.command('exportdialog open')
    s.dump()
    check(2, 'after a relaunch the dialog shows the last choices', mn(s)['shown'] and mn(s)['clef'] == 'bass8vb' and mn(s)['fifths'] == -3,
          json.dumps(mn(s)))
    s.quit()

# 3. Bars and simple rhythm.
if run(3) or run(7):
    write_session(SIMPLE_BEATS, SIMPLE)
    s = NoFront('simple', opens=[AUDIO_PATH])
    p = export(s, 'simple')
    files.append(p)
    s.quit()
if run(3):
    ms = parse(p)
    check(3, 'bars 0 … 5; bar 0 (the pickup beat) is an implicit measure', [m['number'] for m in ms] == ['0', '1', '2', '3', '4', '5']
          and ms[0]['implicit'] and not any(m['implicit'] for m in ms[1:]), str([(m['number'], m['implicit']) for m in ms]))
    lens = [F(1)] + [bar_len(m) for m in ms[1:]]
    sums = [voice_sum(v) for m in ms for v in m['voices'].values()]
    check(3, 'each bar sums to its length (pickup 1 quarter; 4/4, 3/4, 5/8 = 2½ quarters)',
          sums == lens and lens[-1] == F(5, 2), str(sums))
    check(3, '<time> 4/4 in bar 0, 3/4 in bar 4, 5/8 in bar 5, nowhere else',
          [m['time'] for m in ms] == [(4, 4), None, None, None, (3, 4), (5, 8)], str([m['time'] for m in ms]))
    v = [m['voices'][1] for m in ms]
    check(3, 'the pickup: an eighth rest and G4 at ½ beat',
          sounding(v[0]) == [[F(1, 2), 67, F(1, 2)]] and v[0][0]['rest'], str(sounding(v[0])))
    check(3, 'bar 1: quarter C4, half D4, E4 tied over the bar line to an eighth in bar 2 (1½ quarters in all)',
          [(n['type'], n['dots']) for n in v[1]] == [('quarter', 0), ('half', 0), ('quarter', 0)] and v[1][2]['tieStart']
          and v[2][0]['tieStop'] and v[2][0]['pitch'] == 64 and v[1][2]['dur'] + v[2][0]['dur'] == F(3, 2),
          str([(n['type'], n['dots'], n['tieStart'], n['tieStop']) for n in v[1] + v[2]]))
    check(3, 'bar 2: E (end), F4 eighth, a dotted half rest; bar 3 empty: a whole-bar rest',
          [(n['type'], n['dots'], n['rest']) for n in v[2]] == [('eighth', 0, False), ('eighth', 0, False), ('half', 1, True)]
          and len(v[3]) == 1 and v[3][0]['measureRest'] and v[3][0]['dur'] == 4, '')
    check(3, 'bar 4 (3/4): half G4, quarter rest', [(n['type'], n['rest']) for n in v[4]] == [('half', False), ('quarter', True)], '')
    a = sounding(v[5])
    check(3, 'bar 5 (5/8): A4 from 1½ quarters, ½ of the beat after it + ½ of the short (eighth) last beat = ¾ quarter',
          a == [[F(3, 2), 69, F(3, 4)]], str(a))
    check(3, 'a playback tempo per bar (120 for the 0.5 s quarters; 5/8: 1.5 s for 2½ quarters = 100)',
          [m['tempo'] for m in ms[1:5]] == [120.0] * 4 and ms[5]['tempo'] == 100.0, str([m['tempo'] for m in ms]))

# 4. Tuplets.
if run(4) or run(7):
    write_session(PLAIN_BEATS, TUPLETS)
    s = NoFront('tuplets', opens=[AUDIO_PATH])
    p = export(s, 'tuplets')
    files.append(p)
    s.quit()
if run(4):
    ms = parse(p)
    v1, v2 = ms[0]['voices'][1], ms[1]['voices'][1]
    snd = sounding(v1) + [[x[0] + 4, x[1], x[2]] for x in sounding(v2)]
    want = [(0, 60, F(1, 3)), (F(1, 3), 62, F(1)), (2, 64, F(1, 5)), (F(11, 5), 65, F(4, 5)), (3, 67, F(1, 6)),
            (F(19, 6), 69, F(1, 3)), (4, 71, F(1, 7)), (F(30, 7), 72, F(5, 7))]
    check(4, 'onsets and lengths exact (quarters): ⅓, 1 (tied over the beat), ⅕, ⅘, ⅙, ⅓, ⅐, 5/7',
          [tuple(x) for x in snd] == [(F(a), b, c) for a, b, c in want], str(snd))
    tm = [(n['name'], n['type'], n['tm']) for n in v1 + v2 if not n['rest']]
    check(4, 'tuplets 3:2 (eighths), 5:4 (16ths), 3:2 (16ths), 7:4 (16ths) with the right note types',
          tm == [('C4', 'eighth', (3, 2)), ('D4', 'quarter', (3, 2)), ('D4', 'eighth', (3, 2)), ('E4', '16th', (5, 4)),
                 ('F4', 'quarter', (5, 4)), ('G4', '16th', (3, 2)), ('A4', 'eighth', (3, 2)), ('B4', '16th', (7, 4)),
                 ('C5', 'quarter', (7, 4)), ('C5', '16th', (7, 4))], str(tm))
    starts = sum(n['tupletStart'] for n in v1 + v2)
    stops = sum(n['tupletStop'] for n in v1 + v2)
    order = ''.join('[' * n['tupletStart'] + ']' * n['tupletStop'] for n in v1 + v2)
    check(4, 'one bracket per tuplet beat (5), each started and stopped in order', starts == 5 and stops == 5 and order == '[][][][][]',
          order)
    d = [n for n in v1 if n['pitch'] == 62]
    check(4, 'D4 (⅓ → 1⅓) split at the beat: ⅔ + ⅓, tied', len(d) == 2 and d[0]['dur'] == F(2, 3) and d[1]['dur'] == F(1, 3)
          and d[0]['tieStart'] and d[1]['tieStop'], str([(x['dur'], x['tieStart'], x['tieStop']) for x in d]))
    check(4, 'each bar sums to 4 quarters', voice_sum(v1) == 4 and voice_sum(v2) == 4, f'{voice_sum(v1)} {voice_sum(v2)}')

# 5. Pitches, clefs, keys.
if run(5):
    write_session(PLAIN_BEATS, PITCHES)
    s = NoFront('pitches', opens=[AUDIO_PATH])
    pg, pf = export(s, 'pitches_G', fifths=1), export(s, 'pitches_F', fifths=-1)
    clefs = {c: export(s, f'clef_{c}', clef=c) for c in ('treble', 'treble8vb', 'bass', 'bass8vb')}
    keys = {f: export(s, f'key_{f}', fifths=f) for f in range(-7, 8)}
    s.quit()
    files += [pg, pf] + list(clefs.values()) + list(keys.values())
    names = [[n['name'] for n in parse(x)[0]['voices'][1] if not n['rest']] for x in (pg, pf)]
    check(5, 'G major: C4 C#4 A#4 B3 (and 62.4 → D4); F major: C4 Db4 Bb4 B3 D4',
          names == [['C4', 'C#4', 'A#4', 'B3'], ['C4', 'Db4', 'Bb4', 'B3']] and
          [n['name'] for n in parse(pg)[1]['voices'][1] if not n['rest']] == ['D4'], str(names))
    cl = {c: (parse(x)[0]['clef'], [n['pitch'] for m in parse(x) for n in m['voices'][1] if not n['rest']]) for c, x in clefs.items()}
    check(5, 'clefs: G2, G2 −1, F4, F4 −1; the pitches the same with every clef',
          [cl[c][0] for c in ('treble', 'treble8vb', 'bass', 'bass8vb')] == [('G', 2, 0), ('G', 2, -1), ('F', 4, 0), ('F', 4, -1)]
          and all(v[1] == [60, 61, 70, 59, 62] for v in cl.values()), json.dumps(cl))
    check(5, '<fifths> −7 … 7 for C♭/A♭m … C♯/A♯m', [parse(keys[f])[0]['fifths'] for f in range(-7, 8)] == list(range(-7, 8)), '')

# 6. Chords, voices, glides.
if run(6) or run(7):
    write_session(PLAIN_BEATS, VOICES)
    s = NoFront('voices', opens=[AUDIO_PATH])
    p = export(s, 'voices')
    files.append(p)
    s.quit()
if run(6):
    ms = parse(p)
    v1, v2 = ms[0]['voices'][1], ms[0]['voices'].get(2, [])
    check(6, 'bar 1: C4+E4 (same span) a chord in voice 1, stems up',
          v1[0]['pitch'] == 60 and v1[1]['chord'] and v1[1]['pitch'] == 64 and v1[0]['type'] == 'half'
          and v1[0]['stem'] == 'up' and v1[1]['stem'] == 'up', str(v1[:2]))
    check(6, 'G4 (overlapping, another span) in voice 2 with rests around it, stem down, after a <backup>',
          sounding(v2) == [[1, 67, 2]] and v2[1]['stem'] == 'down' and ms[0]['backups'] == 1, str(sounding(v2)))
    check(6, 'each voice sums to the bar', voice_sum(v1) == 4 and voice_sum(v2) == 4, f'{voice_sum(v1)} {voice_sum(v2)}')
    w = ms[1]['voices'][1]
    check(6, 'bar 2: the glide C4 → E4: a half C4 with a slide start, then a grace E4 with the slide stop; no voice 2',
          w[0]['pitch'] == 60 and w[0]['slide'] == [('start', '1')] and w[1]['grace'] and w[1]['pitch'] == 64
          and w[1]['slide'] == [('stop', '1')] and list(ms[1]['voices']) == [1] and w[2]['name'] == 'A#4',
          str([(n['name'], n['grace'], n['slide']) for n in w]))

# 7. MuseScore converts every file; PNGs of the criteria 3, 4 and 6 files.
if run(7) and files:
    bad = []
    for f in files:
        base = os.path.splitext(os.path.basename(f))[0]
        out = f'{OUT}/mscore_{base}.' + ('png' if base in ('simple', 'tuplets', 'voices') else 'pdf')
        r = subprocess.run([MSCORE, '-o', out, f], capture_output=True, text=True, timeout=180)
        made = os.path.exists(out) or os.path.exists(out.replace('.png', '-1.png'))
        if r.returncode != 0 or not made:
            bad.append((base, r.returncode, r.stderr[-200:]))
    check(7, f'MuseScore converts all {len(files)} exported files without error', bad == [], str(bad))

print(f'{sum(results)}/{len(results)} passed')
