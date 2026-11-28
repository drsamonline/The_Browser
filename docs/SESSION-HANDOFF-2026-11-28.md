# Session handoff — 2026-11-28

## What landed

| row | commit | what |
| --- | --- | --- |
| 0.22 | `e9eca9ca` | generic font families resolve to system faces; `sans-serif` was the embedded DejaVu, 14% too wide |
| 0.24 | this commit | an empty inline box takes zero width instead of the rest of the line |

`main` also carries the row 0.21 decision (`eec5dc4d`, not landed) and row 0.23's investigation
(`29b7fccb`, `cbe611b3`, `3d4cf803`, `6ab59e15`, `d5f19016`).

## The day's finding

The engine had been measuring every line against the wrong font. `font-family: sans-serif` — what a page's
body sets — never reached a system face, so text was measured against the embedded DejaVu, 440px where the
browser's face gives 385px for the same string. Every line held 14% fewer words and broke early. That single
defect was behind part of rows 0.17, 0.19 and 0.21.

Font alone: **84.8% → 85.2%**. The font plus row 0.21's per-line float work: 85.3%, so row 0.21's own
contribution is a tenth of a point and it stays on its branch.

## What is open

- **Row 0.23** — a line can begin with a comma. Symptom and cause are measured; four candidate fixes are
  eliminated by measurement. The remaining question is why one empty span measures 726.0 while its siblings
  keep their cursor.
- **Row 0.21** — correct and fixture-proved, parked at `wip/row-0.21-line` (`892a9ec3`) for a tenth of a point.
- **Row 0.14** — the remaining tail (inset, spread, blur) is proven invisible on this page: the only blurred
  shadow is on `.vector-dropdown-content`, which is `opacity:0; visibility:hidden`, and the inset shadows are
  focus rings. Compatibility work with no measurable gain.
- The `hidden` attribute is not honoured (found while ruling out `display:none`).

## Method notes worth keeping

- `AETHERIS_TRACE_INLINE=1` already existed in the engine and is what turned row 0.23 from three failed
  guesses into one measurement. Use it before writing a probe.
- A fixture that fails is not a reproduction until it fails for the stated reason. One did not, this session.
- A change that alters a fixture but not the page is not evidence of anything: removing the `else if` at
  `layout.cpp:654-656` improved a repro and left the page at 41885/49152, so it was reverted.
