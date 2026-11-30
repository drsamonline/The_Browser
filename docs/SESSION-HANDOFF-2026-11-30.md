# Session handoff — 2026-11-30

## What landed

| row | commit | what |
| --- | --- | --- |
| 0.27 | this commit | a space between two inline elements was counted twice |
| 0.29 | this commit | three elements the UA stylesheet never paints were laid out |

Previous days: 0.22 (system fonts), 0.24 (empty inline box), 0.25 (continuation lines), 0.26 (line-height
units), 0.23 closed.

## The finding

`layout_inline_children` had two mechanisms for the same collapsed space. Row 0.19 added
`cursor_x += space_advance` because `TextLayout` drops a leading space; a whitespace-only run already carries
one space in its own rect, so the advance counted it twice. Two links separated by one space sat **7.4px**
apart where a space is **3.7px**.

Upstream settles it: `LineBuilder::append_start_edges_of_collapsed_whitespace`
(`Rust/src/layout/line_builder.rs:759-770`) advances a line by a collapsed whitespace's **edges only**, and only
when they are non-zero. A collapsed space is never a box.

## Page effect: none, and that is fine

42385 -> 42373 pixels, no band moved by more than 0.3 points. Landed as a correctness fix with a
font-independent fixture, not as a page move.

## State

`main` at this commit, suite 67/67 twice, agreement **86.2%** (84.8% three days ago), worst band y 576-640 at
74.8% - ordinary text offset by the 405-vs-385 font width, which is a decision not a defect.

## Open

- **Row 0.21** — parked at `wip/row-0.21-line` (`892a9ec3`); its `continuation_x` half is on `main` as row
  0.25, and what remains is per-line float intrusion worth about a tenth of a point.
- **Row 0.14** — tail is compatibility-only and proven invisible on this page.
- The **`hidden` attribute** is not honoured.
- The caption's line breaking still differs from the reference by one word, because the engine's text measures
  about 5% wider than the browser's chosen face. That is row 0.22's documented residual, not a bug.

## Method notes

- Read upstream first, always. For row 0.27 it turned a guess about "which mechanism adds the space" into a
  rule with a file and line behind it.
- A spacing test must not hardcode a space width; compare a word's position against the same word in one run.
- The pod loses `cmake`, `ninja` and `ziglang` on every recycle. `check-build` reports "all current" while
  `ctest` does not exist, because it cannot ask ninja and skips the check. Reinstall all three.
