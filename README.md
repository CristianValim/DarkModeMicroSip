# MicroSIP 3.23.7 — dark main window + pause music during calls

Unofficial build of [MicroSIP](https://www.microsip.org) 3.23.7 (the open-source SIP softphone for Windows)
with two small additions, built from the official source. Each one is also available as a standalone
patch in [`patches/`](patches/).

![Dark and light mode](docs/screenshots.png)

## Download

Get `MicroSIP.exe` from the [latest release](../../releases/latest) (Windows, 32-bit, no installer).

1. Put it in its own folder and run it. Outside the installer directory it runs in **portable mode**:
   settings, contacts and call log live next to the exe, and nothing is written to the registry.
2. To keep your current setup, copy your existing `MicroSIP.ini`, `contacts.db` and `call_log.db` to that
   folder. Enter the SIP password again once (see the note below).
3. To go back, just run the official MicroSIP; this build does not touch the original installation.

Things to know:

- It is **not an official release** and the exe is **not code-signed**, so Windows SmartScreen or your
  antivirus may warn about it. Check the SHA-256 shown on the release page, or build it yourself with
  the workflow below.
- The key used to encrypt the SIP password in `MicroSIP.ini` is not part of the public source, so the
  password saved by the official build cannot be read: enter it again once.
- Built without video (like MicroSIP Lite).

### Or apply the patches yourself

If you prefer to build from the official source, apply the patches to a copy of MicroSIP 3.23.7:

1. Get the official source (`microsip/` folder) from [microsip.org](https://www.microsip.org).
2. From the folder that contains `microsip/`, run:

   ```
   git apply path/to/DarkModeMicroSip/patches/microsip-3.23.7-darkmode.patch
   git apply path/to/DarkModeMicroSip/patches/microsip-3.23.7-pauseMediaOnCall.patch
   ```

3. Build with the workflow in `.github/workflows/build.yml`, or with the same toolchain.

The two patches are independent and can be applied in either order.

## 1. Dark mode for the main window

MicroSIP 3.23 already switches some windows (Settings, Account, incoming call…) to dark when Windows
is set to **dark app mode**, but the main window (dialer, Calls, Contacts) stayed light.
This completes it:

- dialer buttons, call/hang-up buttons, speed dial and bottom buttons (DND, AA, REC…)
- main tabs, Calls and Contacts lists with dark headers, search fields, volume sliders
- follows the Windows setting (*Settings → Personalization → Colors → app mode*) and switches live;
  in light mode everything looks exactly like the original
- side fix: `CThemeDialog::OnCtlColor` used to create a new brush on every `WM_CTLCOLOR*`
  message (GDI leak); brushes are now cached

Patch: [`patches/microsip-3.23.7-darkmode.patch`](patches/microsip-3.23.7-darkmode.patch)

## 2. Option: pause music during calls (`pauseMediaOnCall`)

New `[Settings]` option in `MicroSIP.ini`, **off by default**:

```ini
pauseMediaOnCall=1
```

- When an outgoing call starts or a call is answered, MicroSIP checks (read-only, via the Windows
  media session API) whether something is playing — Spotify, YouTube, a browser tab… Only then it
  presses the standard media play/pause key.
- When the last call ends, it presses the key again only if MicroSIP paused the music itself and it
  is not playing again already. Hold/unhold and a second call do not toggle anything.
- Its own key press is ignored by MicroSIP's media button handling, so it never answers or holds a call.
- The check runs on a worker thread; the WinRT DLLs are delay-loaded, so Windows 7 still works
  (the option just does nothing there).

Patch: [`patches/microsip-3.23.7-pauseMediaOnCall.patch`](patches/microsip-3.23.7-pauseMediaOnCall.patch)

[`tools/MicroSIP-musica.ps1`](tools/MicroSIP-musica.ps1) does the same with the existing `cmd*`
event commands, for the unmodified MicroSIP.

## Applying the patches

From a folder that contains the official source as `microsip/`:

```
git apply microsip-3.23.7-darkmode.patch
git apply microsip-3.23.7-pauseMediaOnCall.patch
```

They are independent and can be applied in either order.

## Build

GitHub Actions ([`.github/workflows/build.yml`](.github/workflows/build.yml)): pjproject 2.16
([`build/config_site.h`](build/config_site.h)), OpenSSL, opus and SQLiteCpp from vcpkg, bcg729 for
G.729, VS 2022, Release Win32. Built without video (like MicroSIP Lite). The resulting `MicroSIP.exe`
is pushed to the [`build-output`](../../tree/build-output) branch and attached to each release.

The source in this repository is MicroSIP 3.23.7 with the two changes below applied. The same changes are also available as standalone patches in `patches/`, which apply to the untouched official source.

## License

GPL v2, like MicroSIP (see [`LICENSE`](LICENSE)). MicroSIP is by Alex Vegerin; this repository is not affiliated with the official project.
