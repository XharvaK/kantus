"""Download the free corpora and select GigaMIDI files.

Resumable: every step skips what already exists on disk.

    py -3 tools/phrasebank/fetch.py            # downloads + GigaMIDI selection
    py -3 tools/phrasebank/fetch.py --select   # GigaMIDI selection only

Nothing here writes into the repository.

Shape of the GigaMIDI archive (found on disk, not assumed): the 5.5 GB
Final_GigaMIDI_V2.0_Final.zip is a wrapper holding three nested zips
(training / validation / test).  zipfile cannot seek inside a nested stream,
so each nested archive is copied to a temporary file, the wanted members are
pulled out by name, and the temporary copy is deleted again.
"""

from __future__ import annotations

import argparse
import ast
import csv
import json
import os
import shutil
import sys
import urllib.request
import zipfile

DATASETS = r"C:\Users\Xharv\Documents\Kantus\Datasets"
GIGAMIDI = os.path.join(DATASETS, "GigaMIDI")
GIGAMIDI_ZIP = os.path.join(GIGAMIDI, "Final_GigaMIDI_V2.0_Final.zip")
GIGAMIDI_CSV = os.path.join(GIGAMIDI, "Final-Metadata-Extended-GigaMIDI-Dataset-updated.csv")
GIGAMIDI_SELECTED = os.path.join(GIGAMIDI, "selected")
GIGAMIDI_TMP = os.path.join(GIGAMIDI, "_tmp_nested")
SELECTION_JSON = os.path.join(GIGAMIDI, "selection.json")

POP909_DIR = os.path.join(DATASETS, "POP909-Dataset")
POP909_ZIP = os.path.join(DATASETS, "POP909-Dataset.zip")
GUITARSET_DIR = os.path.join(DATASETS, "GuitarSet")
GUITARSET_ZIP = os.path.join(GUITARSET_DIR, "annotation.zip")
PIJAMA_DIR = os.path.join(DATASETS, "PiJAMA")
PIJAMA_ZIPS = (
    (os.path.join(PIJAMA_DIR, "midi_hawthorne.zip"),
     "https://zenodo.org/api/records/8354955/files/midi_hawthorne.zip/content"),
    (os.path.join(PIJAMA_DIR, "midi_kong.zip"),
     "https://zenodo.org/api/records/8354955/files/midi_kong.zip/content"),
)

DOWNLOADS = [
    (POP909_ZIP, "https://codeload.github.com/music-x-lab/POP909-Dataset/zip/refs/heads/master"),
    (GUITARSET_ZIP, "https://zenodo.org/api/records/3371780/files/annotation.zip/content"),
]

# GigaMIDI expressive class: the paper's NOMML threshold is level 12, i.e.
# onsets that fall off the 128th-note grid (k = 6).  The metadata's
# "(expressive)" columns are populated for exactly those tracks, so
# "expressive" is read as "loopability (expressive) is non-empty".
EXPRESSIVE_COLUMN = "loopability (expressive)"
EXPRESSIVE_THRESHOLD = "loopability (expressive) non-empty (NOMML level 12, k=6, per the GigaMIDI paper)"

GENRE_TOKENS = {
    "pop": ("pop",),
    "rock": ("rock",),
    "funk_soul": ("funk", "soul", "r&b", "rnb", "rhythm and blues"),
    "jazz": ("jazz",),
    "bossa": ("bossa", "latin"),
}

BASS_PROGRAMS = tuple(range(32, 40))
KEYS_PROGRAMS = tuple(range(0, 8)) + tuple(range(16, 21))

CAP_PER_GENRE_ROLE = 300


def log(message):
    print(message, flush=True)


# --------------------------------------------------------------------------
# downloads
# --------------------------------------------------------------------------


