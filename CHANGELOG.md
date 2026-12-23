# Changelog

All notable changes to MPC-Kelpie are documented in this file. Changes made
in upstream MPC-HC are not listed here.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Release tags are named `kelpie-<upstream version>-<n>`. Each entry includes
the date the change was first made.

## [kelpie-2.8.7-3] - 2026-12-23

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`ec00c22d2` (2026-12-21).

### Added

- In the MPC-Kelpie theme, the start screen with the built-in logo has
  knotwork in the corners and a reflection of the logo in water (2026-12-23).
- In the MPC-Kelpie theme, the played part of the seekbar and the volume look
  like water, which rises at the position mark while it is dragged
  (2026-12-23).

## [kelpie-2.8.7-2] - 2026-12-23

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`ec00c22d2` (2026-12-21).

### Added

- "Install now" button in the update window. It downloads the new version,
  installs it and starts the player again. The portable version opens the
  download of the new zip instead (2026-12-22).

### Changed

- Updates are signed. The player offers a new version only if the signature is
  valid, and checks the downloaded installer before it is started (2026-12-22).
- Checked toolbar buttons, such as Shuffle, Repeat and Mute, are shown by a
  turquoise icon instead of a square behind it (2026-12-22).
- The MPC-Kelpie theme uses only shades of turquoise for texts, buttons,
  borders, scroll bars and toolbar icons, in the dark and the light mode.
  Toolbars from the `Toolbars` folder follow it (2026-12-22).
- The minimize, maximize and close buttons use the colours of the MPC-Kelpie
  theme on Windows 11 when the Windows App Runtime 2 is installed. Otherwise
  they keep the system colours (2026-12-22).

### Fixed

- The Color Controls button has its own icon with the toolbars from the
  `Toolbars` folder instead of a greyed-out Play icon (2026-12-22).
- The mouse pointer is no longer hidden while a menu is open (2026-12-22).
- The installer can close the player while a file is open. Before, it reported
  that it was unable to close the application (2026-12-22).

## [kelpie-2.8.7-1] - 2026-12-22

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`ec00c22d2` (2026-12-21).

### Added

- `HideColorControlsHue` option to hide the hue slider in the Color Controls
  dialog. The installer turns it on together with the other MPC-Kelpie
  options (2026-12-21).

### Changed

- The bundled MPC Video Renderer is updated to our build of 0.11.2.2671,
  based on clsid2/MPCVideoRenderer at `c79dc5f` with two later commits from
  Aleksoid1978/VideoRenderer, with both Dolby Vision colour control patches
  retained (2026-12-21).

### Fixed

- The Polish translation uses correct quotation marks and spacing around
  inserted values, and several entries are reworded to match the program,
  such as sorting the playlist by file name (2026-12-02).

## [kelpie-2.8.4-2] - 2026-10-26

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`6898c670d` (2026-10-25).

### Added

- The installer can register MPC-Kelpie for audio and video files. The
  option is selected for a new installation and cleared for an upgrade.
  Windows still asks which program to use by default (2026-10-25).
- The installer can turn on the MPC-Kelpie options in Options > Advanced
  and add the Options, Subtitles, Audio and Color Controls buttons to the
  toolbar. The option is selected for a new installation and cleared for an
  upgrade. A toolbar layout that was already changed is kept (2026-10-25).

### Changed

- The bundled MPC Video Renderer is updated to our build of 0.11.0.2625,
  based on clsid2/MPCVideoRenderer at `d6674bb`, with both Dolby Vision
  colour control patches retained (2026-10-26).

## [kelpie-2.8.4-1] - 2026-10-19

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`a19e22c0a` (2026-10-18).

### Changed

- The repository is renamed to `rami-bakhit/mpc-kelpie`. Update checks
  and the download and website links use the new address (2026-10-15).
- The bundled MPC Video Renderer is updated to our build of 0.10.9.2605,
  based on clsid2/MPCVideoRenderer at `e55dd16`, with both Dolby Vision
  colour control patches retained (2026-10-19).

### Fixed

- Custom controls in dark Windows file dialogs use the correct colours
  with the MPC-Kelpie theme in both light and dark mode (2026-10-16).

## [kelpie-2.8.2-2] - 2026-10-06

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`ff9ba1de9` (2026-10-06).

### Added

- MPC-Kelpie theme style for the modern theme, with dark and light colours,
  a fixed turquoise accent colour and its own toolbar icons. On Windows 11 the
  title bars and borders of the player's windows use the same colours
  (2026-10-06).

