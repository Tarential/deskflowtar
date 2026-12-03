<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://github.com/deskflow/deskflow-artwork/blob/main/logo/deskflow-logo-dark-200px.png?raw=true">
  <source media="(prefers-color-scheme: light)" srcset="https://github.com/deskflow/deskflow-artwork/blob/main/logo/deskflow-logo-light-200px.png?raw=true">
  <img alt="Deskflow" src="https://github.com/user-attachments/assets/f005b958-24df-4f4a-9bfd-4f834dae59d6">
</picture>

**Deskflow** is a free and open source keyboard and mouse sharing app.
Use the keyboard, mouse, or trackpad of one computer to control nearby computers,
and work seamlessly between them.
It's like a software KVM (but without the video).
TLS encryption is enabled by default. Wayland is supported. Clipboard sharing is supported.

> [!TIP]
>
> **Chat with us**
>
> - Main discussion on Matrix: [`#deskflow:matrix.org`](https://matrix.to/#/#deskflow:matrix.org) ([Matrix clients](https://matrix.org/ecosystem/clients/))
> - Discussion also happens on IRC: `#deskflow` or `#deskflow-dev` on [Libera Chat](https://libera.chat/)
> - Start a [new discussion](https://github.com/deskflow/deskflow/discussions) on our GitHub project.

## Features in this fork

### Screen layout held by a client

Normally the screen layout (the server config) lives on the server, which is the computer with the
keyboard and mouse. In this fork, a client can hold the layout instead and send it to the server each
time it connects. The server needs no layout of its own and never has to read files from another
computer.

This helps when the keyboard-and-mouse computer dual-boots: both of its OSes accept the layout from
the same always-on client, so you keep one layout instead of two.

**How it behaves**

- The server names one client as its *config provider*. That client can always connect, even when
  the server has no config file.
- After connecting, the provider sends its layout. The server checks it and replaces its current
  layout without restarting.
- The server rejects a layout that doesn't parse, or that leaves out either the server's own screen
  name or the provider's screen name. The server's name can appear as an alias.
- The server ignores layouts from any other client.
- The client reads the file each time it connects, so edits take effect on the next reconnect.
- The server keeps the pushed layout only in memory. After a restart it waits for the provider to
  connect again (clients reconnect automatically).

**Requirements**

- Both ends must run this fork. It uses protocol version 1.9. Older clients and servers still
  connect, but a client talking to a server older than 1.9 won't send its layout. It logs a warning
  instead.
- The server must use TLS with client certificate checking, because a pushed layout replaces the
  whole config. Without it, the server refuses to start in this mode.
- The server must use a screen name that appears in the layout. On a dual-boot computer, set the
  same screen name in both OSes, or add the second name as an alias.

**Command line**

```sh
# Server: config file optional, accept the layout from the client named "layoutpc"
deskflow-core server --name gamingpc --enable-crypto --config-from-client layoutpc

# Client "layoutpc": send this layout each time we connect
deskflow-core client --name layoutpc --enable-crypto --push-config ~/deskflow-layout.conf gamingpc.local
```

If `--config <file>` is also given, the server uses that file until the provider sends its layout.

When the core runs without the GUI, it reads TLS files from `<settings dir>/tls/`, for example
`~/.config/Deskflow/tls/` on Linux:

- `deskflow.pem`: this computer's certificate and private key
- `trusted-servers`: on clients, the fingerprints of servers to trust
- `trusted-clients`: on servers, the fingerprints of clients to trust

Each trusted line has the form `v2:sha256:<lowercase hex>`. The GUI creates these files and asks
you to confirm fingerprints the first time two computers connect.

**GUI**

- *Server*: Settings → Server mode → **Accept screen layout from client**. Enter the client's
  screen name, or leave it empty to turn the feature off.
- *Client*: Settings → Client mode → **Send this computer's screen layout to the server**. A
  **Layout** button then appears next to the server address. It opens the usual layout editor, and
  saving there reconnects and sends the new layout. To send an existing config file, choose it as
  the external config in that editor.

### Building and running on recent macOS

This fork builds on recent macOS SDKs (CMake 4, Homebrew Qt) and makes a self-contained app:

- It skips the empty `--sysroot` flag when CMake leaves the SDK path unset, so linking works.
- It stops linking the AGL framework when the SDK no longer has it. Qt still asks for it.
- After `macdeployqt`, `cmake --install` runs `deploy/mac/bundle-deps.sh`. The script copies in the
  Qt frameworks and libraries that `macdeployqt` misses with Homebrew Qt (QtDBus, for example). It
  also points `deskflow-core` and the GUI at the bundled copies instead of the Qt install. Without
  it, the app fails at launch with "Library not loaded", or breaks the next time Homebrew upgrades.

```sh
cmake -S. -Bbuild -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt);$(brew --prefix openssl@3)" \
  -DCMAKE_INSTALL_PREFIX="$PWD/build/stage"
cmake --build build
cmake --install build          # produces build/stage/Deskflow.app
ditto build/stage/Deskflow.app /Applications/Deskflow.app
```

**Running only the client, without the GUI.** A launchd agent can start `deskflow-core` at login and
restart it if it exits. Save this as `~/Library/LaunchAgents/org.deskflow.client.plist`, changing
the screen name and server address:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>Label</key><string>org.deskflow.client</string>
  <key>ProgramArguments</key>
  <array>
    <string>/Applications/Deskflow.app/Contents/MacOS/deskflow-core</string>
    <string>client</string>
    <string>-f</string>
    <string>--debug</string><string>INFO</string>
    <string>--name</string><string>my-laptop</string>
    <string>server.local:24800</string>
  </array>
  <key>LimitLoadToSessionType</key><string>Aqua</string>
  <key>ProcessType</key><string>Interactive</string>
  <key>RunAtLoad</key><true/>
  <key>KeepAlive</key><true/>
  <key>ThrottleInterval</key><integer>10</integer>
  <key>StandardOutPath</key><string>/tmp/deskflow-client.log</string>
  <key>StandardErrorPath</key><string>/tmp/deskflow-client.log</string>
</dict>
</plist>
```

Load it with `launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/org.deskflow.client.plist`.

### Running the core as a systemd service with a watchdog

On Linux, `deskflow-core` supports the systemd service watchdog. When a unit sets `WatchdogSec=`,
the core's main loop checks in with systemd regularly. If the core hangs (for example a deadlock),
the check-ins stop and systemd restarts it. `Restart=always` can't catch that alone, because a
hung process never exits. Without `WatchdogSec=` this does nothing.

A user service for a client that always runs, including at boot when lingering is enabled
(`loginctl enable-linger`):

```ini
# ~/.config/systemd/user/deskflow-client.service
[Unit]
Description=Deskflow client
Wants=network-online.target
After=network-online.target graphical-session.target
StartLimitIntervalSec=0

[Service]
Type=simple
ExecStart=%h/.local/opt/deskflowtar/bin/deskflow-core client -f --name layoutpc --enable-crypto --push-config %h/deskflow-layout.conf gamingpc.local
Environment=DISPLAY=:0
Restart=always
RestartSec=3
WatchdogSec=20
NotifyAccess=main

[Install]
WantedBy=default.target
```

Install a stable copy first, so rebuilding doesn't swap the binary out from under the service,
then enable the service:

```sh
cmake --install build --prefix ~/.local/opt/deskflowtar
systemctl --user daemon-reload
systemctl --user enable --now deskflow-client.service
journalctl --user -u deskflow-client.service -f   # logs
```

After installing a new build, restart the service with
`systemctl --user restart deskflow-client.service`. The same approach works for the server: use
`deskflow-core server ...` in `ExecStart=`.
Add `--enable-crypto` if the server uses TLS. Then allow `deskflow-core` under Privacy & Security →
Accessibility and Local Network.

**Keeping Accessibility across rebuilds.** By default the installed app is signed ad-hoc. macOS
ties privacy grants (Accessibility, Input Monitoring) to an ad-hoc binary's exact hash, so every
rebuild silently loses them, even though System Settings still shows the switch on. Sign with a
stable identity instead. A self-signed code-signing certificate in a dedicated keychain is enough:

```sh
cat > cs.cnf <<'EOF'
[req]
distinguished_name=dn
x509_extensions=ext
prompt=no
[dn]
CN=Deskflow Local Signing
[ext]
basicConstraints=critical,CA:false
keyUsage=critical,digitalSignature
extendedKeyUsage=critical,codeSigning
EOF
openssl req -x509 -newkey rsa:2048 -nodes -days 3650 -config cs.cnf -keyout key.pem -out cert.pem
openssl pkcs12 -export -legacy -inkey key.pem -in cert.pem -name "Deskflow Local Signing" \
  -passout pass:tmp -out cs.p12
KC=~/Library/Keychains/deskflow-signing.keychain-db
security create-keychain -p "" $KC
security set-keychain-settings $KC          # don't auto-lock
security import cs.p12 -k $KC -P tmp -T /usr/bin/codesign
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "" $KC
rm key.pem cs.p12

cmake -Bbuild -DMACOS_CODESIGN_IDENTITY="Deskflow Local Signing" -DMACOS_CODESIGN_KEYCHAIN=$KC
```

`cmake --install` then signs the app, and signs `deskflow-core` under the app's identifier, so a
launchd-run client matches the app's Accessibility entry. If you switch from ad-hoc signing,
clear the old entry once with `tccutil reset Accessibility org.deskflow.deskflow` and allow
Deskflow again. A dedicated keychain is used because `codesign` can't unlock the login keychain
from a non-interactive build (`errSecInternalComponent`). Set
`MACOS_CODESIGN_KEYCHAIN_PASSWORD` if you give that keychain a password.

### Raw Input mouse capture on Windows servers

Upstream, a Windows server measures motion while the cursor is on a client screen by moving the
cursor back to the centre of the screen after every mouse report and measuring how far it got.
With a 4–8 kHz gaming mouse that is thousands of `SetCursorPos` calls a second, and the distances
are measured after Windows pointer acceleration.

In this fork the Windows server reads that motion from Raw Input instead:

- While the cursor is on a client screen, the server registers for raw mouse input on its
  hidden window for the active desktop. It follows desktop switches the same way the input hooks
  do, including the login and UAC secure desktops. When the cursor comes back, it unregisters.
- Reports are read in batches (`GetRawInputBuffer`) and added up into one motion event, so no
  movement is lost and the server does far less work per report. The counts are unaccelerated.
- The cursor is held still with a one pixel `ClipCursor` at the centre of the screen. The mouse
  hook still swallows local motion but does nothing else. The clip is released when the cursor
  comes back, on desktop switches (screen lock, UAC) and when the server stops.
- Absolute pointing devices (tablets, remote desktop, some VMs) don't report relative motion, so
  for those the server falls back to the old re-centring method automatically.
- Buttons, wheel and keyboard use the same paths as before. The network protocol is unchanged:
  clients get the same pixel motion messages.

Two server settings, under Settings → Server mode in the GUI (Windows only):

- **Use Raw Input for mouse motion on client screens**: on by default. Turn it off to get the old
  behaviour (`--no-raw-input`).
- **Pointer speed on client screens**: multiplier for raw motion, default 1.0
  (`--pointer-speed <multiplier>`). At 1.0 one mouse count is one pixel on the client. Fractions
  are carried between events, so slow movement isn't lost at low multipliers. This setting
  doesn't affect the fallback path.

```sh
# Windows server: raw input at 1.5x pointer speed
deskflow-core server -c deskflow-server.conf --pointer-speed 1.5
```

## Download

[![Downloads: Stable Release](https://img.shields.io/github/downloads/deskflow/deskflow/latest/total?style=for-the-badge&logo=github&label=Download%20Stable)](https://github.com/deskflow/deskflow/releases/latest)&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[![Downloads: Continuous Build](https://img.shields.io/github/downloads/deskflow/deskflow/continuous/total?style=for-the-badge&logo=github&label=Download%20Continuous)](https://github.com/deskflow/deskflow/releases/continuous)&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[![Download From Flathub](https://img.shields.io/flathub/downloads/org.deskflow.deskflow?style=for-the-badge&logo=flathub&label=Download%20from%20flathub)](https://flathub.org/apps/org.deskflow.deskflow)

> [!TIP]
> For macOS users, the easiest way to install and stay up to date is to use [Homebrew](https://brew.sh) with our [homebrew-tap](https://github.com/deskflow/homebrew-tap).

To use Deskflow, download one of our [packages](https://github.com/deskflow/deskflow/releases), install `deskflow` (from your package repository), or [build it](https://github.com/deskflow/deskflow/wiki/Building) from source.

## Stats

[![GitHub commit activity](https://img.shields.io/github/commit-activity/m/deskflow/deskflow?logo=github)](https://github.com/deskflow/deskflow/commits/master/)
[![GitHub top language](https://img.shields.io/github/languages/top/deskflow/deskflow?logo=github)](https://github.com/deskflow/deskflow/commits/master/)
[![GitHub License](https://img.shields.io/github/license/deskflow/deskflow?logo=github)](LICENSE)
[![REUSE status](https://api.reuse.software/badge/github.com/deskflow/deskflow)](https://api.reuse.software/info/github.com/deskflow/deskflow)

[![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=deskflow_deskflow&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=deskflow_deskflow)
[![Coverage](https://sonarcloud.io/api/project_badges/measure?project=deskflow_deskflow&metric=coverage)](https://sonarcloud.io/summary/new_code?id=deskflow_deskflow)
[![Code Smells](https://sonarcloud.io/api/project_badges/measure?project=deskflow_deskflow&metric=code_smells)](https://sonarcloud.io/summary/new_code?id=deskflow_deskflow)
[![Vulnerabilities](https://sonarcloud.io/api/project_badges/measure?project=deskflow_deskflow&metric=vulnerabilities)](https://sonarcloud.io/summary/new_code?id=deskflow_deskflow)

[![CI](https://github.com/deskflow/deskflow/actions/workflows/continuous-integration.yml/badge.svg)](https://github.com/deskflow/deskflow/actions/workflows/continuous-integration.yml)
[![CodeQL Analysis](https://github.com/deskflow/deskflow/actions/workflows/codeql-analysis.yml/badge.svg)](https://github.com/deskflow/deskflow/actions/workflows/codeql-analysis.yml)
[![SonarCloud Analysis](https://github.com/deskflow/deskflow/actions/workflows/sonarcloud-analysis.yml/badge.svg)](https://github.com/deskflow/deskflow/actions/workflows/sonarcloud-analysis.yml)

## Contribute

[![Good first issues](https://img.shields.io/github/issues/deskflow/deskflow/good%20first%20issue?label=good%20first%20issues&color=%2344cc11)](https://github.com/deskflow/deskflow/labels/good%20first%20issue) [![Open bounty issues](https://img.shields.io/github/issues/deskflow/deskflow/%F0%9F%92%8E%20bounty?label=💎%20open%20bounty%20issues&color=%2344cc11)](https://github.com/deskflow/deskflow/issues?q=is%3Aissue%20state%3Aopen%20label%3A%22%F0%9F%92%8E%20bounty%22) [![Rewarded bounties](https://img.shields.io/github/issues-search/deskflow/deskflow?query=label%3A%22%F0%9F%92%B0%20rewarded%22&label=%F0%9F%92%B0%20rewarded%20bounties&color=yellow)](https://github.com/deskflow/deskflow/issues?q=label%3A%22%F0%9F%92%B0%20rewarded%22%20sort%3Aupdated-desc)

There are many ways to contribute to the Deskflow project.

We're a friendly, active, and welcoming community focused on building a great app.

Read our [Contributing](https://github.com/deskflow/deskflow/wiki/Contributing) page to get started.

For instructions on building Deskflow, use the wiki page: [Building](https://github.com/deskflow/deskflow/wiki/Building)

## Operating Systems

We support all major operating systems, including Windows, macOS, Linux, and Unix-like BSD-derived.

> [!NOTE]
> On Windows, you will need to install the
> [Microsoft Visual C++ Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170#latest-microsoft-visual-c-redistributable-version).  
> Download latest: [`vc_redist.x64.exe`](https://aka.ms/vs/17/release/vc_redist.x64.exe) [`vc_redist.arm64.exe`](https://aka.ms/vs/17/release/vc_redist.arm64.exe)

Windows 10 or higher is required.

macOS 12 or higher is required.

Linux requires libei 1.3+ and libportal 0.8+ for the server/client. Additionally, Qt 6.7+ is required for the GUI.
Linux users with systems not meeting these requirements should use flatpak in place of a native package.

We officially support FreeBSD, and would also like to support: OpenBSD, NetBSD, DragonFly, Solaris.

## Repology

Repology monitors a huge number of package repositories and other sources comparing package
versions across them and gathering other information.

[![Repology](https://repology.org/badge/vertical-allrepos/deskflow.svg?exclude_unsupported=1)](https://repology.org/project/deskflow/versions)

**Note:** We are working with package maintainers to have our new package name adopted.

## Installing on macOS

When you install Deskflow on macOS, you need to allow accessibility access (Privacy & Security) to both the `Deskflow` app and the `deskflow` process.

If using Sequoia, you may also need to allow `Deskflow` under Local Network‍ settings (Privacy & Security).
When prompted by the OS, go to the settings and enable the access.

If you are upgrading and you already have `Deskflow` or `deskflow`
on the allowed list you will need to manually remove them before accessibility access can be granted to the new version.

macOS users who download directly from releases may need to run `xattr -c /Applications/Deskflow.app` after copying the app to the `Applications` dir.

It is recommend to install Deskflow using [Homebrew](https://brew.sh) from our [homebrew-tap](https://github.com/deskflow/homebrew-tap)

To add our tap, run:

```
brew tap deskflow/homebrew-tap
```

Then install either:

- Stable: `brew install deskflow`
- Continuous: `brew install deskflow-dev`

## Similar Projects

In the open source developer community, similar projects collaborate for the improvement of all
mouse and keyboard sharing tools. We aim for idea sharing and interoperability.

- [**Lan Mouse**](https://github.com/feschber/lan-mouse) -
  Rust implementation with the goal of having native front-ends and interoperability with
  Deskflow/Synergy.
- [**Input Leap**](https://github.com/input-leap/input-leap) -
  Deskflow/Synergy-derivative with the goal of continuing what Barrier started, after Barrier
  became a dead fork.
- [**Synergy**](https://symless.com/synergy) -
  Downstream commercial fork. Synergy sponsors Deskflow with financial support and contributes code ([learn more](https://github.com/deskflow/deskflow/wiki/Relationship-with-Synergy)).

## FAQ

### Is Deskflow compatible with Synergy, Input Leap, or Barrier?

Yes, Deskflow has network compatibility with all forks:

- Requires Deskflow >= v1.17.0.96
- Deskflow will _just work_ with Input Leap and Barrier (server or client).
- Connecting a Deskflow client to a Synergy 1 server will also _just work_.
- To connect a Synergy 1 client, you need to select the Synergy protocol in the Deskflow server settings.

_Note:_ Only Synergy 1 is compatible with Deskflow (Synergy 3 is not yet compatible).

### Is Deskflow compatible with Lan Mouse?

We would love to see compatibility with Lan Mouse. This may be quite an effort as currently the way they handle the generated input is very different.

### If I want to solve issues in Deskflow do I need to contribute to a fork?

We welcome PRs (pull requests) from the community. If you'd like to make a change, please feel
free to [start a discussion](https://github.com/deskflow/deskflow/discussions) or
[open a PR](https://github.com/deskflow/deskflow/wiki/Contributing).

### Is clipboard sharing supported?

Absolutely. The clipboard-sharing feature is a cornerstone feature of the product and we are
committed to maintaining and improving that feature.

### Is Wayland for Linux supported?

Yes! Wayland (the Linux display server protocol aimed to become the successor of the X Window
System) is an important platform for us.
The [`libei`](https://gitlab.freedesktop.org/libinput/libei) and
[`libportal`](https://github.com/flatpak/libportal) libraries enable
Wayland support for Deskflow. We would like to give special thanks to Peter Hutterer,
who is the author of `libei`, a major contributor to `libportal`, and the author of the Wayland
implementation in Deskflow. Others such as Olivier Fourdan and Povilas Kanapickas helped with the
Wayland implementation.

Some features _may_ be unavailable or broken on Wayland. Please see the [known Wayland issues](https://github.com/deskflow/deskflow/discussions/7499).

### Where did it all start?

Deskflow was first created as Synergy in 2001 by Chris Schoeneman.
Read about the [history of the project](https://github.com/deskflow/deskflow/wiki/History) on our
wiki.

## Meow'Dib (our mascot)

![Meow'Dib](https://github.com/user-attachments/assets/726f695c-3dfb-4abd-875d-ed658f6c610f)

## Deskflow Contributors

[![Sponsored by Synergy](https://raw.githubusercontent.com/deskflow/deskflow-artwork/b2c72a3e60a42dee793bd47efc275b5ee0bdaa5f/misc/synergy-sponsor.svg)](https://symless.com/synergy)

[Synergy](https://symless.com/synergy) sponsors the Deskflow project by contributing code and providing financial support ([learn more](https://github.com/deskflow/deskflow/wiki/Relationship-with-Synergy)).

Deskflow is made by possible by these contributors.

 <a href = "https://github.com/deskflow/deskflow/graphs/contributors">
   <img src = "https://contrib.rocks/image?repo=deskflow/deskflow"/>
 </a>

## License

This project is licensed under [GPL-2.0](LICENSE) with an [OpenSSL exception](LICENSES/LicenseRef-OpenSSL-Exception.txt).