def download(url, target):
    if os.path.exists(target) and os.path.getsize(target) > 0:
        log("have   %s" % target)
        return
    os.makedirs(os.path.dirname(target), exist_ok=True)
    tmp = target + ".part"
    log("get    %s" % url)
    request = urllib.request.Request(url, headers={"User-Agent": "kantus-phrasebank/1.0"})
    with urllib.request.urlopen(request, timeout=180) as response, open(tmp, "wb") as handle:
        total = int(response.headers.get("Content-Length") or 0)
        done = 0
        while True:
            chunk = response.read(1 << 20)
            if not chunk:
                break
            handle.write(chunk)
            done += len(chunk)
            if total and done % (128 << 20) < (1 << 20):
                log("       %s  %.0f%%" % (os.path.basename(target), 100.0 * done / total))
    os.replace(tmp, target)
    log("done   %s  %d bytes" % (target, os.path.getsize(target)))


def extract_once(zip_path, marker, target_dir):
    if os.path.exists(marker):
        log("have   %s" % marker)
        return
    log("unzip  %s -> %s" % (zip_path, target_dir))
    os.makedirs(target_dir, exist_ok=True)
    with zipfile.ZipFile(zip_path) as archive:
        archive.extractall(target_dir)
    with open(marker, "w", encoding="utf-8") as handle:
        handle.write("ok\n")
    log("done   %s" % marker)


def fetch_downloads():
    for target, url in DOWNLOADS:
        download(url, target)
    extract_once(POP909_ZIP, os.path.join(POP909_DIR, ".extracted"), POP909_DIR)
    extract_once(GUITARSET_ZIP, os.path.join(GUITARSET_DIR, ".extracted"), GUITARSET_DIR)
    for target, url in PIJAMA_ZIPS:
        download(url, target)
        extract_once(target, os.path.join(PIJAMA_DIR, "." + os.path.basename(target) + ".extracted"), PIJAMA_DIR)


# --------------------------------------------------------------------------
# GigaMIDI selection
# --------------------------------------------------------------------------


def _parse_list(text):
    if text is None:
        return []
    text = str(text).strip()
    if not text:
        return []
    if text.startswith("["):
        try:
            value = ast.literal_eval(text)
        except (ValueError, SyntaxError):
            return []
        return value if isinstance(value, list) else []
    return [part.strip() for part in text.split(",") if part.strip()]


def _labelled_genres(row):
    labels = []
    for column in ("music_styles_curated", "music_style_scraped",
                   "music_style_audio_text_Discogs", "music_style_audio_text_Lastfm",
                   "music_style_audio_text_Tagtraum"):
        for label in _parse_list(row.get(column)):
            labels.append(str(label).lower())
    genres = []
    if any("bossa" in label for label in labels):
        genres.append("bossa")
    elif any("latin" in label for label in labels):
        genres.append("bossa")
    if any(any(tok in label for tok in GENRE_TOKENS["funk_soul"]) for label in labels):
        genres.append("funk_soul")
    for genre in ("jazz", "rock", "pop"):
        if any(genre in label for label in labels):
            genres.append(genre)
    return genres


def _row_is_expressive(row):
    return bool(_parse_list(row.get(EXPRESSIVE_COLUMN)))


def _row_tempo(row):
    text = row.get("tempo") or ""
    marker = "qpm="
    if marker not in text:
        return None
    try:
        return float(text.split(marker, 1)[1].split(",", 1)[0].rstrip(")"))
    except ValueError:
        return None


def _programs(row):
    out = []
    for value in _parse_list(row.get("MIDI program number (expressive)")):
        if isinstance(value, (int, float)):
            out.append(int(value))
    return out


