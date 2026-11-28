# Session handoff — 2026-11-29

## What landed

| row | commit | what |
| --- | --- | --- |
| 0.25 | `7c1cff2c` | a run that starts mid-line continues at the line box's left edge |
| 0.23 | `c2da9538` | closed - fixed by 0.24 and 0.25, not by a break-prohibition rule |
| 0.26 | this commit | `line-height` with a unit was the bare number, so `1.4em` became 1.4px |

Previous day: row 0.22 (system fonts, `e9eca9ca`) and row 0.24 (empty inline box, `a4c450af`).

## The chain that mattered

Row 0.24 fixed an empty `<span>` holding the whole line. That removed the forced break, and the run after it
then started mid-line — which exposed row 0.25: `TextLayout::layout` indented every continuation line to the
run's own x. On the page that was 473.8, so the left half of the column was empty.

Together they turn the paragraph from

    ... As of 2026
    ,the most used browsers worldwide are Google Chrome ...

into

    ... As of 2026, the most used browsers worldwide
    are Google Chrome (~69% market share), Safari (~16%), ...

which is what the reference has.

## The largest fix of the session

Row 0.26: `line-height: 1.4em` at `font-size: 88.4%` gave a 1.4px line height against a 14.14px font, so the
figure caption was eight lines of 1.4px stacked on each other. **85.1% -> 86.2%**, and band y 640-704 alone
went 52.2% -> 65.4% with every other band unchanged. A fix that moves one band by thirteen points and leaves
eleven untouched means one thing was wrong, not many.

## The number went down and the layout got better (row 0.25)

Page **41897 -> 41845** (-52 pixels) while ink at y 600-704 went left **1894 -> 3402** (reference 4689) and
right **778 -> 768** (reference 710). Trust the ink. The pixel score falls because the text is now where it
belongs, so every other defect in it shows.

## What is open

- **Row 0.23** — its comma-at-line-start symptom is now gone on the page, via rows 0.24 and 0.25 rather than
  by a break-prohibition rule. It should be re-measured and probably closed with that explanation.
- **Row 0.21** — parked at `wip/row-0.21-line` (`892a9ec3`). Its `continuation_x` half is now on `main` as
  row 0.25; what remains is the per-line float intrusion, worth about a tenth of a point.
- **Row 0.14** — tail is compatibility-only and proven invisible on this page.
- The `hidden` attribute is still not honoured.

## Method notes

- `AETHERIS_TRACE_INLINE=1` is what turned row 0.23 from three failed guesses into one measurement.
- Two fixtures this session failed for the wrong reason before they failed for the right one. Watch every
  new assertion go red with its own fix disabled.
- The pod loses `cmake`, `ninja` and `ziglang` on every recycle; `check-build` will report "all current"
  while `ctest` does not exist. Reinstall all three, not just zig.
