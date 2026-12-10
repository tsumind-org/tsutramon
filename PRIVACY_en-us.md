**[Tiếng Việt](./PRIVACY.md) | English**

# Privacy and offline mode - TsuTramon

TsuTramon runs with every feature **without an account and without a network connection**. This page lists every
network connection the app can open, when it opens it and what it sends, so you can check for yourself. The privacy
policy of the TsuMIND ecosystem: [tsumind.com/privacy](https://tsumind.com/privacy).

## Summary

* The app has **no accounts** and sends **none of your data** over the network. Settings and traffic history stay on your
  computer (`%AppData%\tsutramon` or the program folder). No telemetry, no ads, no identifiers. **Export CSV...** only
  writes a file where you choose.
* **Full offline mode** (General Settings): the app **makes no connections on its own** - no update check. Third-party
  plugins manage their own connections.

## Every connection the app can make

| Connection | When | Sent | Received |
| --- | --- | --- | --- |
| GitHub: signed version information (`version_signed.xml` + `.sig`) | At startup (if automatic update checks are on) or when you check manually | Nothing about you (a plain GET) | Version, download link, SHA-256 - trusted only with a valid signature |
| GitHub: update package `.zip` | Only when you accept an update | Nothing | The package, kept only if its SHA-256 matches |
| Web pages (help, change log, support, skin gallery...) | Only when you click a link **and confirm** the dialog showing the address | Opens your default browser | - |

**Full offline mode blocks every row above** (except links you click yourself, which open your browser).

## Data left by older versions

Version 26.12.0101 and earlier had an optional account. New versions delete it at startup, without any network call: the
session in Windows Credential Manager, the two Pro status files in the configuration folder and the account section of
`config.ini`.

## Verifying

The source is public at [tsumind-org/tsutramon](https://github.com/tsumind-org/tsutramon): network destinations are
declared in [`network-egress.json`](./network-egress.json) and checked in CI; see
[ADR-0003](./docs/adr/0003-du-lieu-o-thiet-bi-go-tai-khoan-pro.md) (Vietnamese). To verify a download: [Security](./SECURITY.md).