def scan_metadata():
    """One pass over the 1.2 GB CSV; returns the capped picks per (genre, role)."""
    picks = {}
    seen = set()
    stats = {"rows": 0, "expressive": 0, "no_genre": 0, "no_program": 0}
    csv.field_size_limit(1 << 30)
    with open(GIGAMIDI_CSV, encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle)
        for row in reader:
            stats["rows"] += 1
            if stats["rows"] % 400000 == 0:
                log("       %d rows, %d picks" % (stats["rows"], sum(len(v) for v in picks.values())))
            if not _row_is_expressive(row):
                continue
            stats["expressive"] += 1
            programs = _programs(row)
            if not programs:
                stats["no_program"] += 1
                continue
            genres = _labelled_genres(row)
            if not genres:
                stats["no_genre"] += 1
                continue
            path = (row.get("file_path") or "").strip()
            if path.startswith("./"):
                path = path[2:]
            roles = []
            if any(p in BASS_PROGRAMS for p in programs):
                roles.append("bass")
            if any(p in KEYS_PROGRAMS for p in programs):
                roles.append("keys")
            for role in roles:
                for genre in genres:
                    if role == "bass" and genre != "bossa":
                        continue
                    if role == "keys" and genre not in ("rock", "funk_soul", "bossa"):
                        continue
                    bucket = picks.setdefault((genre, role), [])
                    if len(bucket) >= CAP_PER_GENRE_ROLE:
                        continue
                    if (path, role, genre) in seen:
                        continue
                    seen.add((path, role, genre))
                    bucket.append({
                        "genre": genre,
                        "role": role,
                        "member": path,
                        "programs": [p for p in programs
                                     if (p in BASS_PROGRAMS if role == "bass" else p in KEYS_PROGRAMS)],
                        "bpm": _row_tempo(row),
                        "styles": [str(s) for s in _parse_list(row.get("music_styles_curated"))],
                    })
    return picks, stats


def _archive_and_inner(member):
    """Split a metadata path into (nested archive name, member name inside it).

    Paths look like "Final_GigaMIDI_V1.1_Final/training-V1.1-80%/no-drums/4/x.mid"
    and the wrapper holds "Final_GigaMIDI_V1.1_Final/training-V1.1-80%.zip",
    whose own members are "training-V1.1-80%/no-drums/4/x.mid".
    """
    parts = member.split("/")
    if len(parts) >= 2:
        archive = parts[0] + "/" + parts[1] + ".zip"
        inner = "/".join(parts[1:])
        return archive, inner
    return member + ".zip", member


def _pull(archive, wanted, label):
    """Copy (member_inside_archive, target_path) pairs out of an open ZipFile."""
    available = set(archive.namelist())
    wanted = [(inner, target) for inner, target in wanted if not os.path.exists(target)]
    if not wanted:
        return 0, []
    got = 0
    missing = []
    for inner, target in wanted:
        if inner not in available:
            missing.append(inner)
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with archive.open(inner) as source, open(target, "wb") as sink:
            shutil.copyfileobj(source, sink, 1 << 22)
        got += 1
    log("done   %s  %d members" % (label, got))
    return got, missing


def extract_selected(files):
    """Pull the selected MIDI members out of the two-level GigaMIDI archive.

    Layer 1: wrapper zip -> split zips (training / validation / test).
    Layer 2: test and validation hold the .mid files directly, while training
    holds one zip per instrument category, so a third stream copy is needed.
    zipfile cannot seek inside a parent stream, so each level is copied to a
    temp file, used, and deleted.
    """
    os.makedirs(GIGAMIDI_SELECTED, exist_ok=True)
    os.makedirs(GIGAMIDI_TMP, exist_ok=True)
    by_split = {}
    for entry in files:
        target = os.path.join(GIGAMIDI_SELECTED, entry["member"].replace("/", os.sep))
        if os.path.exists(target) and os.path.getsize(target) > 0:
            continue
        split_zip, inner = _archive_and_inner(entry["member"])
        by_split.setdefault(split_zip, []).append((inner, target))

    notes = []
    if not by_split:
        log("have   all selected GigaMIDI members")
        return notes

    def copy_stream(source_handle, target_path, label, mbytes):
        log("copy   %s -> temp (%d MB)" % (label, mbytes))
        with source_handle as source, open(target_path, "wb") as sink:
            shutil.copyfileobj(source, sink, 1 << 23)

    with zipfile.ZipFile(GIGAMIDI_ZIP) as outer:
        outer_names = {name for name in outer.namelist() if name.lower().endswith(".zip")}
        for split_zip, wanted in sorted(by_split.items()):
            if split_zip not in outer_names:
                notes.append("%s: not present in the outer zip" % split_zip)
                continue
            split_path = os.path.join(GIGAMIDI_TMP, os.path.basename(split_zip))
            copy_stream(outer.open(split_zip), split_path, split_zip,
                        outer.getinfo(split_zip).file_size >> 20)
            try:
                with zipfile.ZipFile(split_path) as split:
                    category_zips = [n for n in split.namelist() if n.lower().endswith(".zip")]
                    direct = [(n, t) for n, t in wanted if n in set(split.namelist())]
                    if direct:
                        _got, missing = _pull(split, direct, split_zip)
                        for inner in missing:
                            notes.append("%s: member %s missing" % (split_zip, inner))
                    for category_zip in category_zips:
                        category = os.path.basename(category_zip)[:-len(".zip")]
                        split_dir = category_zip.rsplit("/", 1)[0] + "/" if "/" in category_zip else ""
                        # inner paths are "<split>/<category>/<group>/<file>.mid"
                        subset = [(inner, target) for inner, target in wanted
                                  if inner[len(split_dir):].split("/")[0] == category]
                        if not subset:
                            continue
                        category_path = os.path.join(GIGAMIDI_TMP, "category_%s.zip" % category)
                        copy_stream(split.open(category_zip), category_path, category_zip,
                                    split.getinfo(category_zip).file_size >> 20)
                        try:
                            with zipfile.ZipFile(category_path) as archive:
                                # inside the category zip members start at the
                                # category folder, e.g. "no-drums/31/x.mid"
                                relative = [(inner[len(split_dir):] if inner.startswith(split_dir) else inner,
                                             target) for inner, target in subset]
                                _got, missing = _pull(archive, relative, category_zip)
                                for inner in missing:
                                    notes.append("%s: member %s missing" % (category_zip, inner))
                        finally:
                            os.remove(category_path)
            finally:
                if os.path.exists(split_path):
                    os.remove(split_path)
    return notes


