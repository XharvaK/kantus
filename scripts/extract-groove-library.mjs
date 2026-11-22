#!/usr/bin/env node
/**
 * Builds resources/drummer/groove_library.bin from the Magenta Groove corpus
 * (Gillick, Roberts, Engel, Eck, Bamman; Google Magenta, 2019; CC BY 4.0).
 *
 *   node scripts/extract-groove-library.mjs [corpusDir] [outFile]
 *
 * Deterministic: the same corpus always gives a byte identical file.
 * No npm dependencies; the MIDI reader is included below.
 */

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const scriptDir = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(scriptDir, '..');
const home = process.env.USERPROFILE || process.env.HOME || '';

const corpusDir = process.argv[2]
    ? path.resolve(process.argv[2])
    : path.join(home, 'Documents', 'Kantus', 'Content', 'Groove', 'groove');
const outFile = process.argv[3]
    ? path.resolve(process.argv[3])
    : path.join(repoRoot, 'resources', 'drummer', 'groove_library.bin');

// ---------------------------------------------------------------------------
// Constants

const TPQ = 480;
const BAR = 4 * TPQ;          // 1920
const EARLY = 60;             // event window shifted half a 16th early
const EIGHTH = 240;
const SIXTEENTH = 120;
const MAX_PHRASES = 16;
const MAX_LIMIT_BYTES = 1500000;

const PIECE_SNARE = 1;
const PIECE_HAT_CLOSED = 4;
const PIECE_HAT_PEDAL = 6;

const PIECE_BY_NOTE = new Map([
    [36, 0], [38, 1], [40, 2], [37, 3],
    [42, 4], [22, 4], [46, 5], [26, 5], [44, 6],
    [48, 7], [50, 7], [45, 8], [47, 8], [43, 9], [58, 9],
    [49, 10], [55, 10], [57, 11], [52, 11], [51, 12], [59, 12], [53, 13],
]);

const isHat = (p) => p === 4 || p === 5 || p === 6;
const isTom = (p) => p === 7 || p === 8 || p === 9;
const isCrash = (p) => p === 10 || p === 11;
const isKickOrSnare = (p) => p === 0 || p === 1;
const isDynamic = (p) => p === 0 || p === 1 || p === 2;

const clamp255 = (v) => Math.max(0, Math.min(255, Math.round(v)));
const mean = (xs) => (xs.length ? xs.reduce((s, x) => s + x, 0) / xs.length : 0);
const stddev = (xs) => {
    if (xs.length < 2) return 0;
    const m = mean(xs);
    return Math.sqrt(xs.reduce((s, x) => s + (x - m) * (x - m), 0) / xs.length);
};
const nearestGridDistance = (tick, grid) => Math.abs(tick - Math.round(tick / grid) * grid);
const cmpEvent = (a, b) => (a.tick - b.tick) || (a.piece - b.piece)
    || (a.velocity - b.velocity) || (a.openness - b.openness);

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
    return rows.map((cells) => {
        const o = {};
        header.forEach((name, i) => { o[name] = cells[i] ?? ''; });
        return o;
    });
}

// ---------------------------------------------------------------------------
// Minimal Standard MIDI File reader (format 0 and 1)

class SkipFile extends Error {}

const KIND_CC4 = 0;     // sorts before notes at the same tick: "at or before"
const KIND_NOTE = 1;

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

function parseTrack (buf, start, end, ctx) {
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
            if (type === 0x58 && n >= 2 && ctx.timeSig === null) {
                ctx.timeSig = [buf[state.pos], 2 ** buf[state.pos + 1]];
            }
            if (type === 0x51) ctx.tempoEvents++;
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
            const scaled = Math.round(tick * TPQ / ctx.division);
            if (type === 0x90 && b > 0) {
                ctx.raw.push({ tick: scaled, kind: KIND_NOTE, order: ctx.order++, channel, note: a, velocity: b });
            } else if (type === 0xb0 && a === 4) {
                ctx.raw.push({ tick: scaled, kind: KIND_CC4, order: ctx.order++, channel, value: b });
            }
            // note on with velocity 0 and note off are not events
        } else {
            throw new SkipFile('bad-status');
        }
    }
}

