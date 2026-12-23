<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="kelpie-logo-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="kelpie-logo-light.png">
    <img alt="MPC-Kelpie logo" src="kelpie-logo-light.png" width="180">
  </picture>
</p>

# MPC-Kelpie

MPC-Kelpie is a fork of [MPC-HC](https://github.com/clsid2/mpc-hc) with a few
additional features. It follows the upstream `develop` branch and is updated
regularly.

This is not an official MPC-HC build. Please report problems with MPC-Kelpie
in this repository, not to the MPC-HC project.

## Features

All options added by MPC-Kelpie are disabled by default. With these options
disabled, the player behaves the same as the upstream version it is based on,
except for the default theme.

- Color Controls button for the toolbar (Options > Player > Toolbar Layout).
  It has its own icon and does not use one of the four custom button slots.
- "Load Subtitles..." and "Download Subtitles..." in the menu of the subtitles
  toolbar button. The button is also enabled when the open video has no
  subtitles.
- New versions can be installed from the player (Help > Check for updates). The
  portable version opens the download of the new zip instead.
- The Options dialog opens at the position where it was last closed.
- MPC-Kelpie theme style with dark and light colours and its own toolbar icons.
  It is the default style and starts in dark mode. The Windows 10 and Windows 11
  styles remain available in Options > Advanced (`ModernThemeStyle`), and the
  light and Windows default modes in Options > Player > User Interface.
  On Windows 11, the minimize, maximize and close buttons use the theme colours
  if the Windows App Runtime 2 is installed. The start screen has knotwork in
  the corners and a reflection of the logo in water. The played part of the
  seekbar and the volume look like water too.

The following options are available in Options > Advanced:

| Option | Description |
|---|---|
| `MouseDragPanVideo` | Pan the video vertically by dragging with the left mouse button (fullscreen only). |
| `MouseDragSubtitles` | Move the subtitles vertically by dragging them with the left mouse button (fullscreen only). |
| `RememberFileViewSettings` | Remember the vertical image position, subtitle position and subtitle size for each file. |
| `RememberFileColorSettings` | Remember brightness, contrast, hue and saturation for each file. |
| `InheritSettingsFromFolder` | A file without saved settings starts with the settings of the most recently played file from the same folder. Requires `RememberFileViewSettings` or `RememberFileColorSettings`. |
| `KeepSubtitlePosAndSize` | Keep the current subtitle position and size when other subtitles are selected, loaded or downloaded for the same file. |
| `HideColorControlsHue` | Hide the hue slider in the Color Controls dialog. |

Per-file settings are stored as part of the recent files history.

See [CHANGELOG.md](../CHANGELOG.md) for a dated list of changes.

## Relationship to MPC-HC

MPC-Kelpie is based on the `develop` branch of
[clsid2/mpc-hc](https://github.com/clsid2/mpc-hc). Upstream changes are merged
regularly, and always after an upstream stable release. Each release states
the upstream commit it is based on.

Each feature is kept in its own commit, so it can be submitted upstream if the
MPC-HC maintainers are interested.

MPC-Kelpie is not affiliated with or endorsed by the MPC-HC project.

## Download

Download the [latest release](https://github.com/rami-bakhit/mpc-kelpie/releases/latest)
from the Releases page. Each release contains:

- an installer, `MPC-Kelpie.<version>.x64.exe`
- a portable zip, `MPC-Kelpie.<version>.x64.zip`
- the complete source code of MPC-Kelpie, including all submodules used by
  the build, and of the included MPC Video Renderer
- `SHA256SUMS.txt` with the SHA-256 checksums of these files
- `kelpie-version.txt`, the signed version file used by the update check

Builds are 64-bit (x64) only. The installer and the program are not digitally
signed, so Windows SmartScreen may show a warning the first time one of them
is started.

The release packages include MPC Video Renderer built from
[rami-bakhit/MPCVideoRenderer](https://github.com/rami-bakhit/MPCVideoRenderer),
with patches that allow hue and saturation in Color Controls to apply to
Dolby Vision video in both DirectX 9 and DirectX 11 modes.

MPC-Kelpie 2.8.7-3 includes our build of MPC Video Renderer 0.11.2.2671,
from commit `ea9e2b7`, based on clsid2/MPCVideoRenderer at `c79dc5f` with
two later commits from Aleksoid1978/VideoRenderer. MPC-HC 2.8.7 bundles the
same version of the renderer without the Dolby Vision patches.

## Running alongside MPC-HC

MPC-Kelpie uses its own settings, window and file associations, so it can be
installed and used next to MPC-HC. Settings are not imported from MPC-HC.

For portable use, place an `.ini` file with the same name as the executable in
the same folder, for example `mpc-kelpie64.ini` next to `mpc-kelpie64.exe`.

## Building

MPC-Kelpie is built the same way as MPC-HC. See
[docs/Compilation.md](../docs/Compilation.md) for instructions. Clone the
repository with submodules:

```
git clone --recursive https://github.com/rami-bakhit/mpc-kelpie.git
```

The default branch is `main`.

## Branches

| Branch | Purpose |
|---|---|
| `main` | MPC-Kelpie: upstream plus all fork features. Releases are tagged here. History is never rewritten. |
| `develop` | Unmodified mirror of upstream `develop`. |
| `feature/*`, `fix/*`, `docs/*`, `sync/*` | Short-lived branches, each with one change. Merged into `main` through a pull request and then deleted. |

Release tags are named `kelpie-<upstream version>-<n>`, for example
`kelpie-2.8.2-1`.

## Reporting issues

Open an issue in this repository and include:

- the MPC-Kelpie version (Help > About shows the version, commit and branch)
- your Windows version, GPU and video renderer
- steps to reproduce the problem

If the problem also occurs with the official MPC-HC build, it should be
reported to the MPC-HC project. A link to the upstream issue is welcome here
as well.

## License

MPC-Kelpie is a modified version of MPC-HC and is distributed under the same
license, the GNU General Public License version 3 (see
[COPYING.txt](../COPYING.txt)). Changes made in this fork are listed with
dates in [CHANGELOG.md](../CHANGELOG.md) and in the commit history.

Third-party components are subject to their own licenses, as in MPC-HC.

## Credits

MPC-HC is the work of its original authors, clsid2 and the contributors listed
in [docs/Authors.txt](../docs/Authors.txt). MPC-Kelpie is maintained by
[rami-bakhit](https://github.com/rami-bakhit).
