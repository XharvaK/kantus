#!/usr/bin/env node
/**
 * Builds resources/players/bands.json: percentile bands per style family from real
 * human MIDI (Groove MIDI Dataset, E-GMD, MAESTRO v3, POP909), plus the spec 38
 * fallback numbers for families that have no corpus here (tagged source "fallback").
 *
 *   node scripts/corpus/build-player-bands.mjs --raw <folder> --out resources/players/bands.json
 *
 * <folder> holds the unzipped corpora (see scripts/corpus/README.md). Each dataset is
 * found by its metadata file, so the folder layout does not matter.
 *
 * Metric definitions follow the shared contract W1_METRIC_DEFINITIONS.md (session
 * players, W1-1 and W1-3). A sample is one 2-bar window for drums and one 4-bar window
 * for keys. Deterministic: the same corpus gives a byte identical file.
 * No npm dependencies. The MIDI reader is included below.
 */

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

// ---------------------------------------------------------------------------
// Configuration

const DRUM_WINDOW_BARS = 2;
const KEY_WINDOW_BARS = 4;
const GRID = 0.25;                  // sixteenth grid, in quarter-note beats
const MIN_TIMING_NOTES = 8;
const MIN_SAMPLES = 10;             // bands with fewer samples are left out
const CHORD_GROUP_SEC = 0.030;
const PEDAL_SEC = 0.040;
const LOW_KEY_LIMIT = 52;
const CONSONANT_LOW_INTERVALS = new Set([7, 12, 19, 24]);
// Swing window (contract 2, revised): the upper bound keeps straight sixteenths (0.75) out.
const SWING_LO = 0.40;
const SWING_HI = 0.71;
const CRASH_BEAT_TOL = 0.25;
const DEFAULT_TEMPO_US = 500000;    // 120 BPM when a file has no tempo event

// GM pitch to piece class (contract section Input; 22 and 26 are the hat aliases
// the existing groove extractor also reads as hats).
const PIECE_BY_PITCH = new Map([
    [35, 'kick'], [36, 'kick'],
    [37, 'snare'], [38, 'snare'], [40, 'snare'],
    [42, 'hat'], [44, 'hat'], [46, 'hat'], [22, 'hat'], [26, 'hat'],
    [51, 'ride'], [53, 'ride'], [59, 'ride'],
    [49, 'crash'], [52, 'crash'], [55, 'crash'], [57, 'crash'],
    [41, 'tom'], [43, 'tom'], [45, 'tom'], [47, 'tom'], [48, 'tom'], [50, 'tom'],
]);

// GMD style folder to corpus family. Dance and middle eastern (1 to 7 takes) are not used.
const GMD_FAMILY = {
    rock: 'rock', punk: 'punk', pop: 'pop', funk: 'funk', jazz: 'jazz', neworleans: 'jazz',
    soul: 'soul', gospel: 'gospel', hiphop: 'hiphop', latin: 'latin', afrocuban: 'latin',
    reggae: 'reggae', afrobeat: 'afrobeat', highlife: 'afrobeat', country: 'country', blues: 'blues',
};

// Kantus drummer style ids (PlayerController.cpp kDrummerStyles) to family.
// Electronic and folk styles map to fallback-only families.
const DRUMMER_FAMILY = {
    rock: 'rock', pop: 'pop', funk: 'funk', jazz: 'jazz', ballad: 'pop', punk: 'punk',
    electronic: 'electronic', soul: 'soul', hiphop: 'hiphop', latin: 'latin', reggae: 'reggae',
    afrobeat: 'afrobeat', disco: 'funk', country: 'country', gospel: 'gospel', blues: 'blues',
    shuffle: 'jazz', halftimerock: 'rock', motown: 'soul', neosoul: 'soul', bossa: 'latin',
    samba: 'latin', turkishpop: 'folk', house: 'electronic', techno: 'electronic', trap: 'hiphop',
    boombap: 'hiphop', ukgarage: 'electronic', drumandbass: 'electronic', electro: 'electronic',
    lofi: 'hiphop', minimal: 'electronic',
};

// Kantus bass style ids (BassGenerator.cpp) to family. Bass has no corpus here: fallback only.
const BASS_FAMILY = {
    rockFinger: 'bass-rock', indiePick: 'bass-rock', popModern: 'bass-pop', funkSlap: 'bass-funk',
    motownSoul: 'bass-soul', uprightJazz: 'bass-jazz', jazzTwoFeel: 'bass-jazz', discoOctave: 'bass-funk',
    synth808: 'bass-electronic', pump: 'bass-electronic', sequenced: 'bass-electronic', neoSoul: 'bass-soul',
    gospel: 'bass-soul', afrobeat: 'bass-afrobeat', balladSustain: 'bass-pop', reggaeOneDrop: 'bass-reggae',
    countryTwoBeat: 'bass-country', latinTumbao: 'bass-latin', turkishPop: 'bass-folk',
};

// Kantus keys style ids (KeysGenerator.cpp) to family. POP909 feeds keys-pop and MAESTRO feeds keys-piano.
const KEYS_FAMILY = {
    blockChords: 'keys-pop', brokenChords: 'keys-piano', balladPiano: 'keys-piano', popStabs: 'keys-pop',
    rhodesGroove: 'keys-pop', gospelSoul: 'keys-pop', jazzComp: 'keys-piano', synthPad: 'keys-pop',
    reggaeSkank: 'keys-pop', funkClav: 'keys-pop', latinMontuno: 'keys-pop', simplePad: 'keys-pop',
    modulatedPad: 'keys-pop', rhythmicChords: 'keys-pop', neoSoulExtended: 'keys-pop', houseStabs: 'keys-pop',
    balladArpeggios: 'keys-piano', turkishPop: 'keys-pop',
};