function readMidi (buf) {
    if (buf.length < 14 || buf.toString('latin1', 0, 4) !== 'MThd') throw new SkipFile('not-midi');
    const headerLength = buf.readUInt32BE(4);
    if (headerLength < 6 || 8 + headerLength > buf.length) throw new SkipFile('truncated');
    const format = buf.readUInt16BE(8);
    const division = buf.readUInt16BE(12);
    if (format !== 0 && format !== 1) throw new SkipFile('format-' + format);
    if (division === 0 || (division & 0x8000) !== 0) throw new SkipFile('smpte-division');

    const ctx = { division, raw: [], order: 0, timeSig: null, tempoEvents: 0 };
    let pos = 8 + headerLength;
    while (pos < buf.length) {
        if (pos + 8 > buf.length) throw new SkipFile('truncated');
        const id = buf.toString('latin1', pos, pos + 4);
        const length = buf.readUInt32BE(pos + 4);
        pos += 8;
        if (pos + length > buf.length) throw new SkipFile('truncated');
        if (id === 'MTrk') parseTrack(buf, pos, pos + length, ctx);
        pos += length;
    }

    // One timeline over all tracks: sort by time, CC4 before notes at equal ticks.
    ctx.raw.sort((x, y) => (x.tick - y.tick) || (x.kind - y.kind) || (x.order - y.order));
    const notes = [];
    let cc4 = 127;
    for (const ev of ctx.raw) {
        if (ev.kind === KIND_CC4) cc4 = ev.value;
        else notes.push({ tick: ev.tick, note: ev.note, velocity: ev.velocity, cc4 });
    }
    return { timeSig: ctx.timeSig, notes, tempoEvents: ctx.tempoEvents };
}

// ---------------------------------------------------------------------------
// Bars and events

// Bar index uses the window shifted half a 16th early; tick is relative to the bar start.
function groupBars (events) {
    const bars = new Map();
    for (const ev of events) {
        const index = Math.floor((ev.abs + EARLY) / BAR);
        const tick = ev.abs - index * BAR;
        let list = bars.get(index);
        if (!list) { list = []; bars.set(index, list); }
        list.push({ tick, piece: ev.piece, velocity: ev.velocity, openness: ev.openness });
    }
    return bars;
}

function describePhrase (events) {
    const density = clamp255(events.filter((e) => e.piece !== PIECE_HAT_PEDAL).length / 2);

    const kickSnare = events.filter((e) => isKickOrSnare(e.piece));
    const syncopated = kickSnare.filter((e) => nearestGridDistance(e.tick, EIGHTH) > 40).length;
    const syncopation = kickSnare.length ? clamp255(255 * syncopated / kickSnare.length) : 0;

    const dynamic = events.filter((e) => isDynamic(e.piece)).map((e) => e.velocity);
    const meanVelocity = clamp255(mean(dynamic));

    const ghostCount = clamp255(events.filter((e) => e.piece === PIECE_SNARE && e.velocity < 50).length);

    const hatClosedVel = events.filter((e) => e.piece === PIECE_HAT_CLOSED).map((e) => e.velocity);
    const hatVelSd = clamp255(stddev(hatClosedVel));

    const tomCount = events.filter((e) => isTom(e.piece)).length;
    const crashOffBar = events.some((e) => isCrash(e.piece) && nearestGridDistance(e.tick, BAR) > EARLY);
    const hasCrash = events.some((e) => isCrash(e.piece));
    const rideCount = events.filter((e) => e.piece === 12 || e.piece === 13).length;
    const oddSixteenthHats = events.filter((e) => isHat(e.piece)
        && Math.abs(((e.tick % EIGHTH) + EIGHTH) % EIGHTH - SIXTEENTH) <= 40).length;

    let flags = 0;
    if (tomCount >= 3 || crashOffBar) flags |= 1;
    if (hasCrash) flags |= 2;
    if (rideCount >= 4) flags |= 4;
    if (oddSixteenthHats / 2 >= 4) flags |= 8;

    return { density, syncopation, meanVelocity, ghostCount, hatVelSd, flags };
}

// Two-bar phrases on a fixed grid from the first kick or snare bar.
function beatPhrases (bars) {
    const keys = [...bars.keys()].sort((a, b) => a - b);
    const usable = (k) => (bars.get(k) || []).length >= 4;
    const hasDownbeatHit = (k) => bars.get(k).some((e) => isKickOrSnare(e.piece) && Math.abs(e.tick) <= EARLY);

    let start = null;
    for (const k of keys) {
        if (usable(k) && hasDownbeatHit(k)) { start = k; break; }
    }
    if (start === null) return [];

    const last = keys[keys.length - 1];
    const phrases = [];
    for (let k = start; k + 1 <= last && phrases.length < MAX_PHRASES; k += 2) {
        if (!usable(k) || !usable(k + 1)) continue;
        const events = [];
        for (const b of [k, k + 1]) {
            for (const e of bars.get(b)) {
                events.push({ tick: e.tick + (b - k) * BAR, piece: e.piece, velocity: e.velocity, openness: e.openness });
            }
        }
        events.sort(cmpEvent);
        phrases.push({ events, descriptors: describePhrase(events) });
    }
    return phrases;
}

