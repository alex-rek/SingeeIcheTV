# Contributing

- C++20, Qt 6 (QML for the UI), libmpv. Build and test: see the README.
- Keep the SPDX header (`GPL-3.0-or-later`) on new source files.
- Parsers are covered by unit tests on saved, anonymised responses in `tests/data`; add a test when you touch one.
- Never commit tokens, cookies or raw responses of a signed-in account.
- The UI language is Russian; strings live in the QML files.
- Code ported from SmartTube / MediaServiceCore must keep its original notice and be listed in `NOTICE`.
