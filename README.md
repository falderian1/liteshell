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

## Features

- Professional panel design with customizable layout: launcher, task
  buttons, media controls, CPU/GPU/MEM vitals with per-metric toggles,
  tray/status icons, clock/date and Control Center button. Modules can be
  shown/hidden and reordered (including flexible space) in Settings.
  Panel colors follow the active Plasma color scheme with translucent tint,
  and popups match the Professional bar surface/radius
- `Meta+1..9` global shortcuts re-registered by liteshell itself
  (the stock ones belong to plasmashell's task manager and die with it)
- App launcher popup: scans XDG `.desktop` files, filter + launch
- Calendar popup: click the clock, month navigation, today highlight
- Media widget: MPRIS players over D-Bus (`playerctl` not needed),
  previous/play-pause/next buttons and title/artist, inline on the bar and
  as a Now Playing card in the Control Center tray popup
- Vitals popup: CPU usage/temp, GPU usage/temp (AMD/Intel sysfs,
  NVIDIA via `nvidia-smi`), memory usage
- Control Center: Now Playing media card, output volume/mute,
  brightness (PowerDevil D-Bus like Plasma, fallback `brightnessctl` or
  backlight sysfs/logind), system dark/light color mode toggle
  (`plasma-apply-colorscheme`), Wi-Fi (`nmcli`), Bluetooth (`bluetoothctl`),
  battery status and power profiles (`power-profiles-daemon`),
  Notifications and Clipboard buttons, suspend/reboot/power off, and
  buttons opening stock KDE System Settings sections: Sound
  (`kcm_pulseaudio`) for full output/input device organizer, Display
  (`kcm_kscreen`), Colors (`kcm_colors`), Bluetooth (`kcm_bluetooth`),
  Mouse (`kcm_mouse`), plus generic System Settings
- Notification server: claims `org.freedesktop.Notifications`, shows
  top-right toasts with actions, keeps history (max 100) and Do Not Disturb
  in the Notifications popup. If stock plasmashell still owns the name,
  liteshell retries every 2s and the popup shows the owner state
- Clipboard history: `wl-paste --watch` / `wl-copy` (text, max 50 entries,
  persisted in the cache dir), click to copy, remove/clear; open from
  Control Center or `Meta+V`
- Power card: battery percentage/charging state from sysfs and
  `power-saver` / `balanced` / `performance` profiles
- LiteShell Settings popup (Control Center → LiteShell Settings):
  Compact/Normal/Large size presets; panel position (bottom/top), height,
  opacity, corner radius, edge margin; module order with flexible space;
  show/hide every bar module; per-metric vitals toggles; tray overflow
  mode and max icon count; status icon show/hide and reorder; clock/date
  presets plus custom date format; UI/vitals font sizes and bar icon size;
  wallpaper path override; reset to defaults. Changes apply live
- One popup open at a time per output; closes on Escape, launch/clicks,
  or focus loss
- Follows the active Plasma look: reads the live color scheme from
  `~/.config/kdeglobals`, uses the Plasma icon theme (Breeze/Breeze Dark),
  and picks up the configured Plasma desktop wallpaper automatically
- Wallpaper surface (background layer; gradient fallback when no Plasma
  wallpaper is found)
- System tray: hosts StatusNotifierItem watcher/icons over D-Bus. Left
  click activates/minimizes, right click opens the item's DBusMenu (with
  submenus and checkable items); existing and newly registered items are
  discovered. If stock plasmashell owns `org.kde.StatusNotifierWatcher`,
  liteshell retries every 2s and the popup/menu stays unavailable until
  it is stopped. Legacy XEmbed tray icons are not supported.
- Status icons on the bar: volume/mute toggle, notifications popup with
  unread count and DND badge, Bluetooth toggle, display icon opening the
  Control Center, and clipboard history popup (brightness/volume/Wi-Fi/power)

## Build

Qt6 + KF6 are already on a Plasma system, so no new runtime stack.

Arch:

```bash
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-declarative \
  qt6-svg kglobalaccel kglobalacceld layer-shell-qt wayland
```

Optional runtime helpers for panel widgets (missing ones just show `n/a`):

- `wireplumber` and PipeWire (`wpctl`) or `libpulse` (`pactl`) for volume
- `brightnessctl` for brightness when PowerDevil D-Bus or backlight
  sysfs/logind is unavailable