// Spec 38 section 10.1 and 10.2 fallback numbers, given as [p15, p85] (published range ends).
// Families with no published numbers for a metric get no band for that metric.
const FALLBACK_DRUMS = {
    metal: { microtimingSdMs: [1.5, 5], swingRatio8: [0.5, 0.5], ghostVelocityGap: [12, 30] },
    electronic: { microtimingSdMs: [0, 1.5], swingRatio16: [0.5, 0.54], ghostVelocityGap: [12, 30] },
    folk: { microtimingSdMs: [3, 6], swingRatio16: [0.5, 0.56] },
};
const FALLBACK_BASS = { chordToneShare: [0.65, 0.90], approachShare: [0.05, 0.25] };
// Keys gates (contract, Bands file): where a metric has only informative corpus bands, the
// spec fallback is the gate. Shares are clamped to [0, 1].
const GATE_FALLBACK_KEYS = {
    'keys-pop': { pedalLiftClarity: [0.90, 1.0] },
    'keys-piano': { pedalLiftClarity: [0.90, 1.0] },
};
// Corpus bands that do not measure what the metric means (quantised POP909 timing, POP909
// pedalling, MAESTRO classical pedalling, annotation-derived POP909 chord tones). Reported, never gated.
const INFORMATIVE = new Set([
    'keys-pop|microtimingSdMs',
    'keys-pop|pedalLiftClarity',
    'keys-piano|pedalLiftClarity',
    'keys-pop|chordToneShare',
]);

const DATASETS = {
    gmd: { name: 'Groove MIDI Dataset v1.0.0 (MIDI only)', licence: 'CC BY 4.0', files: 0 },
    egmd: { name: 'E-GMD v1.0.0 (MIDI only)', licence: 'CC BY 4.0', files: 0 },
    maestro: { name: 'MAESTRO v3.0.0 (MIDI)', licence: 'CC BY-NC-SA 4.0', files: 0 },
    pop909: { name: 'POP909 (MIDI, beat and chord annotations)', licence: 'MIT', files: 0 },
};

// ---------------------------------------------------------------------------
// CSV (RFC 4180 subset: quoted fields with doubled quotes, CRLF or LF)

function parseCsv (text) {
    const rows = [];
    let row = [];
    let field = '';
    let quoted = false;
    for (let i = 0; i < text.length; i++) {
        const c = text[i];
        if (quoted) {
            if (c === '"') {
                if (text[i + 1] === '"') { field += '"'; i++; } else { quoted = false; }
            } else {
                field += c;
            }
        } else if (c === '"') {
            quoted = true;
        } else if (c === ',') {
            row.push(field); field = '';
        } else if (c === '\n' || c === '\r') {
            if (c === '\r' && text[i + 1] === '\n') i++;
            row.push(field); field = '';
            if (row.length > 1 || row[0] !== '') rows.push(row);
            row = [];
        } else {
            field += c;
        }
    }
    if (field !== '' || row.length > 0) { row.push(field); rows.push(row); }
    const header = rows.shift();
    return { header, rows: rows.map((cells) => {
        const o = {};
        header.forEach((name, i) => { o[name] = cells[i] ?? ''; });
        return o;
    }) };
}

// ---------------------------------------------------------------------------
// Standard MIDI File reader (format 0, 1 and 2). Keeps note-ons, CC64, tempo,
// time signature and track names. Note-offs are not needed by any metric.

class SkipFile extends Error {}

function readVarLen (buf, state, end) {
    let value = 0;
    for (let n = 0; n < 4; n++) {
        if (state.pos >= end) throw new SkipFile('truncated');
        const byte = buf[state.pos++];
        value = value * 128 + (byte & 0x7f);
        if ((byte & 0x80) === 0) return value;
    }
    throw new SkipFile('bad-varlen');
}

function parseTrack (buf, start, end, trackIndex, midi) {
    const state = { pos: start };
    let tick = 0;
    let running = 0;

    while (state.pos < end) {
        tick += readVarLen(buf, state, end);
        if (state.pos >= end) throw new SkipFile('truncated');

        let status = buf[state.pos];
        if (status & 0x80) {
            state.pos++;
        } else {
            if (running === 0) throw new SkipFile('no-running-status');
            status = running;
        }

        if (status === 0xff) {
            if (state.pos >= end) throw new SkipFile('truncated');
            const type = buf[state.pos++];
            const n = readVarLen(buf, state, end);
            if (state.pos + n > end) throw new SkipFile('truncated');
            const at = state.pos;
            if (type === 0x51 && n === 3) {
                midi.tempo.push({ tick, us: (buf[at] << 16) | (buf[at + 1] << 8) | buf[at + 2] });
            } else if (type === 0x58 && n >= 2) {
                midi.timeSig.push({ tick, num: buf[at], den: 2 ** buf[at + 1] });
            } else if (type === 0x03 && midi.trackNames[trackIndex] === undefined) {
                midi.trackNames[trackIndex] = buf.toString('latin1', at, at + n);
            }
            state.pos += n;
            if (type === 0x2f) return;      // end of track
        } else if (status === 0xf0 || status === 0xf7) {
            const n = readVarLen(buf, state, end);
            if (state.pos + n > end) throw new SkipFile('truncated');
            state.pos += n;
            running = 0;
        } else if (status < 0xf0) {
            running = status;
            const type = status & 0xf0;
            const channel = status & 0x0f;
            const twoData = type !== 0xc0 && type !== 0xd0;
            const need = twoData ? 2 : 1;
            if (state.pos + need > end) throw new SkipFile('truncated');
            const a = buf[state.pos];
            const b = twoData ? buf[state.pos + 1] : 0;
            if ((a & 0x80) || (b & 0x80)) throw new SkipFile('bad-data');
            state.pos += need;
            if (type === 0x90 && b > 0) {
                midi.notes.push({ tick, pitch: a, velocity: b, channel, track: trackIndex });
            } else if (type === 0xb0 && a === 64) {
                midi.cc64.push({ tick, value: b, track: trackIndex });
            }
        } else {
            throw new SkipFile('bad-status');
        }
    }
}

