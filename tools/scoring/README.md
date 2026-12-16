# Scoring helpers (coordinator scripts from the decomp rounds)

Run from the repo root.
- `python tools/scoring/scoreall.py <out.txt>`: score every unit in config/GSPP69/done.txt (SUMMARY lines).
- `python tools/scoring/cmp.py old.txt new.txt`: diff two score files; REGRESS = matched, code_ok or fuzzy fell.
- `python tools/scoring/rescore.py <header-suffix> --out <file>`: score every done unit that includes a header.
- `python tools/scoring/scorelist.py <list> <out>`: score a list of units in parallel.
- `bounds.py` / `vecusers.py`: unit-range and header-user helpers from earlier rounds.

`docs/re/scores_after_r23.txt` is the final baseline after round 23 (decomp done for port purposes).
Any later change to the GC build should cmp clean against it.
