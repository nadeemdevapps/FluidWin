# Personal FluidWin repository

`nadeemdevapps/FluidWin` is the personal copy of FluidWin. It is not a mirror of the
upstream repository: it carries its own features on top of the upstream release.

## Base and sync policy

- The base is upstream **1.6.0** (`0057bd5`, released 2026-12-10), synced up to the
  current upstream tip `8e574c2` (1.6.0 plus three README-localization commits). It
  was brought in on 2026-12-11 through a `sync/1.6.0` branch, then merged into `main`.
- `main` is the personal branch. All personal features, fixes, experiments and
  documentation are committed **directly to `main`** and pushed to `origin/main`.
- When a new upstream release appears: merge `upstream/main` into a `sync/<version>`
  branch, resolve conflicts there **keeping every personal feature**, build and
  verify, then merge into `main`. Never fast-forward `main` to upstream verbatim.
- Upstream pull requests are no longer used. PR #58 was closed on 2026-12-11 and
  its `feat/launcher-notch-control-center` and `pr-assets` branches were deleted.
  Features are kept here regardless of whether upstream accepts them.

## Personal features (built on 1.5.1, preserved through the 1.6.0 sync)

- Launcher: Pinned / Recent sections, pin / unpin, reorder pinned tiles,
  full-name tooltip, search extras, keyboard navigation, file drop on a tile.
- Store-app icons from the package manifest instead of the exe.
- Notch: music progress bar with seek, compact music/timer pills, 12/24-hour clock
  and weekday/date switches, keep-awake and do-not-disturb panels, timer
  pause/resume, opening delay, shelf persistence and right-click menu, brightness
  in the notch (manual changes only, correct behaviour at 0 % and 100 %).
- Control Center: Wi-Fi tile shows the connected network name (SSID), Bluetooth
  tile with an arrow to a paired-devices page.
- Dock: **last frame of minimized windows** in previews and overview
  (`istantanee.h`), and **previews for the active maximized app**
  (`anteprimaPropriaASchermoIntero` narrowed to genuine fullscreen).
- Widgets / AI Monitor: experimental base for future work, off by default
  (`dockAI = false`), no Logitech G HUB widget, no screenshots. Adapted from
  **PR #35 by @CJKaufman**. It was kept through the sync because it did not cause
  trouble; if it ever conflicts or gets in the way, it can be removed.

## Upstream 1.6.0 features now included

Games library (Steam / Epic / GOG / Xbox / EA / Ubisoft / Battle.net, off by
default), better full-screen game detection, **the notch steps aside** (#57),
liquid-glass menu styles (Droplet / Capsules / Island) and preview styles
(Pedestal / Fan / List), 12-hour clock, close/force-quit background apps from the
Control Center, HTTPS-only games downloads, Turkish polish, and the release-review
fixes (app moved after an update, Arabic Latin text, Downloads drag, clipboard
reuse, glass after a graphics driver reset, and many small ones).

## Fork-specific adjustments made during the sync

- `aggiorna.h` now checks **only this fork's releases**
  (`/repos/nadeemdevapps/FluidWin/releases/latest`), and "Check for updates" is
  off by default (`aggiornamenti = false`). Otherwise the official 1.6.0 exe
  could replace the personal build and remove all personal features.
- `compila.ps1` keeps `-lbthprops` (needed by `bluetooth.h`); everything else
  matches upstream's compile flags.
- `dock.h`: `IndiceL` has an `int` constructor and an implicit `operator int()` so
  the personal indexed grid (Pinned / Recent / search extras) and the 1.6.0 games
  mode share the same `filtrate` vector; `appDi()` and `filtra()` follow
  `elencoAttivo()`. Settings sections `S_WIDGET` and `S_GIOCHI` both exist.
- `vetrina.h`: the new liquid-glass preview styles also draw the personal
  `istantanee.h` last-frame cache for minimized windows, so the feature works
  with the default style 2 (Fan) as well as the classic style 0.
- `dock.h` clock: with "like Windows" the 1.6.0 `testi::ora()` is used (so `Ora12`
  works); the personal explicit 12/24-hour choice still overrides it.
- `docs/PERSONAL.md` (this file) is the tracked policy note. `WORKLOG.md` is the
  local work log (ignored by git); it records each change and how it was verified.

## Remotes and ownership

- `origin` = `https://github.com/nadeemdevapps/FluidWin.git` (this repository; push).
- `upstream` = `https://github.com/clooudfn/FluidWin.git` (fetch only).
- Only the owner can push. Commits are authored by
  `Nadeem <nadeem.devapps@gmail.com>`.
- Features that only make sense with specific hardware are not kept (the Logitech
  G HUB widget was removed because there is no Logitech hardware here).
