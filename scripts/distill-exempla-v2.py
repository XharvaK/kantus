#!/usr/bin/env python3
"""
Offline Exempla v2 statistical metadata distiller.

Reads resources/exempla/index.json and enriches every done playbook.json card with a
deterministic, machine-readable `v2` object carrying empirical phase-warp curves, usul
tags, snare jitter clamps, pocket offsets, voice-leading policies, and interplay rules.
Runtime stays 0-MB ML and 100% coordinate-keyed deterministic.
"""

from __future__ import annotations

import json
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
EXEMPLA_ROOT = REPO_ROOT / "resources" / "exempla"


def normalise_key(text: str) -> str:
    return "".join(ch for ch in text.strip().lower() if ch.isalnum())


def tempo_bucket(lo: int, hi: int) -> str:
    mid = 0.5 * (lo + hi)
    if mid < 85:
        return "slow"
    if mid <= 125:
        return "midtempo"
    return "uptempo"


def track_role_for(instrument: str, style: str) -> str:
    inst = normalise_key(instrument)
    st = normalise_key(style)
    if inst in ("drums", "percussion"):
        return "rhythm_foundation" if inst == "drums" else "percussion_bed"
    if inst == "bass":
        return "harmonic_anchor"
    if inst == "synth":
        if "bass" in st or "808" in st:
            return "harmonic_anchor"
        if "pad" in st or "ambient" in st or "drone" in st:
            return "harmonic_pad"
        return "melodic_riff"
    if inst in ("keys", "guitar", "strings", "horns"):
        return "harmonic_bed"
    return "lead_voice"


