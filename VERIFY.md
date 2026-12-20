# Verification

## Published artifact

- `dist/jav115Download.dylib`
- SHA-256: `7bf8a63756e54a76e47da77cdc80e5116292b874cbbbea28d83c63161dc97984`
- Mach-O arm64 dylib, minimum iOS 15.0, 7 system library dependencies, 28 code pages.
- Ad-hoc signed standalone dylib. It is not signed with a personal Apple certificate.

## Source hashes

- `src/Browser.inc`: `8c633b77c7a45d476acb093376d9bdb945aaec3c497571754096b22b53afbf3a`
- `src/Copy.inc`: `f66233015597a7ece78e87770e56b64055fcb887669cadd979cd363dca7d5e23`
- `src/CopyGate.h`: `cb6edf6cd7d28cfc661a9fd5330c068dcb3ab1826812839e52983d29d03e450b`
- `src/JDOpen.m`: `5eb5dc3d15545f0e1e64cb0c0801aead6bd952eaf27c537b7ec8fff4bd1a4d08`

## Offline checks

- Manual-copy regression: 41,472 menu combinations, 1,512 copy-generation cases, 24,192 navigation cases and 46,656 state sequences passed.
- Dual-entry model: 4,624 entry/ownership/activation cases and 31,250 simulated event sequences passed. The model checked for no duplicate activation or launch per action and no stale-clipboard jump after cancellation.
- Embedded URL check: the built dylib contains one custom URL, exactly `oof.disk://openurl/http://115.com/lx?taskdg=1&url=`.
- WebKit URL serialization check: nested path and trailing empty `url=` were preserved unchanged; no navigation was issued.
- Packaging audit: entry point, install name, architecture, signature pages, expected trigger symbols and dependency list passed for the arm64 build.

## Not verified

- Installation or execution inside a real JavDB process.
- Real Flutter touch routing for the two gestures.
- 115 receipt, clipboard paste prompt, automatic detection or cloud-download submission.
- Apple trust or personal re-signing.