def select_gigamidi():
    if os.path.exists(SELECTION_JSON):
        with open(SELECTION_JSON, encoding="utf-8") as handle:
            selection = json.load(handle)
        pending = [e for e in selection["files"]
                   if not os.path.exists(os.path.join(GIGAMIDI_SELECTED, e["member"].replace("/", os.sep)))]
        if not pending:
            log("have   %s  (%d files)" % (SELECTION_JSON, len(selection["files"])))
            return selection
        log("retry  %d selected files still missing" % len(pending))
    else:
        log("scan   %s" % GIGAMIDI_CSV)
        picks, stats = scan_metadata()
        files = []
        for key in sorted(picks):
            files.extend(picks[key])
        log("scan done: %d rows, %d expressive, %d picks" % (stats["rows"], stats["expressive"], len(files)))
        selection = {
            "expressive_column": EXPRESSIVE_COLUMN,
            "expressive_threshold": EXPRESSIVE_THRESHOLD,
            "cap_per_genre_role": CAP_PER_GENRE_ROLE,
            "scan": stats,
            "files": files,
        }

    notes = extract_selected(selection["files"])
    selection["notes"] = sorted(set(selection.get("notes", []) + notes))

    for entry in selection["files"]:
        target = os.path.join(GIGAMIDI_SELECTED, entry["member"].replace("/", os.sep))
        entry["extracted"] = os.path.exists(target) and os.path.getsize(target) > 0

    with open(SELECTION_JSON, "w", encoding="utf-8") as handle:
        json.dump(selection, handle, indent=1)
    log("select done: %d files, %d extracted" % (len(selection["files"]),
                                                 sum(1 for e in selection["files"] if e["extracted"])))
    return selection


def main(argv=None):
    parser = argparse.ArgumentParser(description="Download corpora and select GigaMIDI files.")
    parser.add_argument("--select", action="store_true", help="only run the GigaMIDI selection")
    args = parser.parse_args(argv)
    if not args.select:
        fetch_downloads()
    selection = select_gigamidi()
    per_bucket = {}
    for entry in selection["files"]:
        key = (entry["genre"], entry["role"])
        per_bucket[key] = per_bucket.get(key, 0) + 1
    for (genre, role), count in sorted(per_bucket.items()):
        log("  %-10s %-6s %d" % (genre, role, count))
    return 0


if __name__ == "__main__":
    sys.exit(main())
