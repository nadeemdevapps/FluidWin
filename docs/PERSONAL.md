# Personal FluidWin repository

`nadeemdevapps/FluidWin` is the personal copy of FluidWin. It is not a mirror of the
upstream repository and it does not need to stay in sync with it.

## Branch policy

- `main` is the personal branch. All personal features, fixes, experiments and
  documentation are committed **directly to `main`** and pushed to `origin/main`.
- `personal/*` branches are optional testing branches. After testing, the work is
  merged or fast-forwarded into `main`.
- `feat/*` and `contrib/*` branches exist only for upstream pull requests. They are
  based on `upstream/main`, stay separate from personal work, and are not part of
  `main` unless the upstream PR is merged or the work is deliberately brought back.

## Releases

- Every push to `main` runs `.github/workflows/release.yml`: it compiles
  `FluidWin.exe` with the same `compila.ps1` and MSYS2 UCRT64 toolchain used
  locally, checks the version, and publishes a GitHub Release with
  `FluidWin.exe`, `FluidWin-x.y.z.zip` and `FluidWin.exe.sha256` attached.
- The base version is `FILEVERSION` in `icona.rc`, bumped by hand. The release
  number at the end (`R1`, `R2`, ...) is added by the workflow as the 4th part of
  the exe version (`1.5.1.2` is "FluidWin 1.5.1 R2") and keeps counting after the
  highest published one.
- `aggiorna.h` points at this repository, so a FluidWin installed from these
  releases updates itself from them: the release tag is the version (4 parts when
  the release number is there) and the zip attached to it is checked against
  GitHub's SHA-256 before replacing the exe.
- No Actions artifacts are uploaded: the exe is only a release asset, so the
  account's Actions storage quota stays free.

## Naming

- The visible name of the build is **NFwin** (exe `NFwin.exe`, zip
  `NFwin-x.y.z.zip`, release titles, tray tooltip, menus, settings, update card,
  README). It tells users this is the personal build.
- Internal names stay **FluidWin** on purpose: window classes, mutex, registry
  keys, `%LOCALAPPDATA%\FluidWin`, the settings keys and the repository name. This
  keeps the code close to upstream, so a future sync or upstream PR touches fewer
  files.

## Remotes

- `origin` = `https://github.com/nadeemdevapps/FluidWin.git` (this repository; push).
- `upstream` = `https://github.com/clooudfn/FluidWin.git` (fetch only).

`upstream` is used only when we want a new upstream release. Conflicts are resolved
on a branch and then merged into `main`.

## Ownership

- The repository is personal: only the owner can push. There are no collaborators.
- Commits are authored by the owner (`Nadeem <nadeem.devapps@gmail.com>`), so GitHub
  links them to the `nadeemdevapps` account.
- Upstream pull requests are optional. If the upstream owner merges them, great; if
  not, the personal app continues from `main`.
- Features that only make sense with specific hardware are not kept. The Logitech
  G HUB widget was removed because there is no Logitech hardware here.

## Future option: standalone repository

This repository is a fork on purpose for now: the fork keeps the door open for
upstream pull requests and for pulling new upstream releases.

If upstream stops making useful developments, or the personal direction becomes more
important, the repository can become standalone:

- create a new repository under the owner's account and push `main` there;
- keep `upstream` as a fetch-only remote for occasional reference;
- the trade-off: to send an upstream pull request later, we would have to fork the
  upstream repository again;
- syncing with upstream would be manual.

That decision is not made now. Until then, `main` stays the personal branch and
`feat/*` stays the upstream pull-request path.

`WORKLOG.md` is the local work log (ignored by git); it records each change and how
it was verified. This file is the tracked policy note.
