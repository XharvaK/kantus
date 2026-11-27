#!/usr/bin/env node
/**
 * A3-09 (R20 DR12): builds resources/drummer/patterns.json from the shipped groove
 * library. Every pattern is one string per group (kick and snare, hats, cymbals, toms,
 * percussion) with `.` off, `1` probable and `2` main, plus the table velocity and the
 * piece that plays each main cell.
 *
 *   node scripts/build-drum-patterns.mjs [libraryFile] [outFile]
 *
 * Deterministic: the same library always gives a byte identical file. No npm dependencies.
 */

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const scriptDir = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(scriptDir, '..');

const libraryFile = process.argv[2]
    ? path.resolve(process.argv[2])
    : path.join(repoRoot, 'resources', 'drummer', 'groove_library.bin');
const outFile = process.argv[3]
    ? path.resolve(process.argv[3])
    : path.join(repoRoot, 'resources', 'drummer', 'patterns.json');

const TPQ = 480;
const BARS = 2;
const CELL_TICKS = TPQ / 4;          // one 16th
const CELLS = BARS * 4 * 4;          // 32
const MAIN_SHARE = 0.6;              // a cell present in 60 percent of the cluster is main
const PROBABLE_SHARE = 0.2;          // from 20 percent it is probable
const K_MIN = 6;
const K_MAX = 10;
const ITERATIONS = 12;

const GROUPS = ['kickSnare', 'hats', 'cymbals', 'toms', 'percussion'];

function groupOfPiece (piece) {
    switch (piece) {
        case 0: case 1: case 2: case 3: return 0;          // kick, snare, rim, side stick
        case 4: case 5: case 6: return 1;                  // hats
        case 10: case 11: case 12: case 13: return 2;      // crashes and rides
        case 7: case 8: case 9: return 3;                  // toms
        default: return -1;
    }
}

function pieceId (piece) {
    switch (piece) {
        case 0: return 'kick';
        case 1: return 'snare';
        case 2: return 'snareRim';
        case 3: return 'sideStick';
        case 4: return 'hatClosed';
        case 5: return 'hatOpen';
        case 6: return 'hatPedal';
        case 7: return 'tomHigh';
        case 8: return 'tomMid';
        case 9: return 'tomLow';
        case 10: return 'crash';
        case 11: return 'crash';
        case 12: return 'ride';
        case 13: return 'rideBell';
        default: return '';
    }
}

// ---------------------------------------------------------------------------
// Groove library reader (the KGRV image written by extract-groove-library.mjs)

function readLibrary (buffer) {
    if (buffer.length < 32 || buffer.toString('latin1', 0, 4) !== 'KGRV') throw new Error('not a KGRV library');
    const version = buffer.readUInt16LE(4);
    const tpq = buffer.readUInt16LE(6);
    const styleCount = buffer.readUInt16LE(8);
    const performanceCount = buffer.readUInt16LE(10);
    const phraseCount = buffer.readUInt32LE(12);
    const fillCount = buffer.readUInt32LE(16);
    const eventCount = buffer.readUInt32LE(20);
    const stringBytes = buffer.readUInt32LE(24);

    if (version !== 1 || tpq !== TPQ) throw new Error('unsupported library version or ticks per beat');

    let offset = 32;
    const styles = [];
    for (let i = 0; i < styleCount; i++) {
        const length = buffer[offset++];
        styles.push(buffer.toString('utf8', offset, offset + length));
        offset += length;
    }

    const performanceOffset = offset;
    const phraseOffset = performanceOffset + performanceCount * 16;
    const fillOffset = phraseOffset + phraseCount * 16;
    const eventOffset = fillOffset + fillCount * 16;
    const stringOffset = eventOffset + eventCount * 5;

    if (stringOffset + stringBytes > buffer.length) throw new Error('library is truncated');

    const eventFor = (index) => {
        const o = eventOffset + index * 5;
        return { tick: buffer.readInt16LE(o), piece: buffer.readUInt8(o + 2), velocity: buffer.readUInt8(o + 3) };
    };

    const phrases = [];
    for (let i = 0; i < phraseCount; i++) {
        const o = phraseOffset + i * 16;
        phrases.push({
            performance: buffer.readUInt16LE(o),
            firstEvent: buffer.readUInt32LE(o + 4),
            eventCount: buffer.readUInt16LE(o + 8),
        });
    }

    const performances = [];
    for (let i = 0; i < performanceCount; i++) {
        const o = performanceOffset + i * 16;
        performances.push({
            styleIndex: buffer.readUInt8(o),
            firstPhrase: buffer.readUInt32LE(o + 4),
            phraseCount: buffer.readUInt16LE(o + 8),
            sourceOffset: buffer.readUInt32LE(o + 12),
        });
    }

    const sourceId = (performance) => {
        const start = stringOffset + performance.sourceOffset;
        let end = start;
        while (end < buffer.length && buffer[end] !== 0) end++;
        return buffer.toString('utf8', start, end);
    };

    return { styles, phrases, performances, eventFor, sourceId };
}

