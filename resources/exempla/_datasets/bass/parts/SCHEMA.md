# Bass source record schema

One JSON object per line in `<cluster>.jsonl`. UTF-8, no em dashes or arrow characters. Use the exact keys below; use `"unknown"` or `"not stated"` rather than guessing.

```json
{
  "name": "",
  "official_url": "",
  "maker": "",
  "year": 2020,
  "paper": "",
  "licence_quote": "",
  "licence_url": "",
  "commercial_use": "yes | no | unknown | mixed",
  "derived_statistics_publishable": "yes | no | unknown | with permission",
  "creation_method": "played on MIDI instrument | hand transcription | automatic transcription | programmed | tab or score | audio only | mixed",
  "timing_real": "yes | no | partial | unknown",
  "dynamics_real": "yes | no | partial | unknown",
  "bass_content": {
    "lines_or_songs": "",
    "bars_or_minutes": "",
    "instrument": "electric | upright | both | unknown",
    "genres": ["Pop", "Rock"],
    "bassists": []
  },
  "access": "direct | request | email | mixed | unknown",
  "download_size": "",
  "permission_route": {
    "needs_permission": true,
    "who": "",
    "address": "",
    "ask": "Measure statistics only; ship only the numbers, never the notes or audio."
  },
  "verification": {
    "official_url_status": 200,
    "licence_url_status": 200,
    "licence_quote_found": "yes | no | not stated",
    "checked_date": "2026-11-29"
  },
  "notes": ""
}
```

Rules:

- Every URL must open. Record the status you actually saw.
- Every licence quote must appear word for word on the page at `licence_url`. If no licence is stated, use `"not stated"` and `licence_url` `""`.
- `bass_content.genres` uses the SessionBank genre folder names only: Pop, Rock, ProgRock, Metal, Funk, Soul-RnB, Gospel, Blues, Jazz, Latin, Brazilian, Caribbean, African, Country, Hip-Hop, Electronic, Disco-Dance, Ballad-Songwriter, Balkan, Celtic, Nordic, Germanic, World-Europe, MENA, South-Asian, Cinematic.
- `lines_or_songs` is a count or a clear range. `bars_or_minutes` is a count or range.
- `bassists` only names printed on the official page or paper.
- `permission_route.address` must be an address printed on the paper or official page. Never invent one. If none is published, write `not stated`.
- Mark scraped or unclear-rights collections in `notes`, for example `scraped from the web; research-only terms; do not ship notes or audio`.
- Do not download dataset archives. Small CSV or JSON metadata files are allowed.
- Do not send emails or forms.