### Changed

- MPC-Kelpie is the default theme style (2026-10-06).
- The modern theme uses dark mode by default instead of following the Windows
  setting (2026-10-06).

## [kelpie-2.8.2-1] - 2026-10-05

Based on [clsid2/mpc-hc](https://github.com/clsid2/mpc-hc) `develop` at
`ce093e362` (2026-10-04).

### Added

- Color Controls toolbar button with its own icon (2026-08-16).
- `MouseDragPanVideo` option to pan the video vertically with the left mouse
  button in fullscreen (2026-08-24).
- `MouseDragSubtitles` option to move the subtitles vertically with the left
  mouse button in fullscreen (2026-08-25).
- `RememberFileViewSettings` option to remember the vertical image position,
  subtitle position and subtitle size for each file (2026-08-25).
- `RememberFileColorSettings` option to remember brightness, contrast, hue and
  saturation for each file. The Color Controls dialog is updated when another
  file is opened (2026-08-28).
- `InheritSettingsFromFolder` option: a file without saved settings starts
  with the settings of the most recently played file from the same folder
  (2026-08-28).
- "Load Subtitles..." and "Download Subtitles..." in the menu of the subtitles
  toolbar button (2026-09-24).
- `KeepSubtitlePosAndSize` option to keep the subtitle position and size when
  other subtitles are selected, loaded or downloaded for the same file
  (2026-09-24).
- The Options dialog opens at the position where it was last closed
  (2026-09-24).

New options are located in Options > Advanced and are disabled by default.

### Changed

- The program icon is replaced with the MPC-Kelpie icon (2026-10-02).
- The MPC-Kelpie logo is the default logo shown when no file is open. The
  upstream logos remain available in Options > Player > Logo. Without a
  remembered window size, the player starts with a 960x540 video area, the
  size of the logo (2026-10-02).
- The window title shows "MPC-Kelpie" instead of "Media Player Classic Home
  Cinema" when no file is open (2026-10-02).
- The executable is renamed to `mpc-kelpie64.exe`, or `mpc-kelpie.exe` for
  32-bit builds (2026-10-02).
- MPC-Kelpie uses its own settings registry key, AppData folder, window class
  and file association names, so it no longer shares them with MPC-HC.
  Settings are not imported from MPC-HC (2026-10-03).
- The About dialog, the file properties and the player's messages show the
  name MPC-Kelpie, and the About dialog links to this repository and notes
  that MPC-Kelpie is a modified version of MPC-HC (2026-10-03).
- The update check looks for new MPC-Kelpie releases in this repository
  instead of MPC-HC releases and runs every 30 days by default instead of
  every 7 days (2026-10-03).
- The remaining program texts, including the translations, the language
  files, the internal filter names, the web interface and the suggested
  names of exported settings files, use the name MPC-Kelpie, and the file
  properties show MPC-Kelpie as the publisher (2026-10-03).
- The file type icons that File Explorer shows for files associated with
  MPC-Kelpie are replaced with MPC-Kelpie icons (2026-10-04).
- The installer installs MPC-Kelpie under its own name and folder, next to
  MPC-HC if it is installed, and the uninstaller removes the file
  associations and leaves the settings of MPC-HC and MPC Video Renderer
  untouched (2026-10-05).
- The installer has a dark MPC-Kelpie design and shows a welcome page
  (2026-10-05).
- The release packages include MPC Video Renderer built from
  [rami-bakhit/MPCVideoRenderer](https://github.com/rami-bakhit/MPCVideoRenderer),
  which also applies hue and saturation to Dolby Vision video (2026-09-26).

[kelpie-2.8.7-3]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.7-2...kelpie-2.8.7-3
[kelpie-2.8.7-2]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.7-1...kelpie-2.8.7-2
[kelpie-2.8.7-1]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.4-2...kelpie-2.8.7-1
[kelpie-2.8.4-2]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.4-1...kelpie-2.8.4-2
[kelpie-2.8.4-1]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.2-2...kelpie-2.8.4-1
[kelpie-2.8.2-2]: https://github.com/rami-bakhit/mpc-kelpie/compare/kelpie-2.8.2-1...kelpie-2.8.2-2
[kelpie-2.8.2-1]: https://github.com/rami-bakhit/mpc-kelpie/releases/tag/kelpie-2.8.2-1
