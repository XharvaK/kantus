"""Validate the phrase bank and the holdout.

    py -3 tools/phrasebank/validate.py C:/Users/Xharv/Documents/Kantus/Phrasebank

Exits non-zero and prints why on the first problem it finds.  On success it
prints one line per bank file:

    pop_drums: 32 grooves, 0 fills, sources gmd:32
"""

from __future__ import annotations

import json
import os
import sys

import common


def fail(message):
    print("INVALID: %s" % message)
    return 1


def load_bank(path):
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def check_phrase(phrase, where, in_bank, ids):
    errors = common.validate_phrase(phrase, in_bank=in_bank)
    if errors:
        return "%s: %s" % (where, "; ".join(errors))
    phrase_id = phrase["id"]
    if phrase_id in ids:
        return "%s: duplicate id %r" % (where, phrase_id)
    ids.add(phrase_id)
    return None


def main(argv=None):
    argv = sys.argv if argv is None else argv
    if len(argv) < 2:
        print("usage: validate.py <output root>")
        return 2
    root = argv[1]

    bank_dir = os.path.join(root, "bank")
    holdout_dir = os.path.join(root, "holdout")
    if not os.path.isdir(bank_dir):
        return fail("no bank folder under %s" % root)

    ids = set()
    bank_files = sorted(name for name in os.listdir(bank_dir) if name.endswith(".json")
                        and name != "index.json")
    if not bank_files:
        return fail("the bank folder holds no genre files")

    for name in bank_files:
        path = os.path.join(bank_dir, name)
        try:
            payload = load_bank(path)
        except ValueError as exc:
            return fail("%s is not valid JSON (%s)" % (name, exc))
        if not isinstance(payload, dict):
            return fail("%s does not hold an object" % name)
        for field in ("genre", "role", "phrases"):
            if field not in payload:
                return fail("%s misses %r" % (name, field))
        expected_name = "%s_%s.json" % (payload["genre"], payload["role"])
        if name != expected_name:
            return fail("%s should be called %s" % (name, expected_name))
        if not isinstance(payload["phrases"], list):
            return fail("%s: phrases is not a list" % name)
        for index, phrase in enumerate(payload["phrases"]):
            problem = check_phrase(phrase, "%s[%d]" % (name, index), True, ids)
            if problem:
                return fail(problem)
            if phrase["genre"] != payload["genre"] or phrase["role"] != payload["role"]:
                return fail("%s[%d]: genre/role disagree with the file" % (name, index))

    if os.path.isdir(holdout_dir):
        for source in sorted(os.listdir(holdout_dir)):
            folder = os.path.join(holdout_dir, source)
            if not os.path.isdir(folder):
                continue
            for name in sorted(os.listdir(folder)):
                if not name.endswith(".jsonl"):
                    continue
                path = os.path.join(folder, name)
                for index, phrase in enumerate(common.read_jsonl(path)):
                    problem = check_phrase(phrase, "holdout/%s/%s[%d]" % (source, name, index),
                                           False, ids)
                    if problem:
                        return fail(problem)

    for name in bank_files:
        payload = load_bank(os.path.join(bank_dir, name))
        phrases = payload["phrases"]
        grooves = sum(1 for p in phrases if p["kind"] == "groove")
        fills = sum(1 for p in phrases if p["kind"] == "fill")
        counts = {}
        for phrase in phrases:
            counts[phrase["source"]] = counts.get(phrase["source"], 0) + 1
        sources = ", ".join("%s:%d" % (source, count) for source, count in sorted(counts.items()))
        print("%s_%s: %d grooves, %d fills, sources %s"
              % (payload["genre"], payload["role"], grooves, fills, sources or "-"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