export function parseMidi (buf) {
    if (buf.length < 14 || buf.toString('latin1', 0, 4) !== 'MThd') throw new SkipFile('not-midi');
    const headerLength = buf.readUInt32BE(4);
    const format = buf.readUInt16BE(8);
    const division = buf.readUInt16BE(12);
    if (headerLength < 6 || 8 + headerLength > buf.length) throw new SkipFile('truncated');
    if (format > 2) throw new SkipFile('format-' + format);
    if (division === 0 || (division & 0x8000) !== 0) throw new SkipFile('smpte-division');

    const midi = { division, tempo: [], timeSig: [], notes: [], cc64: [], trackNames: [] };
    let pos = 8 + headerLength;
    let trackIndex = 0;
    while (pos + 8 <= buf.length) {
        const id = buf.toString('latin1', pos, pos + 4);
        const length = buf.readUInt32BE(pos + 4);
        pos += 8;
        if (pos + length > buf.length) throw new SkipFile('truncated');
        if (id === 'MTrk') parseTrack(buf, pos, pos + length, trackIndex++, midi);
        pos += length;
    }
    midi.tempo.sort((a, b) => a.tick - b.tick);
    midi.notes.sort((a, b) => (a.tick - b.tick) || (a.pitch - b.pitch));
    midi.cc64.sort((a, b) => a.tick - b.tick);
    return midi;
}

// Tempo segments: seconds at each tempo change. Ticks convert to seconds through them.
export function timeline (midi, fallbackBpm = null) {
    const segs = [{ tick: 0, sec: 0, us: fallbackBpm ? 6e7 / fallbackBpm : DEFAULT_TEMPO_US }];
    for (const t of midi.tempo) {
        const last = segs[segs.length - 1];
        if (t.tick === last.tick) { last.us = t.us; continue; }
        const sec = last.sec + ((t.tick - last.tick) * last.us) / (1e6 * midi.division);
        segs.push({ tick: t.tick, sec, us: t.us });
    }
    return { division: midi.division, segs };
}

export function secondsAt (tl, tick) {
    const segs = tl.segs;
    let lo = 0;
    let hi = segs.length - 1;
    while (lo < hi) {
        const mid = (lo + hi + 1) >> 1;
        if (segs[mid].tick <= tick) lo = mid; else hi = mid - 1;
    }
    const s = segs[lo];
    return s.sec + ((tick - s.tick) * s.us) / (1e6 * tl.division);
}

// Index of the last element <= x, or -1. Array must be sorted ascending.
function lowerIndex (arr, x) {
    let lo = 0;
    let hi = arr.length - 1;
    let found = -1;
    while (lo <= hi) {
        const mid = (lo + hi) >> 1;
        if (arr[mid] <= x) { found = mid; lo = mid + 1; } else { hi = mid - 1; }
    }
    return found;
}

// ---------------------------------------------------------------------------
// Small statistics helpers

const mean = (xs) => (xs.length ? xs.reduce((s, x) => s + x, 0) / xs.length : 0);

function popSd (xs) {
    if (xs.length < 2) return 0;
    const m = mean(xs);
    return Math.sqrt(xs.reduce((s, x) => s + (x - m) * (x - m), 0) / xs.length);
}

function quantile (sorted, p) {
    const h = (sorted.length - 1) * p;
    const lo = Math.floor(h);
    const hi = Math.ceil(h);
    return sorted[lo] + (sorted[hi] - sorted[lo]) * (h - lo);
}

const round4 = (x) => Math.round(x * 1e4) / 1e4;

// ---------------------------------------------------------------------------
// Drums (GMD beat takes; E-GMD only adds takes whose id is not in GMD)

export function pieceOf (pitch) {
    return PIECE_BY_PITCH.get(pitch) || 'perc';
}

// Slot index of a note in the bar, on the sixteenth grid.
function slotOf (beat, barQ) {
    const slots = Math.round(barQ * 4);
    const pos = ((beat % barQ) + barQ) % barQ;
    return Math.round(pos * 4) % slots;
}

// microtimingSdMs (contract 1). notes: {beat, offMs, piece}.
function microtimingSd (notes, barQ) {
    if (notes.length < MIN_TIMING_NOTES) return null;
    const keyOf = (n) => n.piece + '|' + slotOf(n.beat, barQ);
    const groups = new Map();
    for (const n of notes) {
        const k = keyOf(n);
        const g = groups.get(k) || { sum: 0, n: 0 };
        g.sum += n.offMs;
        g.n++;
        groups.set(k, g);
    }
    const residuals = notes.map((n) => {
        const g = groups.get(keyOf(n));
        return n.offMs - g.sum / g.n;
    });
    return popSd(residuals);
}

// Local reference times (contract 2): for grid point g = i * step, the median start of the
// measured notes within LOCAL_TOL beats of g, or g itself when there are none. Consecutive
// windows are at least 0.2 beats apart, so the references are monotone.
const LOCAL_TOL = 0.15;

function median (sorted) {
    const m = sorted.length >> 1;
    return sorted.length % 2 ? sorted[m] : (sorted[m - 1] + sorted[m]) / 2;
}

function localRefs (sortedBeats, step, count) {
    const refs = new Array(count);
    for (let i = 0; i < count; i++) {
        const g = i * step;
        const lo = lowerIndex(sortedBeats, g - LOCAL_TOL - 1e-9) + 1;
        const hi = lowerIndex(sortedBeats, g + LOCAL_TOL);
        refs[i] = hi < lo ? g : median(sortedBeats.slice(lo, hi + 1));
    }
    return refs;
}