// ---------------------------------------------------------------------------
// Phrases to cell vectors

function cellsOfPhrase (library, phrase) {
    const cells = Array.from({ length: GROUPS.length }, () => new Array(CELLS).fill(null));

    for (let e = 0; e < phrase.eventCount; e++) {
        const event = library.eventFor(phrase.firstEvent + e);
        const group = groupOfPiece(event.piece);
        if (group < 0) continue;

        let cell = Math.floor((event.tick + CELL_TICKS / 2) / CELL_TICKS);
        cell = Math.max(0, Math.min(CELLS - 1, cell));
        const slot = cells[group][cell];

        if (slot === null) cells[group][cell] = { count: 1, velocity: event.velocity, piece: event.piece, pieces: [event.piece] };
        else {
            slot.count++;
            slot.velocity += event.velocity;
            slot.pieces.push(event.piece);
        }
    }

    return cells;
}

function binaryVector (cells) {
    const vector = new Array(GROUPS.length * CELLS).fill(0);
    for (let g = 0; g < GROUPS.length; g++)
        for (let c = 0; c < CELLS; c++)
            if (cells[g][c] !== null) vector[g * CELLS + c] = 1;
    return vector;
}

function dot (a, b) {
    let sum = 0;
    for (let i = 0; i < a.length; i++) sum += a[i] * b[i];
    return sum;
}

function norm (a) {
    return Math.sqrt(dot(a, a));
}

function cosine (a, b) {
    const na = norm(a);
    const nb = norm(b);
    if (na === 0 || nb === 0) return 0;
    return dot(a, b) / (na * nb);
}

function centroid (vectors) {
    const result = new Array(vectors[0].length).fill(0);
    for (const vector of vectors)
        for (let i = 0; i < vector.length; i++) result[i] += vector[i];
    return result;
}

// ---------------------------------------------------------------------------
// Deterministic k-medoids: medoid is the member nearest its cluster centroid.

function kFor (count) {
    return Math.max(K_MIN, Math.min(K_MAX, Math.round(Math.sqrt(count / 2))));
}

function clusterFamily (vectors) {
    const count = vectors.length;
    const k = Math.min(count, kFor(count));
    const all = centroid(vectors);
    const medoids = [];

    // First medoid: nearest the family centroid. Ties go to the lower phrase index.
    let best = 0;
    let bestScore = -Infinity;
    for (let i = 0; i < count; i++) {
        const score = cosine(vectors[i], all);
        if (score > bestScore + 1e-12) { bestScore = score; best = i; }
    }
    medoids.push(best);

    // Farthest first: the phrase least similar to every chosen medoid.
    while (medoids.length < k) {
        let chosen = -1;
        let chosenScore = Infinity;
        for (let i = 0; i < count; i++) {
            if (medoids.includes(i)) continue;
            let near = -Infinity;
            for (const medoid of medoids) near = Math.max(near, cosine(vectors[i], vectors[medoid]));
            if (near < chosenScore - 1e-12) { chosenScore = near; chosen = i; }
        }
        if (chosen < 0) break;
        medoids.push(chosen);
    }

    let assignment = new Array(count).fill(-1);

    for (let iteration = 0; iteration < ITERATIONS; iteration++) {
        const next = new Array(count).fill(0);
        for (let i = 0; i < count; i++) {
            let bestMedoid = 0;
            let bestSimilarity = -Infinity;
            for (let m = 0; m < medoids.length; m++) {
                const similarity = cosine(vectors[i], vectors[medoids[m]]);
                if (similarity > bestSimilarity + 1e-12) { bestSimilarity = similarity; bestMedoid = m; }
            }
            next[i] = bestMedoid;
        }

        let changed = false;
        for (let i = 0; i < count; i++) if (next[i] !== assignment[i]) { changed = true; break; }
        assignment = next;

        const members = medoids.map(() => []);
        for (let i = 0; i < count; i++) members[assignment[i]].push(i);

        const updated = medoids.slice();
        for (let m = 0; m < medoids.length; m++) {
            if (members[m].length === 0) continue;
            const center = centroid(members[m].map((index) => vectors[index]));
            let pick = members[m][0];
            let pickScore = -Infinity;
            for (const index of members[m]) {
                const score = cosine(vectors[index], center);
                if (score > pickScore + 1e-12) { pickScore = score; pick = index; }
            }
            updated[m] = pick;
        }

        let medoidsChanged = updated.some((value, index) => value !== medoids[index]);
        for (let m = 0; m < medoids.length; m++) medoids[m] = updated[m];
        if (!changed && !medoidsChanged) break;
    }

    const clusters = medoids.map(() => []);
    for (let i = 0; i < count; i++) {
        let bestMedoid = 0;
        let bestSimilarity = -Infinity;
        for (let m = 0; m < medoids.length; m++) {
            const similarity = cosine(vectors[i], vectors[medoids[m]]);
            if (similarity > bestSimilarity + 1e-12) { bestSimilarity = similarity; bestMedoid = m; }
        }
        clusters[bestMedoid].push(i);
    }

    return { medoids, clusters };
}

