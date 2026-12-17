# Relativity — special-relativity toolkit for the fx-CG50

An independent, unofficial homebrew add-in for the fx-CG50 graphing calculator,
written in C with fxSDK and gint. This is the Relativity subfolder of the
fxcg50-science repository, a collection of science-related add-ins in which
Relativity is the first entry. It is a standalone tool, not a game, and is
separate from the author's four board games.

> **Disclaimer:** This is an independent hobby project. It is not affiliated
> with, endorsed by, or supported by the calculator manufacturer. All
> trademarks are the property of their respective owners.

## What it does

The add-in opens to a cover menu with four tools:

| Tool | What it solves |
| --- | --- |
| Lorentz Solver | 7-variable fill-in solver; Lorentz transforms (forward/inverse), velocity addition, gamma and invariant interval ds; F3 toggles a two-event DELTA mode with a simultaneity verdict |
| Galileo Solver | 7-variable solver in SI units; x'=x-vt, t'=t, u'=u-v, forward/inverse, no speed cap |
| Time Dilation / Length Contraction | 5-variable solver for dt=g*dt0 and L=L0/g, invertible from gamma, with conflict detection |
| Constants & Formulas | Scrollable quick reference: c (exact) plus the Lorentz and Galilean formula sets |

All three solvers share one input line: type a value and every computable row
updates immediately. Computed rows are read-only. No extra files or language
pack are needed. The interface is in English because the calculator system
font has no Chinese glyphs.

## Install

Copy `RELATIVITY.g3a` into the calculator's add-in storage and launch it from
the Add-ins menu. To uninstall, delete the `.g3a` file from storage.

## Build from source

Sources are in `src/`, the build script in `build/`, and icon bitmaps in
`assets/icons/`. You need a configured fxSDK toolchain with gint, fxlibc,
OpenLibm and an sh-elf GCC. Run `build/build-relativity.sh`; it records the
author's local absolute paths, so small path edits may be needed on your
machine. No compiler binaries are included. The final `.g3a` is byte-for-byte
the shipped release.

## Files and integrity

`RELATIVITY.g3a` is the shipped binary. Hashes (SHA-256 `8bd017beb5e8b8e1b136651eb514a14ce3b6b2eb89cdc77f6ce0225f296e879b`,
MD5 `b776fa74a191f582099a6bca5f30e31e`, 115484 bytes) are listed in the
`SHA256SUMS.txt` and `MD5SUMS.txt`; check them after downloading.

## License

MIT. See `../LICENSE` at the repository root. The formulas are standard
textbook special relativity, implemented from scratch in C; no external physics code or
engine is used.