// Position of x inside its local interval [refs[k], refs[k+1]), as a fraction; null before the first reference.
function localPosition (x, refs) {
    const k = lowerIndex(refs, x);
    if (k < 0 || k + 1 >= refs.length) return null;
    return (x - refs[k]) / (refs[k + 1] - refs[k]);
}

// swingRatio8 (subdivision 8) and swingRatio16 (subdivision 16), contract 2.
// list must already hold only hats and ride, with sBeat and sEighth set from localPosition.
function swingValue (list, subdivision) {
    const vals = [];
    for (const n of list) {
        const pos = subdivision === 8 ? n.sBeat : n.sEighth;
        if (pos !== null && pos >= SWING_LO && pos <= SWING_HI) vals.push(pos);
    }
    return vals.length >= MIN_TIMING_NOTES ? mean(vals) : null;
}

// ghostVelocityGap (contract 4).
function ghostGap (snares) {
    const acc = snares.filter((n) => n.velocity >= 70).map((n) => n.velocity);
    const ghost = snares.filter((n) => n.velocity < 50).map((n) => n.velocity);
    if (acc.length < 2 || ghost.length < 2) return null;
    return mean(acc) - mean(ghost);
}

// Fill bar test used on corpus files (contract 6, revised): the last 2 beats hold 2+ toms, or
// 4+ snares at v >= 50 AND at least twice as many such snares as the first 2 beats of the bar.
function isFillBar (list, b, barQ) {
    const end = (b + 1) * barQ;
    const lastStart = Math.max(b * barQ, end - 2);
    const firstEnd = Math.min(b * barQ + 2, end);
    let toms = 0;
    let lastSnares = 0;
    let firstSnares = 0;
    for (const n of list) {
        if (n.piece === 'tom' && n.beat >= lastStart && n.beat < end) toms++;
        if (n.piece !== 'snare' || n.velocity < 50) continue;
        if (n.beat >= lastStart && n.beat < end) lastSnares++;
        if (n.beat >= b * barQ && n.beat < firstEnd) firstSnares++;
    }
    return toms >= 2 || (lastSnares >= 4 && lastSnares >= 2 * firstSnares);
}

// Analyses one drum performance and adds one sample per 2-bar window.
// Returns the number of windows added.
function analyseDrumPerformance (midi, meta, family, source, bank) {
    const barQ = meta.barQ;
    const tl = timeline(midi, meta.bpm);
    const notes = midi.notes.map((n) => {
        const beat = n.tick / midi.division;
        const grid = Math.round(beat / GRID) * GRID;
        return {
            beat,
            velocity: n.velocity,
            piece: pieceOf(n.pitch),
            offMs: (secondsAt(tl, n.tick) - secondsAt(tl, grid * midi.division)) * 1000,
        };
    });
    if (notes.length === 0) return 0;

    const maxBeat = notes[notes.length - 1].beat;
    const bars = Math.floor(maxBeat / barQ) + 1;
    const byBar = Array.from({ length: bars }, () => []);
    for (const n of notes) byBar[Math.floor(n.beat / barQ)].push(n);
    const crashBeats = notes.filter((n) => n.piece === 'crash').map((n) => n.beat);
    const fill = byBar.map((list, b) => isFillBar(list, b, barQ));

    // Swing positions use the local beat and eighth references of the measured set (hats and ride).
    const measured = notes.filter((n) => n.piece === 'hat' || n.piece === 'ride');
    const measuredBeats = measured.map((n) => n.beat).sort((a, b) => a - b);
    const beatRefs = localRefs(measuredBeats, 1, Math.ceil(maxBeat) + 2);
    const eighthRefs = localRefs(measuredBeats, 0.5, 2 * Math.ceil(maxBeat) + 4);
    for (const n of measured) {
        n.sBeat = localPosition(n.beat, beatRefs);
        n.sEighth = localPosition(n.beat, eighthRefs);
    }

    const windows = Math.floor(bars / DRUM_WINDOW_BARS);
    for (let w = 0; w < windows; w++) {
        const b0 = w * DRUM_WINDOW_BARS;
        const b1 = b0 + DRUM_WINDOW_BARS;
        const wn = [];
        for (let b = b0; b < b1; b++) for (const n of byBar[b]) wn.push(n);
        const snares = wn.filter((n) => n.piece === 'snare');
        const timekeepers = wn.filter((n) => n.piece === 'hat' || n.piece === 'ride');

        bank.add(family, 'microtimingSdMs', microtimingSd(wn, barQ), source);
        bank.add(family, 'swingRatio8', swingValue(timekeepers, 8), source);
        bank.add(family, 'swingRatio16', swingValue(timekeepers, 16), source);
        bank.add(family, 'ghostVelocityGap', ghostGap(snares), source);
        bank.add(family, 'ghostDensityPer2Bars',
            snares.filter((n) => n.velocity < 50).length / DRUM_WINDOW_BARS * 2, source);

        let fills = 0;
        for (let b = b0; b < b1; b++) if (fill[b]) fills++;
        bank.add(family, 'fillRate', fills / DRUM_WINDOW_BARS, source);

        let landings = 0;
        let plain = 0;
        for (let b = b0; b < b1; b++) {
            if (b < 1 || !fill[b - 1]) continue;
            landings++;
            const downbeat = b * barQ;
            if (!crashBeats.some((c) => Math.abs(c - downbeat) <= CRASH_BEAT_TOL)) plain++;
        }
        bank.add(family, 'plainLandingRate', landings > 0 ? plain / landings : null, source);
    }
    return windows;
}

// ---------------------------------------------------------------------------
// Keys (MAESTRO and POP909)

// Chord groups (contract 13): notes starting within 30 ms, 2 or more notes.
function chordGroups (notes) {
    const groups = [];
    let i = 0;
    while (i < notes.length) {
        const start = notes[i].sec;
        let j = i;
        while (j < notes.length && notes[j].sec - start <= CHORD_GROUP_SEC) j++;
        if (j - i >= 2) {
            const slice = notes.slice(i, j);
            groups.push({
                sec: start,
                pos: slice[0].pos,
                pitches: slice.map((n) => n.pitch),
                pcs: new Set(slice.map((n) => n.pitch % 12)),
            });
        }
        i = j;
    }
    return groups;
}