- `networkmanager` (`nmcli`) for Wi-Fi toggle
- `bluez-utils` (`bluetoothctl`) for Bluetooth toggle
- `wl-clipboard` (`wl-paste`, `wl-copy`) for clipboard history
- `power-profiles-daemon` for power profile switching
- `systemsettings` for the KDE Settings button
- `nvidia-utils` (`nvidia-smi`) for NVIDIA GPU vitals

Fedora (package names vary; the `kglobalacceld` daemon is part of Plasma):

```bash
sudo dnf install cmake gcc-c++ pkgconf-pkg-config qt6-qtbase-devel \
  qt6-qtdeclarative-devel qt6-qtsvg kf6-kglobalaccel-devel \
  layer-shell-qt-devel wayland-devel
```

CMake targets are authoritative: `Qt6::Core`, `Qt6::Gui`, `Qt6::Quick`,
`Qt6::DBus`, `KF6::GlobalAccel`, `LayerShellQt::Interface`,
`PkgConfig::WAYLAND_CLIENT`, plus `wayland-scanner` (from `wayland`).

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

`~/.config/liteshell/liteshell.conf` (QSettings, `[General]` group):

- `barSize` — `compact`, `normal` (default), `large`; quick presets apply
  panel height/radius, UI/vitals font sizes and icon size together
- `panelPosition` — `bottom` (default) or `top`; popups follow the panel edge
- `panelHeight` — 40..72 px, default `44`
- `panelOpacity` — 0.2..1.0, default `0.93`
- `panelRadius` — 0..24 px, default `6`
- `panelMargin` — 0..8 px, default `4`
- `moduleOrder` — comma-separated order of `launcher`, `tasks`, `spacer`,
  `media`, `vitals`, `tray`, `status`, `clock`, `controls`; `spacer` is
  the flexible gap pushing following modules to the right
- `showLauncher`, `showTasks`, `showMedia`, `showTrayMedia`,
  `showVitals`, `showClock`, `showControls`, `showTray`, `showStatus` —
  show/hide panel widgets (including tray and status icons) and the
  Control Center Now Playing card, default `true`
- `showVitalsCpu`, `showVitalsGpu`, `showVitalsMem`,
  `showVitalsCpuTemp`, `showVitalsGpuTemp` — individual vitals metrics,
  default `true`
- `trayMaxIcons` — 0..12 (0 = all, default `5` visible before overflow)
- `trayOverflow` — `menu` (default, overflow chevron), `hide` (hide extras)
  or `all` (show every tray icon)
- `statusOrder` — comma-separated order of `volume`, `notifications`,
  `bluetooth`, `display`, `clipboard`
- `showStatusVolume`, `showStatusNotifications`,
  `showStatusBluetooth`, `showStatusDisplay`, `showStatusClipboard` —
  status icon toggles, default `true`
- `barFontSize` — UI text size 8..18 px, default `11`
- `dataFontSize` — vitals text size 8..18 px, default `10`
- `barIconSize` — bar icon size 12..28 px, default `18`
- `taskLabels` — `true` shows window titles, `false` = icon-only tasks
- `clock24h`, `clockSeconds`, `clockInlineDate`, `showDate` — clock
  options, defaults `true`, `false`, `false`, `true`
- `dateFormat` — Qt date format, default `ddd dd MMM`
- `wallpaper` — absolute path to override the Plasma wallpaper; empty =
  use the wallpaper from Plasma's desktop config, then the gradient
  fallback
- `doNotDisturb` — notification Do Not Disturb toggle set from the
  Notifications popup, default `false`

Most settings also have a live UI: open Control Center and click
**LiteShell Settings**. Theme colors and icons are not configured here:
liteshell watches `~/.config/kdeglobals` and reloads when the Plasma color
scheme or icon theme changes.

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
- Control Center controls showing `n/a`: install the optional helper
  listed above; sliders/buttons stay disabled when the helper is absent.
- Notifications popup says another daemon owns
  `org.freedesktop.Notifications`: stock plasmashell is still running.
  Stop/override it; liteshell retries registration every 2s.
- Clipboard popup says unavailable: install `wl-clipboard`; clipboard
  history only works in a Wayland session.
- No tray icons: stock plasmashell is still running and owns
  `org.kde.StatusNotifierWatcher`; liteshell retries every 2s. Legacy
  XEmbed-only apps are not shown; most Qt/GTK/Electron apps use
  StatusNotifierItem.
- Right-click tray menu empty: the app must export DBusMenu; otherwise
  right click sends `ContextMenu`. Items with `ItemIsMenu=true` open their
  menu on left click.
- KDE Settings button does nothing: install `systemsettings` (or
  `systemsettings6` on older packages).