// ---------------------------------------------------------------------------
// Cluster to a pattern

function mostCommonPiece (pieces) {
    const counts = new Map();
    for (const piece of pieces) counts.set(piece, (counts.get(piece) ?? 0) + 1);
    let best = -1;
    let bestCount = -1;
    for (const [piece, count] of [...counts.entries()].sort((a, b) => a[0] - b[0])) {
        if (count > bestCount) { best = piece; bestCount = count; }
    }
    return best;
}

function patternFromCluster (cellsByPhrase) {
    const groups = {};
    const velocities = {};
    const pieces = {};

    for (let g = 0; g < GROUPS.length; g++) {
        const stringCells = [];
        const velocityCells = [];
        const pieceCells = [];

        for (let c = 0; c < CELLS; c++) {
            const hits = cellsByPhrase
                .map((cells) => cells[g][c])
                .filter((cell) => cell !== null);

            if (hits.length === 0) {
                stringCells.push('.');
                velocityCells.push(0);
                pieceCells.push('');
                continue;
            }

            const share = hits.length / cellsByPhrase.length;
            const symbol = share >= MAIN_SHARE ? '2' : share >= PROBABLE_SHARE ? '1' : '.';

            if (symbol === '.') {
                stringCells.push('.');
                velocityCells.push(0);
                pieceCells.push('');
                continue;
            }

            const velocity = Math.max(1, Math.min(127, Math.round(
                hits.reduce((sum, hit) => sum + hit.velocity / hit.count, 0) / hits.length)));

            stringCells.push(symbol);
            velocityCells.push(velocity);
            pieceCells.push(pieceId(mostCommonPiece(hits.map((hit) => mostCommonPiece(hit.pieces)))));
        }

        groups[GROUPS[g]] = stringCells.join('');
        velocities[GROUPS[g]] = velocityCells;
        pieces[GROUPS[g]] = pieceCells;
    }

    return { groups, velocities, pieces };
}

// ---------------------------------------------------------------------------
// Deterministic content hash over the patterns, a stable fingerprint of the file.

function fnv1a64 (text) {
    let hash = 14695981039346656037n;
    const prime = 1099511628211n;
    const mask = (1n << 64n) - 1n;
    for (const byte of Buffer.from(text, 'utf8')) {
        hash ^= BigInt(byte);
        hash = (hash * prime) & mask;
    }
    return hash.toString(16).padStart(16, '0');
}

function canonicalText (families) {
    const lines = ['kantus-drum-patterns|1|2'];
    for (const family of families) {
        for (const pattern of family.patterns) {
            lines.push([family.family, pattern.name, pattern.bars].join('|'));
            for (const group of GROUPS) {
                lines.push(group + '|' + pattern.groups[group]
                    + '|' + pattern.velocities[group].join(',')
                    + '|' + pattern.pieces[group].join(','));
            }
        }
    }
    return lines.join('\n');
}

// ---------------------------------------------------------------------------
// Main

function main () {
    const library = readLibrary(fs.readFileSync(libraryFile));
    const families = [];

    for (let styleIndex = 0; styleIndex < library.styles.length; styleIndex++) {
        const family = library.styles[styleIndex];
        const phraseIndices = [];

        for (let p = 0; p < library.phrases.length; p++) {
            const performance = library.performances[library.phrases[p].performance];
            if (performance !== undefined && performance.styleIndex === styleIndex)
                phraseIndices.push(p);
        }

        if (phraseIndices.length < K_MIN) continue;

        const cells = phraseIndices.map((index) => cellsOfPhrase(library, library.phrases[index]));
        const vectors = cells.map(binaryVector);
        const { medoids, clusters } = clusterFamily(vectors);

        const patterns = [];
        for (let m = 0; m < medoids.length; m++) {
            const members = clusters[m];
            if (members.length === 0) continue;

            const pattern = patternFromCluster(members.map((index) => cells[index]));
            patterns.push({
                name: family.charAt(0).toUpperCase() + family.slice(1) + ' ' + (patterns.length + 1),
                bars: BARS,
                groups: pattern.groups,
                velocities: pattern.velocities,
                pieces: pattern.pieces,
            });
        }

        families.push({ family, patterns });
    }

    const contentHash = fnv1a64(canonicalText(families));
    const image = {
        version: 1,
        source: 'groove_library.bin',
        bars: BARS,
        grid: '16th',
        contentHash,
        families,
    };

    fs.mkdirSync(path.dirname(outFile), { recursive: true });
    fs.writeFileSync(outFile, JSON.stringify(image, null, 2) + '\n');

    const counts = families.map((entry) => entry.family + ':' + entry.patterns.length).join(' ');
    console.log('drum patterns');
    console.log('library: ' + libraryFile);
    console.log('families: ' + families.length);
    console.log('patterns: ' + families.reduce((sum, entry) => sum + entry.patterns.length, 0));
    console.log('counts: ' + counts);
    console.log('content hash: ' + contentHash);
    console.log('output: ' + outFile);
}

main();
