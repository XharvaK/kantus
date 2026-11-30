#!/usr/bin/env python3
"""Grade a Kantus listening pack against each song's written plan.

Usage:
    python3 scripts/listening/analyze_pack.py <pack_dir> <out_dir> [--compare <old analysis.json>]

Reads, for every song in pack_dir (written by `Kantus --render-player-pack`):
    NN_slug_plan.json   the song's plan: bars, sections, chords, meters, tempos, lanes
    NN_slug.mid         one MIDI track per lane (lane["midiTrack"]), quarter-note ticks
    NN_slug.wav         the rendered audio (loudness per bar)
Writes out_dir/analysis.json (every number) and out_dir/report.md (what to listen for).
Standard library only, so it runs the same on Windows (py) and Linux (python3).
"""
import sys, json, glob, os, re, math, statistics, collections, wave, struct, argparse

NOTE_PC = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
QUAL = [  # longest match first
    ('maj9', [0, 4, 7, 11, 2]), ('Maj9', [0, 4, 7, 11, 2]), ('maj7', [0, 4, 7, 11]), ('Maj7', [0, 4, 7, 11]),
    ('m9', [0, 3, 7, 10, 2]), ('m7', [0, 3, 7, 10]), ('7alt', [0, 4, 10, 1, 3, 6, 8]), ('7#9', [0, 4, 7, 10, 3]),
    ('7b9', [0, 4, 7, 10, 1]), ('13', [0, 4, 7, 10, 2, 9]), ('sus4', [0, 5, 7]), ('add9', [0, 4, 7, 2]),
    ('9', [0, 4, 7, 10, 2]), ('7', [0, 4, 7, 10]), ('5', [0, 7]), ('m', [0, 3, 7]), ('', [0, 4, 7]),
]


def parse_chord(sym):
    bass = None
    if '/' in sym:
        sym, b = sym.split('/')
        bass = (NOTE_PC[b[0]] + (1 if '#' in b[1:] else -1 if 'b' in b[1:] else 0)) % 12
    root = NOTE_PC[sym[0]]
    rest = sym[1:]
    if rest[:1] == '#':
        root += 1; rest = rest[1:]
    elif rest[:1] == 'b':
        root -= 1; rest = rest[1:]
    root %= 12
    for q, iv in QUAL:
        if rest == q:
            pcs = sorted({(root + i) % 12 for i in iv})
            core = sorted({(root + i) % 12 for i in iv[:4]})
            return {'root': root, 'bass': bass if bass is not None else root, 'pcs': pcs, 'core': core, 'sym': sym if bass is None else sym}
    raise ValueError('chord ' + sym)


GM = {35: 'kick', 36: 'kick', 37: 'rim', 38: 'snare', 40: 'snare', 39: 'clap', 42: 'hatClosed', 44: 'hatPedal',
      46: 'hatOpen', 41: 'tom', 43: 'tom', 45: 'tom', 47: 'tom', 48: 'tom', 50: 'tom', 49: 'crash', 57: 'crash',
      51: 'ride', 59: 'ride', 53: 'rideBell', 52: 'china', 55: 'splash', 54: 'tamb', 56: 'cowbell', 70: 'shaker',
      75: 'clave', 76: 'block', 77: 'block'}


EARLY_TOLERANCE = 0.0625  # quarter beats: a 64th note


def read_midi_tracks(path):
    """Notes per MTrk as dicts with s, l (quarter beats), p, v, ch, plus the track names."""
    data = open(path, 'rb').read()
    if data[:4] != b'MThd':
        raise ValueError(path + ' is not a MIDI file')
    ntracks, division = struct.unpack('>HH', data[10:14])
    tpb = division if division < 0x8000 else 960
    pos, tracks, names = 8 + struct.unpack('>I', data[4:8])[0], [], []
    while pos < len(data) and len(tracks) < ntracks:
        kind, size = data[pos:pos + 4], struct.unpack('>I', data[pos + 4:pos + 8])[0]
        chunk, pos = data[pos + 8:pos + 8 + size], pos + 8 + size
        if kind != b'MTrk':
            continue
        i, t, status, on, notes, name = 0, 0, 0, {}, [], ''
        def vlq():
            nonlocal i
            value = 0
            while True:
                byte = chunk[i]; i += 1
                value = (value << 7) | (byte & 0x7f)
                if byte < 0x80:
                    return value
        while i < len(chunk):
            t += vlq()
            if chunk[i] & 0x80:
                status = chunk[i]; i += 1
            if status == 0xff:
                meta = chunk[i]; i += 1
                length = vlq(); payload = chunk[i:i + length]; i += length
                if meta == 0x03:
                    name = payload.decode('latin-1')
                continue
            if status in (0xf0, 0xf7):
                length = vlq(); i += length
                continue
            hi, ch = status & 0xf0, status & 0x0f
            if hi in (0xc0, 0xd0):
                i += 1
                continue
            a, b = chunk[i], chunk[i + 1]; i += 2
            if hi == 0x90 and b > 0:
                on.setdefault((ch, a), []).append((t, b))
            elif hi in (0x80, 0x90):
                if on.get((ch, a)):
                    s, v = on[(ch, a)].pop(0)
                    notes.append({'s': s / tpb, 'l': max(1, t - s) / tpb, 'p': a, 'v': v, 'ch': ch})
        notes.sort(key=lambda n: (n['s'], n['p']))
        tracks.append(notes); names.append(name)
    return tracks, names


