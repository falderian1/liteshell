# liteshell

Minimal replacement for `plasmashell` (Plasma 6, KWin Wayland).

Built because stock plasmashell stalls 1-5s on roughly 1 in 5
`Meta+1..9` task switches. Design removes the suspected causes:

- task list driven directly by KWin's `org_kde_plasma_window_management`
  Wayland protocol: no polling, no `KWindowSystem` window tracking
- no live window thumbnails, no hover previews on the bar
- one panel window per output, no per-desktop containment reload
- no animations on task switch

The protocol allows only one client to bind it. Stop plasmashell before
starting liteshell, otherwise the task list is disabled with a warning.

## V1 scope

- Bottom panel: Apps button, task buttons, clock/date
- `Meta+1..9` global shortcuts re-registered by liteshell itself
  (the stock ones belong to plasmashell's task manager and die with it)
- App launcher popup: scans XDG `.desktop` files, filter + launch
- Wallpaper surface (background layer; gradient unless configured)
- System tray and notification server are **not** in v1 yet.
  While liteshell replaces plasmashell, tray icons and desktop
  notifications are absent. Applications keep running.

## Build

Qt6 + KF6 are already on a Plasma system, so no new runtime stack.

Arch:

```bash
sudo pacman -S --needed base-devel cmake pkgconf qt6-declarative qt6-svg \
  kglobalaccel kglobalacceld layer-shell-qt wayland
```

Fedora (package names vary; the `kglobalacceld` daemon is part of Plasma):

```bash
sudo dnf install cmake gcc-c++ pkgconf-pkg-config qt6-qtbase-devel \
  qt6-qtdeclarative-devel qt6-qtsvg kf6-kglobalaccel-devel \
  layer-shell-qt-devel wayland-devel
```

CMake targets are authoritative: `Qt6::Core`, `Qt6::Gui`, `Qt6::Quick`,
`KF6::GlobalAccel`, `LayerShellQt::Interface`, `PkgConfig::WAYLAND_CLIENT`,
plus `wayland-scanner` (from the `wayland` package).

`protocols/plasma-window-management.xml` is vendored from KDE
(`SPDX-License-Identifier: LGPL-2.1-or-later`) and compiled into the binary
with `wayland-scanner`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

## Run from folder (no install)

No `cmake --install` or package needed. After building above, stop
plasmashell and run the binary straight from the repo.

Find the real plasmashell unit first (name differs by distro; on Plasma 6
it is usually `plasma-plasmashell.service`, not `plasmashell.service`):

```bash
systemctl --user list-unit-files | grep -i plasma
```

Then, from a terminal inside the Wayland session:

```bash
cd liteshell
systemctl --user stop plasma-plasmashell.service
./build/liteshell
```

Check the bar and `Meta+1..9` task switching. Rollback:

```bash
systemctl --user start plasma-plasmashell.service
```

## Install

```bash
sudo cmake --install build --prefix /usr
```

Installs `/usr/bin/liteshell`, `/usr/lib/systemd/user/liteshell.service`,
and `/usr/share/applications/liteshell.desktop`. You can still run
`/usr/bin/liteshell` directly, or use it for permanent replacement.

## Permanent replacement

Override the plasmashell unit:

```bash
systemctl --user edit plasma-plasmashell.service
```

```ini
[Service]
ExecStart=
ExecStart=/usr/bin/liteshell
```

Remove the override file and run
`systemctl --user daemon-reload`, then start the unit again to roll back.
The installed `liteshell.service` is an alternative autostart unit for
non-Plasma setups; do not enable it while the plasmashell override is active.

## Config

`~/.config/liteshell/liteshell.conf` (QSettings):

- `panelHeight` — panel height in px, default `44`
- `wallpaper` — absolute path to wallpaper image; empty = gradient

## Troubleshooting

- `liteshell --check-models` prints task/app counts and exits; it binds the
  Wayland protocol too, so stop plasmashell first.
- `liteshell --smoke-test` starts windows and quits after 0.5s.
- If `org_kde_plasma_window_management` is unavailable, the log says
  `task list disabled`; check that plasmashell is stopped and KWin is running.
- If `Meta+1..9` do nothing, plasmashell may still own the
  shortcuts (`~/.config/kglobalshortcutsrc`, groups `task-1..9`).
  Stop plasmashell first; liteshell registers under its own
  `liteshell` component.
- Empty/blank app icons usually mean SVG icon support is missing; install
  `qt6-svg` (Arch) / `qt6-qtsvg` (Fedora).
- Second instance exits immediately (single-instance lock).