// Fill: the landing is the last bar start (not the first bar) with a kick, crash or crash2
// at its start. Without one, the landing is the end of the last bar.
function fillFromBars (bars) {
    const keys = [...bars.keys()].sort((a, b) => a - b);
    if (keys.length === 0) return null;
    const first = keys[0];
    const last = keys[keys.length - 1];

    let landing = null;
    for (let i = keys.length - 1; i >= 0; i--) {
        const k = keys[i];
        if (k === first) break;
        const hit = bars.get(k).some((e) => (e.piece === 0 || isCrash(e.piece)) && Math.abs(e.tick) <= EARLY);
        if (hit) { landing = k; break; }
    }

    const landingBar = landing !== null ? landing : last + 1;
    const fillBar = landingBar - 1;

    const fillEvents = (bars.get(fillBar) || []).map((e) => ({
        tick: e.tick, piece: e.piece, velocity: e.velocity, openness: e.openness,
    }));
    const landEvents = (bars.get(landingBar) || [])
        .filter((e) => Math.abs(e.tick) <= EARLY)
        .map((e) => ({ tick: BAR + e.tick, piece: e.piece, velocity: e.velocity, openness: e.openness }));
    const events = fillEvents.concat(landEvents).sort(cmpEvent);

    const toms = fillEvents.filter((e) => isTom(e.piece));
    let beat = -1;
    if (toms.length > 0) {
        const firstTom = toms.reduce((m, e) => (e.tick < m.tick ? e : m));
        beat = Math.min(3, Math.max(0, Math.floor(firstTom.tick / TPQ)));
    } else {
        for (let b = 0; b < 4 && beat < 0; b++) {
            const snares = fillEvents.filter((e) => e.piece === PIECE_SNARE
                && e.tick >= b * TPQ && e.tick < (b + 1) * TPQ).length;
            if (snares >= 3) beat = b;
        }
    }
    const lengthBeats = beat < 0 ? 2 : Math.min(4, Math.max(1, 4 - beat));

    return {
        events,
        lengthBeats,
        landsWithCrash: landEvents.some((e) => isCrash(e.piece)),
        density: clamp255(fillEvents.filter((e) => e.piece !== PIECE_HAT_PEDAL).length),
        tomCount: clamp255(toms.length),
        meanVelocity: clamp255(mean(fillEvents.filter((e) => isDynamic(e.piece)).map((e) => e.velocity))),
    };
}

// ---------------------------------------------------------------------------
// Main