def read_notes(path, track=None):
    tracks, _ = read_midi_tracks(path)
    if track is not None:
        return list(tracks[track]) if track < len(tracks) else []
    merged = [n for tr in tracks for n in tr]
    merged.sort(key=lambda n: (n['s'], n['p']))
    return merged


def read_wav(path):
    """(sample rate, channels, samples, full scale) for a 16, 24 or 32-bit float WAV, or None."""
    try:
        w = wave.open(path)
    except Exception:
        return None
    sr, nch, sw, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
    raw = w.readframes(n)
    if sw == 2:
        fmt = '<%dh' % (len(raw) // 2); data = struct.unpack(fmt, raw); scale = 32768.0
    elif sw == 3:
        data = [int.from_bytes(raw[i:i + 3], 'little', signed=True) for i in range(0, len(raw), 3)]; scale = 8388608.0
    elif sw == 4:
        try:
            import array
            a = array.array('f'); a.frombytes(raw); data = a; scale = 1.0
        except Exception:
            return None
    else:
        return None
    return sr, nch, data, scale


CLIP_LEVEL = 0.999  # a sample at 0.999 of full scale or more counts as clipped


def wav_clipped_samples(path):
    """How many samples in the file (every channel) sit at 0.999 of full scale or more, None when unreadable."""
    wav = read_wav(path)
    if wav is None:
        return None
    _, _, data, scale = wav
    limit = CLIP_LEVEL * scale
    return sum(1 for x in data if abs(x) >= limit)


def wav_rms_per_bar(path, bar_secs):
    wav = read_wav(path)
    if wav is None:
        return []
    sr, nch, data, scale = wav
    out = []
    for i in range(len(bar_secs) - 1):
        a, b = int(bar_secs[i] * sr) * nch, int(bar_secs[i + 1] * sr) * nch
        seg = data[a:b:nch * 8] if b > a else []
        if not seg:
            out.append(None); continue
        rms = math.sqrt(sum((x / scale) ** 2 for x in seg) / len(seg))
        out.append(round(20 * math.log10(max(rms, 1e-6)), 1))
    return out


ROLE_ENERGY = {'intro': .30, 'verse': .45, 'preChorus': .62, 'chorus': .85, 'postChorus': .75, 'bridge': .55,
               'solo': .80, 'breakdown': .25, 'outro': .40, 'generic': .50}


def phrase_role(bar_in_section, length):  # mirror of phraseRoleInSection in src/engine/BandContext.cpp (spec 48 section 0.3)
    if length <= 3:
        return 'smallFill' if bar_in_section == length - 1 else 'anchor'
    if bar_in_section == length - 1:
        return 'bigFill' if length >= 8 else 'smallFill'
    if (bar_in_section + 1) % 8 == 0:
        return 'bigFill'
    m = bar_in_section % 4
    if m == 2:
        return 'varied'
    if m == 3:
        return 'smallFill'
    return 'anchor'


def role_for_name(name):  # mirror of BandContext::roleForName (word matching, card N1)
    words = re.findall(r'[a-z]+', name.lower())
    has = lambda *ws: any(w in words for w in ws)
    starts = lambda *stems: any(w.startswith(st) for w in words for st in stems)
    if has('prechorus') or (has('pre') and (has('chorus') or len(words) == 1)): return 'preChorus'
    if has('postchorus', 'post'): return 'postChorus'
    if starts('intro'): return 'intro'
    if starts('outro', 'ending') or has('end', 'coda', 'tag'): return 'outro'
    if starts('breakdown', 'break', 'interlude'): return 'breakdown'
    if starts('build', 'lift'): return 'preChorus'
    if starts('drop'): return 'chorus'
    if starts('chorus', 'refrain', 'hook', 'finale', 'blast', 'riff') or has('c'): return 'chorus'
    if starts('bridge', 'middle', 'dance'): return 'bridge'
    if starts('solo', 'instrumental'): return 'solo'
    if starts('verse', 'head', 'theme', 'strophe') or has('v'): return 'verse'
    return 'generic'


def intended_role(name):
    n = name.lower()
    for key, role in [('pre', 'preChorus'), ('intro', 'intro'), ('verse', 'verse'), ('head', 'verse'), ('theme', 'verse'),
                      ('chorus', 'chorus'), ('drop', 'chorus'), ('blast', 'chorus'), ('finale', 'chorus'),
                      ('dance', 'bridge'), ('bridge', 'bridge'), ('riff', 'bridge'), ('build', 'preChorus'),
                      ('solo', 'solo'), ('breakdown', 'breakdown'), ('outro', 'outro'), ('tag', 'outro')]:
        if key in n:
            return role
    return 'generic'


def analyze(slug_base):
    plan_path = slug_base + '_plan.json'
    paper = json.load(open(plan_path if os.path.exists(plan_path) else slug_base + '_paper.json'))
    starts = paper['barStarts']
    nbars = len(starts) - 1
    chords = [parse_chord(c) for c in paper['chords']]
    meters = []
    for b in range(1, nbars + 1):
        mm = (4, 4, '')
        for m in paper['meters']:
            if m['from'] <= b <= m['to']:
                mm = (m['num'], m['den'], m['groups'])
        meters.append(mm)
    # tempo per bar and seconds per bar start
    bpm_bar = []
    for b in range(1, nbars + 1):
        bpm = paper['tempos'][0]['bpm']
        for t in paper['tempos']:
            if t['from'] <= b: bpm = t['bpm']
        bpm_bar.append(bpm)
    secs = [0.0]
    for i in range(nbars):
        secs.append(secs[-1] + (starts[i + 1] - starts[i]) * 60.0 / bpm_bar[i])
    sec_of_bar = []
    for s in paper['sections']:
        for k in range(s['bars']):
            sec_of_bar.append(s['name'])
    # N4b: each bar's phrase role in its section (a bar no section covers is an anchor, as in the engine), and its
    # length in 16th steps. Repeat checks score only anchor and varied bars, and compare them only with bars of
    # the same length, so a fill bar and a bar of another meter never count.
    bar_role = ['anchor'] * nbars
    for s in paper['sections']:
        for k in range(s['bars']):
            if 0 <= s['firstBar'] - 1 + k < nbars:
                bar_role[s['firstBar'] - 1 + k] = phrase_role(k, s['bars'])
    steps16 = [round((starts[i + 1] - starts[i]) * 4) for i in range(nbars)]

    def bar_of(beat):
        lo, hi = 0, nbars - 1
        if beat >= starts[-1]: return nbars - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if starts[mid] <= beat + 1e-6: lo = mid
            else: hi = mid - 1
        return lo

    def beat_secs(beat):
        b = bar_of(beat)
        return secs[b] + (beat - starts[b]) * 60.0 / bpm_bar[b]

    lanes = []
    for li, lane in enumerate(paper['lanes']):
        path = slug_base + '_lane%d.mid' % li
        if os.path.exists(path):
            notes = read_notes(path)
        elif os.path.exists(slug_base + '.mid'):
            notes = read_notes(slug_base + '.mid', lane.get('midiTrack', li + 1))
        else:
            notes = []
        for n in notes:
            # A note played up to a 64th early (humanize) still belongs to the bar it leads into,
            # so an early downbeat counts as step 0 of its own bar, not the end of the bar before.
            n['bar'] = bar_of(n['s'] + EARLY_TOLERANCE)
            n['pos'] = n['s'] - starts[n['bar']]
            n['t'] = beat_secs(n['s'])
        lanes.append({'type': lane['type'], 'label': lane['label'], 'spans': lane['spans'], 'notes': notes})

    problems = []  # (severity 1..3, lane label or 'band', bars list, text)

    def prob(sev, who, bars, text, kind):
        problems.append({'sev': sev, 'who': who, 'bars': bars, 'text': text, 'kind': kind})

    # ---------- section roles: engine vs intended ----------
    sections = []
    for s in paper['sections']:
        sections.append({'name': s['name'], 'first': s['firstBar'], 'bars': s['bars'],
                         'engineRole': role_for_name(s['name']), 'intendedRole': intended_role(s['name'])})
    generic = [s for s in sections if s['engineRole'] == 'generic']
    if generic:
        bars = [s['first'] for s in generic]
        prob(3, 'band', bars, 'The band does not recognise %d of %d section names (%s), so it plays them at one flat '
             'middle energy with no intro, build, lift or drop.' % (len(generic), len(sections),
                                                                    ', '.join('"%s"' % s['name'] for s in generic)),
             'form')

    # ---------- per lane, per bar stats ----------
    lane_stats = []
    for L in lanes:
        notes = L['notes']
        per_bar = [[] for _ in range(nbars)]
        for n in notes: per_bar[n['bar']].append(n)
        dens = [len(b) for b in per_bar]
        vel = [round(statistics.mean(x['v'] for x in b), 1) if b else 0 for b in per_bar]
        active = set()
        for sp in L['spans']:
            active.update(range(sp['from'], sp['to'] + 1))
        empty = [i + 1 for i in range(nbars) if (i + 1) in active and not per_bar[i]
                 and not any(n['s'] < starts[i] < n['s'] + n['l'] for n in notes)]
        st = {'label': L['label'], 'type': L['type'], 'density': dens, 'vel': vel, 'empty': empty}

        # section means
        sm = []
        for s in sections:
            rng = range(s['first'] - 1, s['first'] - 1 + s['bars'])
            rb = [i for i in rng if (i + 1) in active]
            if not rb:
                sm.append(None); continue
            d = statistics.mean(dens[i] for i in rb)
            vv = [n['v'] for i in rb for n in per_bar[i]]
            sm.append({'density': round(d, 2), 'vel': round(statistics.mean(vv), 1) if vv else 0})
        st['sections'] = sm

        # repetition: identical bars (rhythm+pitch) in a row, distinct patterns per section
        sig = []
        for i, b in enumerate(per_bar):
            sig.append(tuple((round(n['pos'] * 12), n['p']) for n in b))
        rsig = [tuple(sorted({x[0] for x in s})) for s in sig]
        same_as_prev = sum(1 for i in range(1, nbars) if sig[i] and sig[i] == sig[i - 1])
        same_rhythm = sum(1 for i in range(1, nbars) if rsig[i] and rsig[i] == rsig[i - 1])
        nonempty = sum(1 for s in sig if s)
        HAT = {'hatClosed': 'hat', 'hatPedal': 'hat', 'hatOpen': 'hat', 'ride': 'hat', 'rideBell': 'hat'}
        def gsig(b):
            if L['type'] == 'drummer':
                return {(round(n['pos'] * 4), HAT.get(GM.get(n['p'], ''), GM.get(n['p'], ''))) for n in b}
            return {(round(n['pos'] * 4), n['p']) for n in b}
        gs = [gsig(b) for b in per_bar]
        jac = lambda a, b: len(a & b) / len(a | b) if (a or b) else 1.0
        # N4b: a bar is scored when it is an anchor or varied bar with cells. It is compared with the last two earlier
        # scored bars of its section that have the same length in 16th steps (and, for chord return, the same chord).
        scored = lambda k: bool(gs[k]) and bar_role[k] in ('anchor', 'varied')
        def last_two(i, same):
            out = []
            for j in range(i - 1, -1, -1):
                if len(out) == 2:
                    break
                if scored(j) and sec_of_bar[j] == sec_of_bar[i] and steps16[j] == steps16[i] and same(j):
                    out.append(j)
            return out
        rep = []
        for i in range(nbars):
            if i == 0 or not scored(i) or sec_of_bar[i] != sec_of_bar[i - 1]:
                continue
            prev = [jac(gs[i], gs[j]) for j in last_two(i, lambda j: True)]
            if prev: rep.append(max(prev))
        if L['type'] != 'drummer':
            rs = [{x[0] for x in g} for g in gs]
            rrep = []
            for i in range(1, nbars):
                if rs[i] and sec_of_bar[i] == sec_of_bar[i - 1]:
                    prev = [jac(rs[i], rs[j]) for j in (i - 1, i - 2) if j >= 0 and sec_of_bar[j] == sec_of_bar[i] and rs[j]]
                    if prev: rrep.append(max(prev))
            st['rhythmRepeat'] = round(sum(1 for x in rrep if x >= 0.75) / len(rrep), 2) if rrep else None
            # A bar returns to the last two earlier bars with its chord in its section (a 2-bar figure is idiomatic,
            # spec 48 section 0.3), and counts when the better of the two matches.
            crep = []
            for i in range(nbars):
                if not scored(i): continue
                same = last_two(i, lambda j: paper['chords'][j] == paper['chords'][i])
                if same: crep.append(max(jac(gs[i], gs[j]) for j in same))
            st['chordReturnRepeat'] = round(sum(1 for x in crep if x >= 0.75) / len(crep), 2) if crep else None
            st['chordReturnSimilarity'] = round(statistics.mean(crep), 2) if crep else None
        st['grooveRepeat'] = round(sum(1 for x in rep if x >= 0.75) / len(rep), 2) if rep else None
        st['grooveSimilarity'] = round(statistics.mean(rep), 2) if rep else None
        st['identicalBars'] = same_as_prev
        st['sameRhythmBars'] = same_rhythm
        st['distinctRhythms'] = len({r for r in rsig if r})
        st['nonEmptyBars'] = nonempty

        # velocity spread
        allv = [n['v'] for n in notes]
        st['velSd'] = round(statistics.pstdev(allv), 1) if len(allv) > 1 else 0
        st['velMean'] = round(statistics.mean(allv), 1) if allv else 0

        # timing: deviation from nearest 16th (ms), straight songs only meaningful
        devs = []
        for n in notes:
            g = round(n['pos'] * 4) / 4
            devs.append((n['pos'] - g) * 60000.0 / bpm_bar[n['bar']])
        st['timingSdMs'] = round(statistics.pstdev(devs), 1) if len(devs) > 1 else 0

        if L['type'] != 'drummer':
            lo = min((n['p'] for n in notes), default=0)
            hi = max((n['p'] for n in notes), default=0)
            st['range'] = [lo, hi]
            planned = [L['spans'][0]['low'], L['spans'][0]['high']]
            st['plannedRange'] = planned
            # chord tone share by duration and on strong beats
            tot = inc = 0.0
            clash_dur = 0.0
            strong_tot = strong_in = 0
            outs = collections.Counter()
            for n in notes:
                c = chords[n['bar']]
                pc = n['p'] % 12
                d = min(n['l'], 4.0)
                tot += d
                if pc in c['pcs']: inc += d
                else:
                    if (pc - 1) % 12 in c['core'] and not (pc == (c['root'] + 1) % 12 and 10 in [(x - c['root']) % 12 for x in c['core']]):
                        clash_dur += d; outs[n['bar'] + 1] += d
                beatpos = n['pos']
                if abs(beatpos - round(beatpos)) < 0.05:
                    strong_tot += 1
                    strong_in += pc in c['pcs']
            st['chordToneShare'] = round(inc / tot, 3) if tot else None
            st['avoidShare'] = round(clash_dur / tot, 3) if tot else None
            st['strongBeatChordTone'] = round(strong_in / strong_tot, 3) if strong_tot else None
            st['worstBars'] = [b for b, _ in outs.most_common(6)]
            # chord change lag: notes in first quarter of bar that fit the previous chord but not the new one
            lag = 0; firsts = 0
            for n in notes:
                if n['bar'] > 0 and n['pos'] < 0.5 and chords[n['bar']]['sym'] != chords[n['bar'] - 1]['sym']:
                    firsts += 1
                    pc = n['p'] % 12
                    if pc not in chords[n['bar']]['pcs'] and pc in chords[n['bar'] - 1]['pcs']: lag += 1
            st['lateChange'] = [lag, firsts]
            # held notes that ring over a chord change into a non chord tone
            ring = 0; ring_bars = []
            for n in notes:
                end = n['s'] + n['l']
                b2 = bar_of(end - 0.26)
                if b2 > n['bar'] and chords[b2]['sym'] != chords[n['bar']]['sym'] and (n['p'] % 12) not in chords[b2]['pcs']:
                    ring += 1; ring_bars.append(b2 + 1)
            st['ringOver'] = ring
            st['ringOverBars'] = sorted(set(ring_bars))[:8]
            # polyphony and melodic motion
            if L['type'] == 'bass':
                db_ok = db_tot = 0
                miss = []
                for i in range(nbars):
                    first = [n for n in per_bar[i] if n['pos'] < 0.25]
                    if not first: continue
                    db_tot += 1
                    low = min(first, key=lambda n: n['p'])
                    if low['p'] % 12 == chords[i]['bass']: db_ok += 1
                    else: miss.append(i + 1)
                st['downbeatBassNote'] = [db_ok, db_tot]
                st['downbeatMissBars'] = miss
                steps = [abs(notes[i]['p'] - notes[i - 1]['p']) for i in range(1, len(notes))]
                st['medianStep'] = statistics.median(steps) if steps else 0
                st['bigLeaps'] = sum(1 for s in steps if s >= 10)
        else:
            # drum pieces
            pc = collections.Counter(GM.get(n['p'], 'other%d' % n['p']) for n in notes)
            st['pieces'] = dict(pc.most_common())
            crash = [n for n in notes if GM.get(n['p']) in ('crash', 'china', 'splash')]
            sec_starts = {s['first'] for s in sections}
            st['crashAtSectionStart'] = sum(1 for s in sec_starts if any(n['bar'] + 1 == s and n['pos'] < 0.25 for n in crash))
            st['sectionStarts'] = len(sec_starts) - 1
            st['crashElsewhere'] = sorted({n['bar'] + 1 for n in crash if not (n['bar'] + 1 in sec_starts and n['pos'] < 0.25)})
            toms = [n for n in notes if GM.get(n['p']) == 'tom']
            fill_bars = sorted({n['bar'] + 1 for n in toms})
            sec_ends = {s['first'] + s['bars'] - 1 for s in sections}
            st['fillBars'] = fill_bars
            st['fillsAtSectionEnd'] = sum(1 for b in sec_ends if b in fill_bars)
            st['sectionEnds'] = len(sec_ends) - 1
            # snare positions within bar (beats)
            sn = collections.Counter(round(n['pos'] * 2) / 2 for n in notes if GM.get(n['p']) in ('snare', 'rim', 'clap') and n['v'] >= 70)
            st['backbeatPositions'] = dict(sorted(sn.items()))
            # hat lane per section
            hats = []
            for s in sections:
                rng = range(s['first'] - 1, s['first'] - 1 + s['bars'])
                c = collections.Counter(GM.get(n['p']) for i in rng for n in per_bar[i]
                                        if GM.get(n['p']) in ('hatClosed', 'hatPedal', 'hatOpen', 'ride', 'rideBell'))
                hats.append(c.most_common(1)[0][0] if c else '-')
            st['timekeeperBySection'] = hats
        lane_stats.append(st)

    # ---------- cross-lane ----------
    pitched = [(L, st) for L, st in zip(lanes, lane_stats) if L['type'] != 'drummer']
    # semitone clashes between lanes sounding together (both > 0.2 beat overlap), outside chord
    clash_bars = collections.Counter()
    for a in range(len(pitched)):
        for b in range(a + 1, len(pitched)):
            na, nb = pitched[a][0]['notes'], pitched[b][0]['notes']
            j0 = 0
            for x in na:
                xs, xe = x['s'], x['s'] + x['l']
                while j0 < len(nb) and nb[j0]['s'] + nb[j0]['l'] < xs - 4: j0 += 1
                for y in nb[j0:]:
                    if y['s'] > xe: break
                    ov = min(xe, y['s'] + y['l']) - max(xs, y['s'])
                    if ov < 0.2: continue
                    iv = abs(x['p'] - y['p'])
                    if iv % 12 in (1, 11) and iv <= 25:
                        c = chords[bar_of(max(xs, y['s']))]
                        if not (x['p'] % 12 in c['pcs'] and y['p'] % 12 in c['pcs']):
                            clash_bars[bar_of(max(xs, y['s'])) + 1] += 1
    # register crowding: keys/synth notes below 52 while bass sounds
    mud = collections.Counter()
    bass = [L for L in lanes if L['type'] == 'bass']
    if bass:
        bn = bass[0]['notes']
        for L in lanes:
            if L['type'] in ('keys', 'synth'):
                for n in L['notes']:
                    if n['p'] < 52 and any(b['s'] <= n['s'] < b['s'] + b['l'] for b in bn if abs(b['s'] - n['s']) < 4):
                        mud[L['label']] += 1
    # kick-bass alignment
    kb = None
    drums = [L for L in lanes if L['type'] == 'drummer']
    if drums and bass:
        kicks = [n['t'] for n in drums[0]['notes'] if GM.get(n['p']) == 'kick']
        bons = [n['t'] for n in bass[0]['notes']]
        near = lambda t, arr: any(abs(t - k) <= 0.03 for k in arr)
        kb = {'bassOnKick': round(sum(1 for t in bons if near(t, kicks)) / max(1, len(bons)), 3),
              'kickWithBass': round(sum(1 for t in kicks if near(t, bons)) / max(1, len(kicks)), 3)}
    # does the band move together between sections? (sign of density change per lane)
    agree = []
    for i in range(1, len(sections)):
        signs = []
        for st in lane_stats:
            a, b = st['sections'][i - 1], st['sections'][i]
            if a and b and a['density'] > 0:
                ch = (b['density'] * b['vel'] - a['density'] * a['vel']) / (a['density'] * a['vel'])
                signs.append(1 if ch > 0.12 else -1 if ch < -0.12 else 0)
        intended = ROLE_ENERGY[sections[i]['intendedRole']] - ROLE_ENERGY[sections[i - 1]['intendedRole']]
        agree.append({'from': sections[i - 1]['name'], 'to': sections[i]['name'], 'signs': signs,
                      'intended': 1 if intended > 0.05 else -1 if intended < -0.05 else 0})
    # ending: last onset per lane
    endings = [round(max((n['s'] for n in L['notes']), default=0) - starts[-1], 2) for L in lanes]
    final_bar_onsets = [sum(1 for n in L['notes'] if n['bar'] == nbars - 1 and n['pos'] >= 1.0) for L in lanes]

    rms = wav_rms_per_bar(slug_base + '.wav', secs)
    # Optional per-lane stems (KANTUS_PACK_STEMS=1 on the pack render): one RMS curve per lane.
    stems = {}
    for stem in sorted(glob.glob(os.path.join(slug_base + '_stems', '*.wav'))):
        stems[os.path.splitext(os.path.basename(stem))[0]] = wav_rms_per_bar(stem, secs)

    clipped = wav_clipped_samples(slug_base + '.wav')

    return {'paper': paper, 'sections': sections, 'meters': meters, 'bpm': bpm_bar, 'secs': secs,
            'lanes': [{'label': L['label'], 'type': L['type'],
                       'notes': [[round(n['s'], 3), round(n['l'], 3), n['p'], n['v']] for n in L['notes']]} for L in lanes],
            'laneStats': lane_stats, 'clashBars': dict(sorted(clash_bars.items())), 'mud': dict(mud), 'kickBass': kb,
            'sectionMoves': agree, 'endings': endings, 'finalBarLateOnsets': final_bar_onsets, 'rmsDb': rms, 'stemRmsDb': stems, 'clippedSamples': clipped,
            'problems': problems}


def headline(r):
    """The few numbers the naturalness gate reads, with targets."""
    secs, rms = r['sections'], r['rmsDb']
    def sec_rms(s):
        vals = [rms[i] for i in range(s['first'] - 1, s['first'] - 1 + s['bars']) if i > 0 and i < len(rms) and rms[i] is not None]
        return statistics.mean(vals) if vals else None
    verse = next((s for s in secs if s['intendedRole'] == 'verse'), None)
    chorus = next((s for s in secs if s['intendedRole'] in ('chorus', 'solo')), None)
    lift = sec_rms(chorus) - sec_rms(verse) if verse and chorus and sec_rms(chorus) is not None and sec_rms(verse) is not None else None
    pitched = [st for st in r['laneStats'] if st['type'] != 'drummer']
    drums = [st for st in r['laneStats'] if st['type'] == 'drummer']
    valid = [x for x in rms if x is not None]
    med = statistics.median(valid) if valid else 0
    rows = [
        # Only parts with chord-return pairs count. Walking bass and jazz comping repeat nothing by spec 48, so a song
        # whose parts have no pairs shows no value and an empty gate.
        ('Pitched parts repeat on chord return', statistics.mean(v for v in (st['chordReturnRepeat'] for st in pitched) if v is not None)
         if any(st['chordReturnRepeat'] is not None for st in pitched) else None, 0.5, 'min', 'pct'),
        ('Drums repeat their groove', drums[0]['grooveRepeat'] if drums else None, 0.6, 'min', 'pct'),
        ('Chorus louder than verse (dB)', lift, 2.0, 'min', 'db'),
        ('Bar 1 level against the song median (dB)', (rms[0] - med) if rms and rms[0] is not None else None, -6.0, 'min', 'db'),
        ('Parts still starting a note in the last half beat', sum(1 for e in r['endings'] if e > -0.5), 0, 'max', 'int'),
        ('Section names the band reads', sum(1 for s in secs if s['engineRole'] != 'generic') / len(secs), 1.0, 'min', 'pct'),
        ('Clipped samples', r.get('clippedSamples'), 0, 'max', 'int'),
    ]
    out = []
    for name, value, target, kind, fmt in rows:
        ok = None if value is None else (value >= target if kind == 'min' else value <= target)
        out.append({'name': name, 'value': value, 'target': target, 'kind': kind, 'fmt': fmt, 'ok': ok})
    return out


def fmt_value(row, value=None):
    v = row['value'] if value is None else value
    if v is None:
        return '-'
    return {'pct': '%d%%' % round(100 * v), 'db': '%+.1f' % v, 'int': '%d' % v}[row['fmt']]


def write_report(results, path, old=None):
    old_by = {o['paper']['number']: o for o in (old or [])}
    lines = ['# Listening pack report', '']
    for r in results:
        p = r['paper']
        lines += ['## %d. %s (%s)' % (p['number'], p['title'], p['genre']), '']
        lines += ['| Check | Value | Target | Result |' + (' Before |' if old else ''), '| --- | --- | --- | --- |' + (' --- |' if old else '')]
        before = {h['name']: h for h in headline(old_by[p['number']])} if p['number'] in old_by else {}
        for h in r['headline']:
            target = ('at least ' if h['kind'] == 'min' else 'at most ') + fmt_value(h, h['target'])
            res = '-' if h['ok'] is None else ('pass' if h['ok'] else 'FAIL')
            row = '| %s | %s | %s | %s |' % (h['name'], fmt_value(h), target, res)
            if old:
                row += ' %s |' % (fmt_value(before[h['name']]) if h['name'] in before else '-')
            lines.append(row)
        lines += ['', '| Part | Notes on chords | Repeats | Range (plan) | Empty bars |', '| --- | --- | --- | --- | --- |']
        for st in r['laneStats']:
            pct = lambda x: '-' if x is None else '%d%%' % round(100 * x)
            rep = pct(st.get('grooveRepeat')) + ' of bars' if st['type'] == 'drummer' else pct(st.get('chordReturnRepeat')) + ' on chord return'
            rng = '%d to %d' % tuple(st['range']) if st.get('range') else '-'
            if st.get('plannedRange') and st['plannedRange'][0]:
                rng += ' (%d to %d)' % tuple(st['plannedRange'])
            lines.append('| %s | %s | %s | %s | %s |' % (st['label'], pct(st.get('chordToneShare')), rep, rng,
                                                       ', '.join(map(str, st['empty'])) or 'none'))
        # Section levels: the mix level per section next to each part's mean velocity and notes per bar,
        # so a section that sounds too loud or too soft can be traced to the part that makes it so.
        rms = r['rmsDb']
        lines += ['', '| Section (role) | Bars | Mix RMS dB | ' + ' | '.join(st['label'] for st in r['laneStats']) + ' |',
                  '| --- | --- | --- |' + ' --- |' * len(r['laneStats'])]
        for si, s in enumerate(r['sections']):
            vals = [rms[i] for i in range(s['first'] - 1, s['first'] - 1 + s['bars']) if i < len(rms) and rms[i] is not None]
            cells = []
            for st in r['laneStats']:
                sm = st['sections'][si] if si < len(st.get('sections', [])) else None
                cells.append('-' if not sm or not sm['density'] else 'v%d, %.1f/bar' % (round(sm['vel']), sm['density']))
            lines.append('| %s (%s) | %d-%d | %s | %s |' % (s['name'], s['intendedRole'], s['first'], s['first'] + s['bars'] - 1,
                                                          '%.1f' % statistics.mean(vals) if vals else '-', ' | '.join(cells)))
        stems = r.get('stemRmsDb') or {}
        if stems:
            names = list(stems)
            lines += ['', '| Section (role) | ' + ' | '.join('%s dB' % n for n in names) + ' |', '| --- |' + ' --- |' * len(names)]
            for s in r['sections']:
                cells = []
                for n in names:
                    vals = [v for v in stems[n][s['first'] - 1:s['first'] - 1 + s['bars']] if v is not None and v > -100]
                    cells.append('%.1f' % statistics.mean(vals) if vals else '-')
                lines.append('| %s (%s) | %s |' % (s['name'], s['intendedRole'], ' | '.join(cells)))
        listen = sorted(r['clashBars'], key=lambda b: -r['clashBars'][b])[:4]
        if listen:
            lines += ['', 'Listen first: bars %s (two parts a semitone apart outside the chord).' % ', '.join(map(str, sorted(map(int, listen))))]
        lines.append('')
    open(path, 'w').write('\n'.join(lines))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('pack_dir')
    ap.add_argument('out_dir')
    ap.add_argument('--compare', help='an older analysis.json to show before and after')
    args = ap.parse_args()
    plans = sorted(glob.glob(os.path.join(args.pack_dir, '*_plan.json'))) or sorted(glob.glob(os.path.join(args.pack_dir, '*_paper.json')))
    if not plans:
        sys.exit('no *_plan.json files in ' + args.pack_dir)
    results = []
    for plan in plans:
        r = analyze(plan.rsplit('_', 1)[0])
        r['headline'] = headline(r)
        results.append(r)
    os.makedirs(args.out_dir, exist_ok=True)
    json.dump(results, open(os.path.join(args.out_dir, 'analysis.json'), 'w'))
    old = json.load(open(args.compare)) if args.compare else None
    write_report(results, os.path.join(args.out_dir, 'report.md'), old)
    for r in results:
        fails = [h['name'] for h in r['headline'] if h['ok'] is False]
        print('%d %-22s %s' % (r['paper']['number'], r['paper']['title'], 'all pass' if not fails else 'fails: ' + '; '.join(fails)))


if __name__ == '__main__':
    main()