// Voice-leading step between two chords (contract 13).
function voiceStep (a, b) {
    let sum = 0;
    for (const x of b) {
        let m = Infinity;
        for (const y of a) m = Math.min(m, Math.abs(x - y));
        sum += m;
    }
    return sum / b.length;
}

// Interval violations inside one chord group (contract 14).
function lowViolations (pitches) {
    let count = 0;
    for (let i = 0; i < pitches.length; i++) {
        for (let j = i + 1; j < pitches.length; j++) {
            const lo = Math.min(pitches[i], pitches[j]);
            const hi = Math.max(pitches[i], pitches[j]);
            if (hi >= LOW_KEY_LIMIT) continue;
            if (!CONSONANT_LOW_INTERVALS.has(hi - lo)) count++;
        }
    }
    return count;
}

function pcDifference (a, b) {
    let d = 0;
    for (const x of a) if (!b.has(x)) d++;
    for (const x of b) if (!a.has(x)) d++;
    return d;
}

// MAESTRO has no chord annotation: a change is a new chord group whose pitch-class
// set differs from the previous group by 2 or more pitch classes (symmetric difference).
function changesFromGroups (groups) {
    const out = [];
    for (let i = 1; i < groups.length; i++) {
        if (pcDifference(groups[i - 1].pcs, groups[i].pcs) >= 2) {
            out.push({ sec: groups[i].sec, pos: groups[i].pos });
        }
    }
    return out;
}

// Microtiming of keys notes against the annotated beat grid (contract 1, POP909 only).
function keyOffsets (notes, secOfPos) {
    for (const n of notes) {
        const grid = Math.round(n.pos * 4) / 4;
        n.offMs = (n.sec - secOfPos(grid)) * 1000;
    }
}

// Analyses one keys performance and adds one sample per complete 4-bar window.
// job: { notes: [{sec, pos, pitch, velocity}] sorted by sec,
//        lifts: sorted seconds of CC64 values below 64, hasPedal: boolean,
//        changes: [{sec, pos}] or null (derive from chord groups),
//        chordAt: fn(sec) -> Set of pitch classes or null, or null,
//        secOfPos: fn(pos) -> seconds, or null (no beat grid),
//        barQ: bar length in quarter beats }
function analyseKeys (job, family, source, bank) {
    const W = KEY_WINDOW_BARS * job.barQ;
    let maxPos = 0;
    for (const n of job.notes) if (n.pos > maxPos) maxPos = n.pos;
    const windows = Math.floor(maxPos / W);
    if (windows < 1) return 0;

    const groups = chordGroups(job.notes);
    const changes = job.changes || changesFromGroups(groups);
    const bucket = (pos) => Math.floor(pos / W);

    const groupsBy = Array.from({ length: windows }, () => []);
    const changesBy = Array.from({ length: windows }, () => []);
    const notesBy = Array.from({ length: windows }, () => []);
    const pairsBy = Array.from({ length: windows }, () => []);

    for (let j = 0; j < groups.length; j++) {
        const w = bucket(groups[j].pos);
        if (w < windows) groupsBy[w].push(groups[j]);
        if (j >= 1 && w < windows && bucket(groups[j - 1].pos) === w) {
            pairsBy[w].push(voiceStep(groups[j - 1].pitches, groups[j].pitches));
        }
    }
    for (const c of changes) {
        const w = bucket(c.pos);
        if (w >= 0 && w < windows) changesBy[w].push(c);
    }
    if (job.secOfPos) keyOffsets(job.notes.filter((n) => bucket(n.pos) < windows), job.secOfPos);
    for (const n of job.notes) {
        const w = bucket(n.pos);
        if (w >= 0 && w < windows) notesBy[w].push(n);
    }

    const hasLift = (t) => {
        const i = lowerIndex(job.lifts, t - PEDAL_SEC);
        const k = i + 1;
        return k < job.lifts.length && job.lifts[k] <= t + PEDAL_SEC;
    };

    for (let w = 0; w < windows; w++) {
        bank.add(family, 'voiceLeadingStep', pairsBy[w].length ? mean(pairsBy[w]) : null, source);

        bank.add(family, 'lowIntervalViolations',
            groupsBy[w].length ? groupsBy[w].reduce((s, g) => s + lowViolations(g.pitches), 0) : null, source);

        if (job.hasPedal) {
            const ch = changesBy[w];
            const lifted = ch.filter((c) => hasLift(c.sec)).length;
            bank.add(family, 'pedalLiftClarity', ch.length ? lifted / ch.length : null, source);
        }

        if (job.chordAt) {
            let tones = 0;
            let total = 0;
            for (const n of notesBy[w]) {
                const pcs = job.chordAt(n.sec);
                if (!pcs) continue;
                total++;
                if (pcs.has(n.pitch % 12)) tones++;
            }
            bank.add(family, 'chordToneShare', total ? tones / total : null, source);
        }

        if (job.secOfPos) {
            const timed = notesBy[w].map((n) => ({ beat: n.pos, offMs: n.offMs, piece: 'keys' }));
            bank.add(family, 'microtimingSdMs', microtimingSd(timed, job.barQ), source);
        }
    }
    return windows;
}

// ---------------------------------------------------------------------------
// POP909 annotations: beat times with downbeat flags, and chord spans

function parseBeatFile (text) {
    const times = [];
    const downbeats = [];
    for (const line of text.split(/\r?\n/)) {
        const f = line.trim().split(/\s+/);
        if (f.length < 3 || !Number.isFinite(Number(f[0]))) continue;
        times.push(Number(f[0]));
        if (Number(f[2]) >= 0.5) downbeats.push(times.length - 1);
    }
    return { times, downbeats };
}

