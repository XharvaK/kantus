"""Corpus and output roots for the phrase-bank tools.

Every tool imports its roots from here so a machine only has to set the
environment variables once:

    KANTUS_DATASETS        (default ~/Documents/Kantus/Datasets)
    KANTUS_CORPORA         (default ~/Documents/KantusCorpora)
    KANTUS_PHRASEBANK_ROOT (default ~/Documents/Kantus/Phrasebank)
    KANTUS_GROOVE          (default ~/Documents/Kantus/Content/Groove/groove)
"""

from __future__ import annotations

import os

HOME = os.path.expanduser("~")

DATASETS = os.environ.get("KANTUS_DATASETS") or os.path.join(
    HOME, "Documents", "Kantus", "Datasets")
CORPORA = os.environ.get("KANTUS_CORPORA") or os.path.join(
    HOME, "Documents", "KantusCorpora")
PHRASEBANK = os.environ.get("KANTUS_PHRASEBANK_ROOT") or os.path.join(
    HOME, "Documents", "Kantus", "Phrasebank")
GROOVE = os.environ.get("KANTUS_GROOVE") or os.path.join(
    HOME, "Documents", "Kantus", "Content", "Groove", "groove")