def build_v2_block(card: dict, genre: str, instrument: str) -> dict:
    g = normalise_key(genre)
    st = normalise_key(card.get("style", ""))
    sub = normalise_key(card.get("id", "").split("/")[-1])
    feel = normalise_key(card.get("feel", "straight"))

    tempo_arr = card.get("tempo_bpm", [90, 130])
    t_lo = int(tempo_arr[0]) if len(tempo_arr) >= 1 else 90
    t_hi = int(tempo_arr[1]) if len(tempo_arr) >= 2 else max(t_lo, 130)

    meters = [m.get("meter", "4/4") for m in card.get("meters", []) if isinstance(m, dict)]
    primary_meter = meters[0] if meters else "4/4"

    # Interplay & register/voice-leading policies
    if g in ("jazz", "blues"):
        kick_lock = 0.25
        snare_duck = 0.20
        vl_mode = "rootless_viterbi"
        parallel_penalty = 0.25
    elif g in ("funk", "metal", "hiphop", "electronic", "discodance", "african"):
        kick_lock = 0.85
        snare_duck = 0.45
        vl_mode = "viterbi"
        parallel_penalty = 0.0 if g in ("metal", "electronic") else 0.15
    elif g in ("balladsongwriter", "cinematic", "gospel"):
        kick_lock = 0.50
        snare_duck = 0.30
        vl_mode = "viterbi"
        parallel_penalty = 0.30
    else:
        kick_lock = 0.65
        snare_duck = 0.35
        vl_mode = "viterbi"
        parallel_penalty = 0.15

    # Snare microtiming variance clamp (Frühauf et al. 2013: quantized styles demand tight snares)
    if g in ("metal", "electronic", "discodance", "rock", "hiphop", "progrock"):
        max_snare_jitter_ms = 2.5
    elif g in ("pop", "funk", "latin", "caribbean", "brazilian"):
        max_snare_jitter_ms = 4.5
    else:
        max_snare_jitter_ms = 8.5

    # Tempo-dependent jazz swing straightening slope (Jazz Trio Database, Cheston et al. 2024)
    swing_slope = 0.0035 if (g == "jazz" or "swing" in sub or "bebop" in sub) else 0.0

    # Empirical non-isochronous phase-warp & qualitative usul cycles
    phase_low: list[float] = []
    phase_high: list[float] = []
    warp_lo_tempo = 80.0
    warp_hi_tempo = 160.0
    is_subdiv = False
    pulse_beats = 1.0
    usul = ""

    if g == "nordic":
        if "polska" in sub:
            # Groven / Blom Scandinavian Swedish Polska: 28-39-33%
            phase_low = [0.0, 0.28, 0.67]
            phase_high = [0.0, 0.28, 0.67]
        elif primary_meter == "3/4":
            # Norwegian Springar / Nordic triple: 39-33-28%
            phase_low = [0.0, 0.39, 0.72]
            phase_high = [0.0, 0.39, 0.72]
    elif g == "balkan":
        if "kopanitsa" in sub or primary_meter == "11/8":
            usul = "kopanitsa"
        elif "ruchenitsa" in sub or "lesnoto" in sub or "kalamatianos" in sub or primary_meter == "7/8":
            usul = "ruchenitsa"
        elif "daichovo" in sub or "cocek" in sub or primary_meter == "9/8":
            usul = "aksak"
            phase_low = [0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0]
            phase_high = [0.0, 0.2283, 0.4566, 0.6849]
            warp_lo_tempo = 70.0
            warp_hi_tempo = 120.0
    elif g == "mena":
        for name in ("maqsum", "baladi", "saidi", "malfuf", "ayoub", "masmoudi", "dabke"):
            if name in sub:
                usul = name if name in ("maqsum", "baladi") else "maqsum"
                break
        if primary_meter == "9/8":
            usul = "aksak"
            phase_low = [0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0]
            phase_high = [0.0, 0.2283, 0.4566, 0.6849]
            warp_lo_tempo = 70.0
            warp_hi_tempo = 120.0
    elif g == "african" and primary_meter == "12/8":
        is_subdiv = True
        pulse_beats = 1.5
        phase_low = [0.0, 0.25, 0.58]
        phase_high = [0.0, 0.25, 0.58]
    elif g == "latin" and ("salsa" in sub or "son" in sub or "mambo" in sub):
        usul = "clave32"
    elif "turkish" in st or "turkish" in sub or "aksak" in sub:
        usul = "aksak"
        if primary_meter == "9/8":
            phase_low = [0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0]
            phase_high = [0.0, 0.2283, 0.4566, 0.6849]
            warp_lo_tempo = 70.0
            warp_hi_tempo = 120.0

    # Intentional pocket offsets per voice band (ms)
    if g in ("soulrnb", "hiphop"):
        pocket = {"low": 0.0, "mid": 6.0, "high": 2.0}
    elif g in ("punk", "metal"):
        pocket = {"low": -2.0, "mid": -1.5, "high": -2.0}
    elif g == "jazz":
        pocket = {"low": 0.0, "mid": 2.0, "high": -2.5}
    else:
        pocket = {"low": 0.0, "mid": 0.0, "high": -1.0}

    jitter = {
        "low": min(4.0, max_snare_jitter_ms + 1.0),
        "mid": max_snare_jitter_ms,
        "high": min(4.5, max_snare_jitter_ms + 1.5),
    }

    tags = sorted(
        {
            g,
            sub,
            normalise_key(primary_meter) if primary_meter else "44",
            feel or "straight",
            tempo_bucket(t_lo, t_hi),
            normalise_key(instrument),
        }
    )

    v2 = {
        "track_role": track_role_for(instrument, card.get("style", "")),
        "semantic_tags": [t for t in tags if t],
        "kick_lock_weight": kick_lock,
        "snare_duck_weight": snare_duck,
        "bass_clearance_semitones": 4,
        "voice_leading_mode": vl_mode,
        "parallel_penalty": parallel_penalty,
        "max_snare_jitter_ms": max_snare_jitter_ms,
        "swing_straighten_slope": swing_slope,
        "pocket_offset_ms": pocket,
        "micro_jitter_std_ms": jitter,
        "is_subdivision_warp": is_subdiv,
        "pulse_beats": pulse_beats,
    }
    if usul:
        v2["usul"] = usul
    if phase_low:
        v2["phase_warp_low_bpm"] = [round(x, 6) for x in phase_low]
        v2["phase_warp_high_bpm"] = [round(x, 6) for x in phase_high]
        v2["phase_warp_low_tempo"] = warp_lo_tempo
        v2["phase_warp_high_tempo"] = warp_hi_tempo
    return v2


def main() -> int:
    index = json.loads((EXEMPLA_ROOT / "index.json").read_text(encoding="utf-8"))
    files_updated = 0
    cards_updated = 0

    for entry in index:
        if entry.get("status") != "done":
            continue
        pb_path = EXEMPLA_ROOT / entry["path"] / "playbook.json"
        if not pb_path.is_file():
            continue

        cards = json.loads(pb_path.read_text(encoding="utf-8"))
        for card in cards:
            card["v2"] = build_v2_block(card, entry["genre"], entry["instrument"])
            cards_updated += 1

        pb_path.write_text(json.dumps(cards, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        files_updated += 1

    print(f"Distilled Exempla v2 metadata into {cards_updated} cards across {files_updated} playbook.json files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