// Beat coordinates: pos 0 is the first downbeat, 1 is one annotated beat later.
function makeBeatMap (times, d0) {
    const n = times.length;
    const clamp = (i) => Math.min(Math.max(i, 0), n - 2);
    return {
        posOfSec (s) {
            const i = clamp(lowerIndex(times, s));
            return i + (s - times[i]) / (times[i + 1] - times[i]) - d0;
        },
        secOfPos (pos) {
            const p = pos + d0;
            const i = clamp(Math.floor(p));
            return times[i] + (p - i) * (times[i + 1] - times[i]);
        },
    };
}

const ROOT_PC = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };

// Chord tone intervals for a quality string. Approximate for extended chords (see README).
function chordIntervals (q) {
    let third = 4;
    let fifth = 7;
    if (q.startsWith('sus2')) third = 2;
    else if (q.startsWith('sus4')) third = 5;
    else if (/^(min|m(?!aj))/.test(q)) third = 3;
    if (/^(dim|hdim)/.test(q)) { third = 3; fifth = 6; }
    if (q.startsWith('aug')) fifth = 8;
    const ints = [0, third, fifth];
    if (q.includes('add9')) ints.push(2);
    else if (/maj7|maj9|maj13|minmaj|mmaj/.test(q)) ints.push(11);
    else if (/dim7/.test(q)) ints.push(9);
    else if (/7|9|11|13/.test(q)) ints.push(10);
    else if (/6/.test(q)) ints.push(9);
    return ints;
}