function main () {
    const infoPath = path.join(corpusDir, 'info.csv');
    const infoRows = parseCsv(fs.readFileSync(infoPath, 'utf8'));

    const styles = [];
    for (const row of infoRows) {
        const family = row.style.split('/')[0];
        if (!styles.includes(family)) styles.push(family);
    }
    const styleIndex = (family) => styles.indexOf(family);

    const skipped = new Map();
    const skip = (reason) => skipped.set(reason, (skipped.get(reason) || 0) + 1);
    const dropped = new Map();
    let filesRead = 0;
    let timeSigMismatch = 0;

    const performances = [];
    const fills = [];

    const sortedRows = [...infoRows].sort((a, b) => (a.id < b.id ? -1 : a.id > b.id ? 1 : 0));

    for (const row of sortedRows) {
        if (row.time_signature !== '4-4') { skip('time_signature_not_4-4'); continue; }
        if (row.beat_type !== 'beat' && row.beat_type !== 'fill') { skip('beat_type_' + row.beat_type); continue; }

        const midiPath = path.join(corpusDir, row.midi_filename);
        if (!fs.existsSync(midiPath)) { skip('missing_file'); continue; }

        let midi;
        try {
            midi = readMidi(fs.readFileSync(midiPath));
        } catch (err) {
            if (err instanceof SkipFile) { skip('parse_' + err.message); continue; }
            throw err;
        }
        filesRead++;
        if (midi.timeSig && (midi.timeSig[0] !== 4 || midi.timeSig[1] !== 4)) timeSigMismatch++;

        const events = [];
        for (const n of midi.notes) {
            const piece = PIECE_BY_NOTE.get(n.note);
            if (piece === undefined) {
                dropped.set(n.note, (dropped.get(n.note) || 0) + 1);
                continue;
            }
            const openness = (piece >= 4 && piece <= 6)
                ? clamp255((127 - n.cc4) * 255 / 127)
                : 0;
            events.push({ abs: n.tick, piece, velocity: n.velocity, openness });
        }
        const bars = groupBars(events);
        const drummer = Number(row.drummer.replace(/^drummer/, ''));
        const bpm = Math.round(Number(row.bpm));
        const family = row.style.split('/')[0];

        if (row.beat_type === 'beat') {
            const phrases = beatPhrases(bars);
            let straight = 0;
            let triplet = 0;
            for (const p of phrases) {
                for (const e of p.events) {
                    const m = ((e.tick % TPQ) + TPQ) % TPQ;
                    if (m >= 220 && m <= 260) straight++;
                    else if (m >= 300 && m <= 340) triplet++;
                }
            }
            performances.push({
                id: row.id,
                styleIndex: styleIndex(family),
                drummer,
                bpm,
                swung: triplet > straight && triplet >= 20,
                phrases,
                });
        } else {
            const fill = fillFromBars(bars);
            if (fill === null || fill.events.length === 0) { skip('fill_without_events'); continue; }
            fills.push({ id: row.id, styleIndex: styleIndex(family), drummer, bpm, ...fill });
        }
    }

    // Serialise: events, phrases, performances and fills in id order.
    const eventRecords = [];
    const phraseRecords = [];
    const performanceRecords = [];
    const fillRecords = [];
    const stringParts = [];
    let stringBytes = 0;
    let phraseCount = 0;

    performances.forEach((perf, perfIndex) => {
        const firstPhrase = phraseCount;
        perf.phrases.forEach((phrase, indexInPerformance) => {
            const firstEvent = eventRecords.length;
            for (const e of phrase.events) eventRecords.push(e);
            const d = phrase.descriptors;
            phraseRecords.push({
                performanceIndex: perfIndex,
                indexInPerformance,
                firstEvent,
                eventCount: phrase.events.length,
                ...d,
            });
            phraseCount++;
        });
        const idBytes = Buffer.from(perf.id + '\0', 'utf8');
        performanceRecords.push({
            styleIndex: perf.styleIndex,
            drummer: perf.drummer,
            bpm: perf.bpm,
            firstPhrase,
            phraseCount: perf.phrases.length,
            swung: perf.swung,
            sourceOffset: stringBytes,
        });
        stringParts.push(idBytes);
        stringBytes += idBytes.length;
    });

    for (const fill of fills) {
        const firstEvent = eventRecords.length;
        for (const e of fill.events) eventRecords.push(e);
        fillRecords.push({ ...fill, firstEvent, eventCount: fill.events.length });
    }

    const styleParts = styles.map((name) => {
        const nb = Buffer.from(name, 'utf8');
        if (nb.length > 255) throw new Error('style name too long: ' + name);
        return Buffer.concat([Buffer.from([nb.length]), nb]);
    });
    const styleBlock = Buffer.concat(styleParts);

    const perfBlock = Buffer.alloc(16 * performanceRecords.length);
    performanceRecords.forEach((r, i) => {
        const o = i * 16;
        perfBlock.writeUInt8(r.styleIndex, o);
        perfBlock.writeUInt8(r.drummer, o + 1);
        perfBlock.writeUInt16LE(clamp16(r.bpm), o + 2);
        perfBlock.writeUInt32LE(r.firstPhrase, o + 4);
        perfBlock.writeUInt16LE(r.phraseCount, o + 8);
        perfBlock.writeUInt8(r.swung ? 1 : 0, o + 10);
        perfBlock.writeUInt8(0, o + 11);
        perfBlock.writeUInt32LE(r.sourceOffset, o + 12);
    });

    const phraseBlock = Buffer.alloc(16 * phraseRecords.length);
    phraseRecords.forEach((r, i) => {
        const o = i * 16;
        phraseBlock.writeUInt16LE(r.performanceIndex, o);
        phraseBlock.writeUInt16LE(r.indexInPerformance, o + 2);
        phraseBlock.writeUInt32LE(r.firstEvent, o + 4);
        phraseBlock.writeUInt16LE(r.eventCount, o + 8);
        phraseBlock.writeUInt8(r.density, o + 10);
        phraseBlock.writeUInt8(r.syncopation, o + 11);
        phraseBlock.writeUInt8(r.meanVelocity, o + 12);
        phraseBlock.writeUInt8(r.ghostCount, o + 13);
        phraseBlock.writeUInt8(r.hatVelSd, o + 14);
        phraseBlock.writeUInt8(r.flags, o + 15);
    });

    const fillBlock = Buffer.alloc(16 * fillRecords.length);
    fillRecords.forEach((r, i) => {
        const o = i * 16;
        fillBlock.writeUInt8(r.styleIndex, o);
        fillBlock.writeUInt8(r.drummer, o + 1);
        fillBlock.writeUInt16LE(clamp16(r.bpm), o + 2);
        fillBlock.writeUInt32LE(r.firstEvent, o + 4);
        fillBlock.writeUInt16LE(r.eventCount, o + 8);
        fillBlock.writeUInt8(r.lengthBeats, o + 10);
        fillBlock.writeUInt8(r.landsWithCrash ? 1 : 0, o + 11);
        fillBlock.writeUInt8(r.density, o + 12);
        fillBlock.writeUInt8(r.tomCount, o + 13);
        fillBlock.writeUInt8(r.meanVelocity, o + 14);
        fillBlock.writeUInt8(0, o + 15);
    });

    const eventBlock = Buffer.alloc(5 * eventRecords.length);
    eventRecords.forEach((e, i) => {
        const o = i * 5;
        eventBlock.writeInt16LE(e.tick, o);
        eventBlock.writeUInt8(e.piece, o + 2);
        eventBlock.writeUInt8(e.velocity, o + 3);
        eventBlock.writeUInt8(e.openness, o + 4);
    });

    const stringBlock = Buffer.concat(stringParts);

    const header = Buffer.alloc(32);
    header.write('KGRV', 0, 'latin1');
    header.writeUInt16LE(1, 4);                     // version
    header.writeUInt16LE(TPQ, 6);
    header.writeUInt16LE(styles.length, 8);
    header.writeUInt16LE(performanceRecords.length, 10);
    header.writeUInt32LE(phraseRecords.length, 12);
    header.writeUInt32LE(fillRecords.length, 16);
    header.writeUInt32LE(eventRecords.length, 20);
    header.writeUInt32LE(stringBlock.length, 24);
    header.writeUInt32LE(0, 28);

    const image = Buffer.concat([header, styleBlock, perfBlock, phraseBlock, fillBlock, eventBlock, stringBlock]);

    fs.mkdirSync(path.dirname(outFile), { recursive: true });
    fs.writeFileSync(outFile, image);

    // Summary
    const phraseTotal = phraseRecords.length;
    const swungCount = performanceRecords.filter((r) => r.swung).length;
    const emptyPerformances = performanceRecords.filter((r) => r.phraseCount === 0).length;

    const lines = [];
    lines.push('Groove library extraction');
    lines.push('corpus: ' + corpusDir);
    lines.push('info rows: ' + infoRows.length);
    lines.push('files read: ' + filesRead);
    lines.push('files skipped: ' + [...skipped.values()].reduce((a, b) => a + b, 0));
    for (const [reason, count] of [...skipped.entries()].sort((a, b) => (a[0] < b[0] ? -1 : 1))) {
        lines.push('  ' + reason + ': ' + count);
    }
    lines.push('midi time signature differing from info.csv 4-4: ' + timeSigMismatch);
    lines.push('styles: ' + styles.length + ' (' + styles.join(', ') + ')');
    lines.push('performances: ' + performanceRecords.length + ' (without phrases: ' + emptyPerformances + ')');
    lines.push('phrases: ' + phraseTotal);
    lines.push('fills: ' + fillRecords.length);
    lines.push('events: ' + eventRecords.length);
    lines.push('swung performances: ' + swungCount);
    lines.push('dropped notes by TD-11 number:');
    for (const [note, count] of [...dropped.entries()].sort((a, b) => a[0] - b[0])) {
        lines.push('  ' + note + ': ' + count);
    }
    lines.push('output: ' + outFile);
    lines.push('output bytes: ' + image.length + ' (limit ' + MAX_LIMIT_BYTES + ')');
    console.log(lines.join('\n'));

    if (image.length >= MAX_LIMIT_BYTES) {
        console.error('error: output is not under 1.5 MB');
        process.exit(1);
    }
}

function clamp16 (v) {
    return Math.max(0, Math.min(65535, Math.round(v)));
}

main();
