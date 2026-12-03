
<!-- visual:start -->
<p align="center">
  <img src="assets/readme/card.svg" alt="The_Browser — Aetheris — an experimental C++ browser engine on a Ladybird/SerenityOS-derived codebase, built to learn how rendering works. Not production-ready." width="100%">
</p>
<!-- visual:end -->
![Screenshot](docs/shot.png)

[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

<p align="center">
  <img src="docs/assets/favicon.svg" width="72" height="72" alt="Aetheris Browser logo" />
</p>

<h1 align="center">Aetheris Browser</h1>

<p align="center">
  <strong>An experimental C++ browser engine with a dependency-free rendering foundation.</strong><br/>
  <em>Built on a Ladybird/SerenityOS-derived codebase · <strong>not production-ready</strong> · authored by Dr.&nbsp;Sohil&nbsp;Momin.</em>
</p>

<p align="center">
  <a href="https://drsamonline.github.io/The_Browser/"><strong>Landing page</strong></a> ·
  <a href="https://drsamonline.github.io/The_Browser/#start">Get started</a> ·
  <a href="https://drsamonline.github.io/The_Browser/#demo">Rendering pipeline</a> ·
  <a href="https://drsamonline.github.io/The_Browser/#faq">FAQ</a> ·
  <a href="https://github.com/drsamonline/The_Browser/releases">Downloads</a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="https://drsamonline.github.io/">All projects</a>
</p>

<p align="center">
  <a href="https://drsamonline.github.io/The_Browser/"><img alt="Landing page" src="https://img.shields.io/badge/landing%20page-live-3b82f6?logo=githubpages&logoColor=white"/></a>
  <img alt="Status" src="https://img.shields.io/badge/status-experimental-orange"/>
  <img alt="Language" src="https://img.shields.io/badge/language-C%2B%2B20-blue"/>
  <img alt="Build" src="https://img.shields.io/badge/build-CMake%20%2B%20vcpkg-informational"/>
  <img alt="Tests" src="https://img.shields.io/badge/tests-CTest%20(Aetheris%20suite)-brightgreen"/>
  <img alt="Upstream" src="https://img.shields.io/badge/upstream-Ladybird%2FSerenityOS-lightgrey"/>
  <img alt="Author" src="https://img.shields.io/badge/author-Dr.%20Sohil%20Momin-6f42c1"/>
</p>

<p align="center">
  <a href="https://drsamonline.github.io/The_Browser/"><strong>Visit the project landing page →</strong></a><br/>
  <sub>Features · build steps · interactive rendering-pipeline walkthrough · get-started · FAQ</sub>
</p>

---

<p align="center">
  <strong>An experimental C++ browser project built on a Ladybird/SerenityOS-derived codebase.</strong><br/>
  <em>Minimal by intent · measurable by discipline · honest about provenance.</em>
</p>

<p align="center">
  <a href="#-quick-start">Quick Start</a> •
  <a href="docs/USER_GUIDE.md">User Guide</a> •
  <a href="docs/ARCHITECTURE.md">Architecture</a> •
  <a href="CONTRIBUTING.md">Contributing</a> •
  <a href="SECURITY.md">Security</a> •
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <img alt="Status" src="https://img.shields.io/badge/status-experimental-orange"/>
  <img alt="Language" src="https://img.shields.io/badge/language-C%2B%2B20-blue"/>
  <img alt="Build" src="https://img.shields.io/badge/build-CMake%20%2B%20vcpkg-informational"/>
  <img alt="Tests" src="https://img.shields.io/badge/tests-CTest%20(Aetheris%20suite)-brightgreen"/>
  <img alt="Upstream" src="https://img.shields.io/badge/upstream-Ladybird%2FSerenityOS-lightgrey"/>
  <img alt="Author" src="https://img.shields.io/badge/author-Dr.%20Sohil%20Momin-6f42c1"/>
</p>

> **Status:** Experimental. Aetheris is not currently a production-ready, standards-complete replacement for established browsers.

---

## 📖 About

Aetheris Browser is an experimental C++ browser project built on a codebase derived from the Ladybird and SerenityOS browser ecosystem. The repository contains upstream-derived infrastructure, including components and libraries from that ecosystem, alongside Aetheris-specific experiments and modifications.

Aetheris is **not** presented as a browser built entirely from scratch. Its work focuses on adapting, extending, simplifying, and experimentally developing browser subsystems on an existing technical foundation.

The Aetheris-specific core today is the dependency-free `AetherisRendering`
foundation in [`src/rendering/`](src/rendering) with its regression suite in
[`Tests/AetherisRendering/`](Tests/AetherisRendering). See
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full layout of the tree.

## 🎯 Goals

- Explore a smaller and more understandable browser architecture where practical.
- Improve memory efficiency and startup characteristics through measurable engineering work.
- Develop HTML, CSS, DOM, layout, rendering, resource, and document integration incrementally.
- Preserve upstream licensing and attribution requirements.
- Prefer coherent, testable changes over speculative architectural rewrites.

The project aims to be more resource-conscious than typical Chromium- or Electron-based applications where practical and measurable. These are engineering goals, not guaranteed universal metrics.

## 🧬 Upstream foundation and provenance

Aetheris contains code and infrastructure derived from the Ladybird/SerenityOS ecosystem. This includes foundational components visible in the repository such as `AK`, `LibCore`, and other imported browser infrastructure.

Aetheris-specific code should be distinguished from upstream-derived code during maintenance and review. Existing upstream copyright notices and licenses must not be removed or replaced by project rebranding.

See [`docs/UPSTREAM_ATTRIBUTION.md`](docs/UPSTREAM_ATTRIBUTION.md) for the repository-level provenance policy.

## 🏗️ Current architecture

```text
HTML input ──► HTML tokenization ──► DOM
                                      │
CSS input ───► CSS parsing ──────────┤
                                      ▼
                                Style resolution
                                      │
                                      ▼
                                    Layout
                         ┌────────────┼────────────┐
                         ▼            ▼            ▼
                       Block        Flex         Grid
                                      │
                                      ▼
                                 Render tree
                                      │
                                      ▼
                                 Paint commands
                                      │
                                      ▼
                                Paint execution
                                      │
                                      ▼
                                Software surface
```

The rendering pipeline currently includes work in block and inline layout, Flex and Grid foundations, positioning, sizing constraints, text layout, clipping, paint ordering, backgrounds, images, fonts, and software rasterization. Feature presence does not imply complete HTML or CSS standards compliance.

## ⚙️ Architectural optimization goals

### 🧠 Resource and memory management

Aetheris may evaluate standard techniques such as controlled caches, allocation reduction, compressed resource storage, and secure clearing of sensitive memory where justified. LZ4 or similar mechanisms are implementation options rather than proprietary technology claims.

### 🚀 Selective subsystem initialization

The project may explore delayed initialization of expensive subsystems, including scripting, when document requirements permit. Dynamic documents and compatibility requirements make this a design problem that must be validated rather than assumed to provide a universal benefit.

### 🎨 Rendering efficiency

Current and future work may reduce redundant paint operations, improve clipping and invalidation, and evaluate accelerated backends where the complexity and dependencies are justified.

## 📊 Size

"Minimal" only means something next to other browsers, so the target is stated
plainly: **keep the stripped `aetheris` binary as small as possible, with 10 MB
as the working reference.** Size is *reported*, not enforced — every size-profile
build prints the figure and the drift from the last recorded reference
(`Tools/report_binary_size.cmake`), and nothing fails if it grows. The browser is
expected to grow as features land; the point is to see it happening.

Measured size profile (Release, `-Os`, LTO, stripped), with the comparison that
gives it meaning:

| Browser | Engine | Size | JavaScript |
| --- | --- | --- | --- |
| Firefox | Gecko | 238–428 MB | yes |
| Chromium | Blink | 280–447 MB | yes |
| Brave | Blink | ~260 MB | yes |
| Epiphany | WebKitGTK | ~95 MB | yes |
| NetSurf | own (C) | 4.0–6.9 MB | no |
| Dillo | own (C) | ~0.25 MB | **no** |
| **Aetheris** | **own (C++20)** | **2.51 MB** | **yes (ES2025)** |

So Aetheris sits roughly 40× under a WebKitGTK browser and 100× under Firefox,
while still running JavaScript — the thing the smaller engines give up. Dillo
remains far smaller, but has no JavaScript and no CSS3, so the two are not the
same kind of tool.

Sizes for other browsers are installed sizes reported by their distributions
and projects; the Aetheris figure is the stripped executable. Those are not
identical measures, so treat the table as an order-of-magnitude comparison.

Idle memory usage and startup time are not yet claimed. Performance
measurements should record the operating system, hardware, compiler, build
configuration, enabled features, workload, and measurement method. Future
public performance claims should be reproducible.

## 🛠️ Quick start: build and test

A typical development workflow is:

```bash
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build --output-on-failure
```

Reconfiguration is required when CMake configuration or build-registered files change. Otherwise, an existing build directory can be reused.

For a dependency-light workflow that skips the upstream tree entirely, use the
`Standalone` preset; for a size-first release build, use `StandaloneSize`:

```bash
cmake --preset Standalone
cmake --build --preset Standalone
ctest --preset Standalone

cmake --preset StandaloneSize   # -Os, gc-sections, LTO, stripped
cmake --build --preset StandaloneSize
```

The size profile applies only to the Aetheris targets (`AetherisRendering`,
`AetherisRuntime`, `aetheris`); a stripped `aetheris` executable is on the
2.51 MB (2,630,800 bytes) with the current feature set: gumbo HTML5 parsing,
CSS layout, bitmap-font text, PNG/JPEG/GIF/SVG/WebP images, HTTPS/TLS, the HTTP
client and QuickJS. See the size table above.

The `aetheris` executable exposes a small headless command surface:

```bash
./aetheris --smoke-test           # init all subsystems, bounded frame loop, exit 0
./aetheris --fetch <url>          # fetch a URL over HTTP, print status and size
./aetheris --render <url> [out]   # fetch a URL and render it to a PPM image
./aetheris --eval <script>        # run a JavaScript snippet
```

Networking supports `http://` and, when the build finds OpenSSL, `https://`
(TLS with certificate and hostname verification; set `AETHERIS_CA_FILE` to use
a custom CA bundle). Hostnames resolve through `getaddrinfo` and the connect is
time-bounded.

## Roadmap

The remaining work is organised into phases with combined batches and a
delivery workflow aimed at a high quality-to-time ratio. See
[docs/ROADMAP.md](docs/ROADMAP.md).

## Credits

Aetheris is derived from **Ladybird** and **SerenityOS** (BSD-2-Clause); a
self-contained mini JavaScript engine, the rendering foundation and the
standalone runtime are Aetheris additions. Optional external libraries
(OpenSSL, libwebp, LZ4, X11) and bundled public-domain data are used with
their own licences. See [CREDITS.md](CREDITS.md) for the full breakdown.

## 🧭 Development principles

- Preserve working architecture unless a change has a clear technical justification.
- Do not claim code provenance, performance, security, or compatibility that has not been verified.
- Keep upstream attribution and licensing intact.
- Add regression tests with new behavior where practical.
- Prefer incremental, coherent changes and avoid unnecessary abstractions.
- Use clear subsystem-oriented commit messages.

## 📈 Project status

Aetheris is an experimental browser-engine and systems-programming project. It should not currently be represented as a complete browser built from an empty codebase, a fully standards-compliant browser, or a project with guaranteed resource limits unless those statements are supported by reproducible evidence.

## 🤝 Contributing

Start with the [User Guide](docs/USER_GUIDE.md) and
[Architecture reference](docs/ARCHITECTURE.md), then read
[`CONTRIBUTING.md`](CONTRIBUTING.md). In particular, contributors must
determine whether affected code is upstream-derived or Aetheris-specific,
preserve applicable notices, and validate relevant builds and tests.

Report problems following [`ISSUES.md`](ISSUES.md); review the release gates in
[docs/V0.1_ACCEPTANCE.md](docs/V0.1_ACCEPTANCE.md) and
[docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) before tagging.
Windows users: see [docs/WINDOWS_BUILD.md](docs/WINDOWS_BUILD.md).

## ⚖️ Licensing

Licensing and redistribution obligations must remain compatible with the upstream-derived code present in this repository. The existing repository license should not be treated as sufficient proof that all imported components may be relicensed under the same terms.

See [`docs/UPSTREAM_ATTRIBUTION.md`](docs/UPSTREAM_ATTRIBUTION.md). A dedicated provenance and licensing audit is required before making broad relicensing or commercial-use claims about the entire repository.

---

<p align="center">
  <sub>
    <strong>Aetheris Browser</strong> — experimental C++ browser project.<br/>
    Authored and maintained by <strong>Dr.&nbsp;Sohil&nbsp;Momin</strong> ·
    Derived from the Ladybird/SerenityOS ecosystem · License: see <a href="LICENSE">LICENSE</a> and
    <a href="docs/UPSTREAM_ATTRIBUTION.md">provenance policy</a>.
  </sub>
</p>

<!-- support:sweep -->
## Support

| | |
|---|---|
| UPI (India) | `drsohilboi@ybl` — payee Dr Sohil Momin, open amount, or scan [the QR](docs/assets/upi-qr.svg) |
| GitHub Sponsors | [github.com/sponsors/drsamonline](https://github.com/sponsors/drsamonline) |
| Ko-fi | [ko-fi.com/matneo](https://ko-fi.com/matneo) |
| PayPal | [paypal.me/drsohilmomin](https://paypal.me/drsohilmomin?locale.x=en_GB&country.x=IN) |
| My books | [Amazon author store](https://www.amazon.com/stores/author/B08ZT331LY/allbooks?ccs_id=aed72b9f-71d9-41dc-adee-e9368a317acc) |
| More apps | [drsamonline.github.io](https://drsamonline.github.io/) |
| Email | [sohilmomin2000@gmail.com](mailto:sohilmomin2000@gmail.com) |