// "C#:min7/3" to the pitch-class set of the chord; null for N.C. or unparseable names.
function parseChord (name) {
    const m = /^([A-G])(#|b)?:(.+)$/.exec(name);
    if (!m) return null;
    const root = ((ROOT_PC[m[1]] + (m[2] === '#' ? 1 : m[2] === 'b' ? -1 : 0)) % 12 + 12) % 12;
    const quality = m[3].split('/')[0].replace(/\(.*$/, '');
    return new Set(chordIntervals(quality).map((i) => (root + i) % 12));
}

function parseChordFile (text) {
    const spans = [];
    for (const line of text.split(/\r?\n/)) {
        const f = line.trim().split(/\s+/);
        if (f.length < 3 || !Number.isFinite(Number(f[0]))) continue;
        spans.push({ start: Number(f[0]), end: Number(f[1]), name: f[2], pcs: parseChord(f[2]) });
    }
    spans.sort((a, b) => a.start - b.start);
    return spans;
}

function makeChordLookup (spans) {
    const starts = spans.map((s) => s.start);
    return (sec) => {
        const i = lowerIndex(starts, sec);
        if (i < 0) return null;
        const s = spans[i];
        return sec < s.end ? s.pcs : null;
    };
}

// ---------------------------------------------------------------------------
// Dataset discovery

function csvKind (file) {
    const fd = fs.openSync(file, 'r');
    try {
        const buf = Buffer.alloc(4096);
        const n = fs.readSync(fd, buf, 0, buf.length, 0);
        const header = buf.toString('utf8', 0, n).split(/\r?\n/)[0];
        if (header.includes('kit_name')) return 'egmd';
        if (header.includes('beat_type') && header.includes('midi_filename')) return 'gmd';
        if (header.includes('canonical_composer')) return 'maestro';
    } finally {
        fs.closeSync(fd);
    }
    return null;
}

function discover (root) {
    const found = {};
    const walk = (dir, depth) => {
        let entries;
        try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
        entries.sort((a, b) => (a.name < b.name ? -1 : a.name > b.name ? 1 : 0));
        for (const e of entries) {
            const p = path.join(dir, e.name);
            if (e.isDirectory()) {
                if (e.name === 'POP909') {
                    if (!found.pop909) found.pop909 = p;
                } else if (depth < 4 && e.name !== 'versions') {
                    walk(p, depth + 1);
                }
            } else if (e.isFile() && e.name.endsWith('.csv')) {
                const kind = csvKind(p);
                if (kind && !found[kind]) found[kind] = { dir: path.dirname(p), csv: p };
            }
        }
    };
    walk(root, 0);
    return found;
}

// ---------------------------------------------------------------------------
// Dataset passes

function barQuarters (timeSignature) {
    const m = /^(\d+)-(\d+)$/.exec(timeSignature || '');
    if (!m) return 4;
    return Number(m[1]) * 4 / Number(m[2]);
}

function readMidiFile (file) {
    try {
        return parseMidi(fs.readFileSync(file));
    } catch (err) {
        if (err instanceof SkipFile) return { skip: err.message };
        throw err;
    }
}

function passGmd (found, bank, skips) {
    const { header, rows } = parseCsv(fs.readFileSync(found.csv, 'utf8'));
    if (!header.includes('beat_type')) throw new Error('unexpected GMD header');
    const beatIds = new Set();
    for (const r of rows) {
        if (r.beat_type !== 'beat') continue;
        beatIds.add(r.id);
        const family = GMD_FAMILY[r.style.split('/')[0]];
        if (!family) { skips.add('gmd: style not used'); continue; }
        const midi = readMidiFile(path.join(found.dir, r.midi_filename));
        if (midi.skip) { skips.add('gmd: ' + midi.skip); continue; }
        const windows = analyseDrumPerformance(midi, {
            barQ: barQuarters(r.time_signature),
            bpm: Number(r.bpm) || null,
        }, family, 'GMD', bank);
        if (windows > 0) DATASETS.gmd.files++;
    }
    return beatIds;
}

// E-GMD repeats GMD performances on several kits: one take per performance id, and
// ids already present in GMD are skipped (counted, not re-read).
function passEgmd (found, gmdIds, bank, skips) {
    const { rows } = parseCsv(fs.readFileSync(found.csv, 'utf8'));
    const perId = new Map();
    for (const r of rows) {
        if (r.beat_type !== 'beat') continue;
        const prev = perId.get(r.id);
        if (!prev || r.midi_filename < prev.midi_filename) perId.set(r.id, r);
    }
    for (const [id, r] of [...perId.entries()].sort((a, b) => (a[0] < b[0] ? -1 : 1))) {
        if (gmdIds.has(id)) { skips.add('egmd: performance already in GMD'); continue; }
        const family = GMD_FAMILY[r.style.split('/')[0]];
        if (!family) { skips.add('egmd: style not used'); continue; }
        const midi = readMidiFile(path.join(found.dir, r.midi_filename));
        if (midi.skip) { skips.add('egmd: ' + midi.skip); continue; }
        const windows = analyseDrumPerformance(midi, {
            barQ: barQuarters(r.time_signature),
            bpm: Number(r.bpm) || null,
        }, family, 'E-GMD', bank);
        if (windows > 0) DATASETS.egmd.files++;
    }
}

function passMaestro (found, bank, skips) {
    const { rows } = parseCsv(fs.readFileSync(found.csv, 'utf8'));
    for (const r of rows) {
        const midi = readMidiFile(path.join(found.dir, r.midi_filename));
        if (midi.skip) { skips.add('maestro: ' + midi.skip); continue; }
        const tl = timeline(midi);
        const notes = midi.notes.map((n) => ({
            sec: secondsAt(tl, n.tick),
            pos: n.tick / midi.division,   // performance beats; 4/4 bars assumed (no grid in MAESTRO)
            pitch: n.pitch,
            velocity: n.velocity,
        }));
        const lifts = midi.cc64.filter((c) => c.value < 64).map((c) => secondsAt(tl, c.tick));
        const windows = analyseKeys({
            notes,
            lifts,
            hasPedal: midi.cc64.length > 0,
            changes: null,
            chordAt: null,
            secOfPos: null,
            barQ: 4,
        }, 'keys-piano', 'MAESTRO', bank);
        if (windows > 0) DATASETS.maestro.files++;
    }
}

function passPop909 (dir, bank, skips) {
    const ids = fs.readdirSync(dir, { withFileTypes: true })
        .filter((e) => e.isDirectory() && /^\d+$/.test(e.name))
        .map((e) => e.name)
        .sort((a, b) => Number(a) - Number(b));
    for (const id of ids) {
        const d = path.join(dir, id);
        const midFile = path.join(d, `${id}.mid`);
        const beatFile = path.join(d, 'beat_midi.txt');
        const chordFile = path.join(d, 'chord_midi.txt');
        if (![midFile, beatFile, chordFile].every((f) => fs.existsSync(f))) { skips.add('pop909: files missing'); continue; }
        const midi = readMidiFile(midFile);
        if (midi.skip) { skips.add('pop909: ' + midi.skip); continue; }
        const piano = midi.trackNames.findIndex((n) => /piano/i.test(n || ''));
        if (piano < 0) { skips.add('pop909: no PIANO track'); continue; }

        const beats = parseBeatFile(fs.readFileSync(beatFile, 'utf8'));
        if (beats.downbeats.length < 2) { skips.add('pop909: fewer than 2 downbeats'); continue; }
        const spacings = beats.downbeats.slice(1).map((d, i) => d - beats.downbeats[i]).sort((a, b) => a - b);
        const bpb = spacings[Math.floor(spacings.length / 2)];
        if (bpb !== 3 && bpb !== 4) { skips.add('pop909: meter not 3/4 or 4/4'); continue; }

        const tl = timeline(midi);
        const bm = makeBeatMap(beats.times, beats.downbeats[0]);
        const spans = parseChordFile(fs.readFileSync(chordFile, 'utf8'));
        const notes = midi.notes.filter((n) => n.track === piano).map((n) => {
            const sec = secondsAt(tl, n.tick);
            return { sec, pos: bm.posOfSec(sec), pitch: n.pitch, velocity: n.velocity };
        }).filter((n) => n.pos >= 0);
        const changes = [];
        for (let i = 1; i < spans.length; i++) {
            if (spans[i].name === spans[i - 1].name || spans[i].name === 'N') continue;
            const pos = bm.posOfSec(spans[i].start);
            if (pos >= 0) changes.push({ sec: spans[i].start, pos });
        }
        const pedal = midi.cc64.filter((c) => c.track === piano);
        const windows = analyseKeys({
            notes,
            lifts: pedal.filter((c) => c.value < 64).map((c) => secondsAt(tl, c.tick)),
            hasPedal: pedal.length > 0,
            changes,
            chordAt: makeChordLookup(spans),
            secOfPos: bm.secOfPos,
            barQ: bpb,
        }, 'keys-pop', 'POP909', bank);
        if (windows > 0) DATASETS.pop909.files++;
    }
}

// ---------------------------------------------------------------------------
// Output

class Bank {
    constructor () { this.cells = new Map(); }

    add (family, metric, value, source) {
        if (value === null || value === undefined || !Number.isFinite(value)) return;
        const key = family + '\u0000' + metric;
        let cell = this.cells.get(key);
        if (!cell) {
            cell = { family, metric, values: [], sources: new Set() };
            this.cells.set(key, cell);
        }
        cell.values.push(value);
        cell.sources.add(source);
    }
}

function bandFromValues (values, source) {
    const sorted = values.slice().sort((a, b) => a - b);
    const q = (p) => round4(quantile(sorted, p));
    return {
        n: sorted.length,
        p10: q(0.10), p15: q(0.15), p20: q(0.20), p50: q(0.50),
        p80: q(0.80), p85: q(0.85), p90: q(0.90),
        source,
    };
}

// Fallback band: p15 and p85 are the published range ends; the other percentiles are
// linear between them (not published). n is 0 because no samples were measured.
function fallbackBand ([p15, p85], unitShare = false) {
    const range = p85 - p15;
    const at = (p) => {
        const v = p15 + ((p - 0.15) / 0.70) * range;
        return unitShare ? Math.min(Math.max(v, 0), 1) : v;
    };
    return {
        n: 0,
        p10: round4(at(0.10)), p15: round4(p15), p20: round4(at(0.20)), p50: round4(at(0.50)),
        p80: round4(at(0.80)), p85: round4(p85), p90: round4(at(0.90)),
        source: 'fallback',
    };
}

// Sorts object keys recursively so the JSON is deterministic.
function sortDeep (value) {
    if (Array.isArray(value)) return value.map(sortDeep);
    if (value && typeof value === 'object') {
        const out = {};
        for (const k of Object.keys(value).sort()) out[k] = sortDeep(value[k]);
        return out;
    }
    return value;
}

function buildFamilies (bank, rows) {
    const families = {};
    const put = (family, metric, band) => {
        families[family] ||= {};
        if (families[family][metric]) throw new Error(`duplicate band ${family}.${metric}`);
        families[family][metric] = band;
        rows.push({ family, metric, band });
    };
    const gated = (family, metric) => Boolean(GATE_FALLBACK_KEYS[family]?.[metric]);
    const cells = [...bank.cells.values()];
    for (const cell of cells) {
        if (cell.values.length < MIN_SAMPLES) continue;
        const band = bandFromValues(cell.values, [...cell.sources].sort().join('+'));
        let metric = cell.metric;
        if (INFORMATIVE.has(cell.family + '|' + cell.metric)) {
            band.informative = true;
            // A gated metric keeps its informative corpus band under "<metric>.corpus";
            // the gate itself is the metric name the C++ side reads.
            if (gated(cell.family, cell.metric)) metric = cell.metric + '.corpus';
        }
        put(cell.family, metric, band);
    }
    for (const [family, metrics] of Object.entries(GATE_FALLBACK_KEYS)) {
        for (const [metric, range] of Object.entries(metrics)) put(family, metric, fallbackBand(range, true));
    }
    for (const [family, metrics] of Object.entries(FALLBACK_DRUMS)) {
        for (const [metric, range] of Object.entries(metrics)) put(family, metric, fallbackBand(range));
    }
    for (const family of new Set(Object.values(BASS_FAMILY))) {
        for (const [metric, range] of Object.entries(FALLBACK_BASS)) put(family, metric, fallbackBand(range));
    }
    return families;
}

function styleFamilies () {
    return sortDeep({
        drummer: DRUMMER_FAMILY,
        bass: BASS_FAMILY,
        keys: KEYS_FAMILY,
    });
}

function printSummary (rows, skips) {
    const pad = (s, n) => String(s).padEnd(n);
    const num = (x) => (x === undefined ? '' : String(x));
    console.log(pad('family', 18) + pad('metric', 22) + pad('n', 8) + pad('p15', 10) + pad('p50', 10) + pad('p85', 10) + 'source');
    for (const r of rows) {
        const b = r.band;
        console.log(pad(r.family, 18) + pad(r.metric, 22) + pad(b.n, 8) + pad(num(b.p15), 10)
            + pad(num(b.p50), 10) + pad(num(b.p85), 10) + b.source);
    }
    if (skips.size) {
        console.log('\nskipped (reason: count)');
        for (const [reason, count] of [...skips.entries()].sort((a, b) => b[1] - a[1])) {
            console.log(`  ${reason}: ${count}`);
        }
    }
}

// ---------------------------------------------------------------------------
// Main

function parseArgs (argv) {
    const args = { raw: null, out: null };
    for (let i = 2; i < argv.length; i++) {
        if (argv[i] === '--raw') args.raw = argv[++i];
        else if (argv[i] === '--out') args.out = argv[++i];
        else throw new Error('unknown argument ' + argv[i]);
    }
    if (!args.raw || !args.out) {
        throw new Error('usage: node scripts/corpus/build-player-bands.mjs --raw <folder> --out <file>');
    }
    return args;
}

function main () {
    const started = Date.now();
    const args = parseArgs(process.argv);
    const raw = path.resolve(args.raw);
    const out = path.resolve(args.out);
    const found = discover(raw);
    for (const k of ['gmd', 'egmd', 'maestro', 'pop909']) {
        if (!found[k]) console.warn(`warning: dataset ${k} not found under ${raw}`);
    }

    const bank = new Bank();
    const skips = new Map();
    const note = (reason) => skips.set(reason, (skips.get(reason) || 0) + 1);
    const skipSet = { add: note };

    let gmdIds = new Set();
    if (found.gmd) gmdIds = passGmd(found.gmd, bank, skipSet);
    if (found.egmd) passEgmd(found.egmd, gmdIds, bank, skipSet);
    if (found.maestro) passMaestro(found.maestro, bank, skipSet);
    if (found.pop909) passPop909(found.pop909, bank, skipSet);

    const rows = [];
    const families = buildFamilies(bank, rows);
    const doc = sortDeep({
        version: 1,
        generatedBy: 'scripts/corpus/build-player-bands.mjs',
        datasets: [DATASETS.gmd, DATASETS.egmd, DATASETS.maestro, DATASETS.pop909],
        styleFamilies: styleFamilies(),
        families,
    });
    fs.mkdirSync(path.dirname(out), { recursive: true });
    fs.writeFileSync(out, JSON.stringify(doc, null, 2) + '\n');

    rows.sort((a, b) => (a.family < b.family ? -1 : a.family > b.family ? 1 : (a.metric < b.metric ? -1 : 1)));
    printSummary(rows, skips);
    console.log(`\nwrote ${out} (${rows.length} bands) in ${((Date.now() - started) / 1000).toFixed(1)} s`);
}

const isMain = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (isMain) main();
