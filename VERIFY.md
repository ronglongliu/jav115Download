# Verification

## Published artifact

- `dist/jav115Download.dylib`
- Version: 1.3.9
- SHA-256: `4a88a990d1d04b68cec473f48ace1f601f8d90e310f8e934c5a93f6958513057`
- Mach-O arm64 dylib, minimum iOS 15.0, 7 system library dependencies, 33 code pages.
- Ad-hoc signed standalone dylib. It is not signed with a personal Apple certificate.

## Source hashes

- `src/Browser.inc`: `8c633b77c7a45d476acb093376d9bdb945aaec3c497571754096b22b53afbf3a`
- `src/Copy.inc`: `2774fcc1c664bc1a82cf1d483a191f395132a27fc60b1df281c52358848edb21`
- `src/CopyGate.h`: `758f375193c9e92b6a471a8b156360518c4ad4e801cb70ad462a80181f58e6a6`
- `src/JDOpen.m`: `3af5d53cbb22ea4f7bd7fe2ce09d5b8242ccbff97cafb7b0a6b84ef282c839c6`
- `src/MagnetFilter.h`: `4374c91a8bbe4fae9d1f7146066d147531ab199bdb4935f5fab03d521bc4c728`

## Behavior

- JavDB magnet menu 「复制」 stays native; 「打开」 keeps the one-time native-copy activation.
- While JavDB is active, a low-frequency main-thread observer records the existing clipboard `changeCount` and reacts only to a later generation, covering comment-text long-press → system Copy.
- Copied text is filtered to valid magnet BTIH/BTMH and standard ed2k file links; surrounding prose, whitespace, wrappers, trailing punctuation are removed and balanced filename brackets kept. Duplicates are dropped and links joined one per line.
- No valid link means no clipboard rewrite and no launch. HTTP/HTTPS and ordinary text are ignored.
- After a verified write-back, the fixed entry `oof.disk://openurl/http://115.com/lx?taskdg=1&url=` is opened exactly once.

## Offline checks

- Clipboard observer state model: 9 cases passed (baseline, active-only, idle gating, cooldown, stale expiry, re-baseline).
- Link filter: 26 cases passed (BTIH/BTMH, ed2k, prefix/suffix cleanup, Unicode punctuation, filename brackets, mixed/multiple links, dedupe, invalid/no-link rejection, malformed UTF-8 and size cap).
- Menu gate 41,472; copy-generation 1,512; navigation 24,192; state traces 46,656; dual routing 4,624; dual traces 31,250 — all passed.
- Compiler/linker: clang 21.1.2, SDK 16.4; 87 imports (release) / 91 (diagnostic), zero auth relocations; static packaging audit passed for both.

## Not verified

- Installation or execution inside a real JavDB process.
- Real comment long-press and magnet-menu touch routing.
- iOS clipboard privacy prompt behavior.
- 115 receipt, multi-line paste parsing, automatic detection or cloud-download submission.
- Apple trust or personal re-signing.
