# RibbonBar

A native, customizable Touch Bar for MacBook Pro. Start with a sparse row, open the grid for tools, and tap the sliders icon for Studio.

![Liquid Glass sample](gallery/29.png)
![Northern Lights sample](gallery/30.png)
![Tiny City sample](gallery/34.png)

These previews use synthetic values. The physical bar can show different icons, spacing, device levels and colors.

## Install

[Download RibbonBar 2.0.0 for Mac](https://github.com/therealvandad/RibbonBar/releases/download/v2.0.0/RibbonBar-2.0.0.dmg) · [Release notes and checksum](https://github.com/therealvandad/RibbonBar/releases/tag/v2.0.0)

Open the disk image. Double-click **Try RibbonBar.html** for an offline simulator, or launch **Install RibbonBar**, and choose **Install**. Start at login is optional. When upgrading, first quit RibbonBar from its menu. Existing settings stay in place. The installer needs neither administrator privileges nor Xcode.

This universal binary targets macOS 13 or later on Apple silicon and Intel Macs with a physical Touch Bar. Only Apple silicon on macOS 27 was tested. The build is ad-hoc signed and **not notarized**. macOS may block it. You can build locally using the instructions below.

## What's in this build

- 78 selectable layouts and 57 default tool pages with customizable widths, colors, ordering, pins and motion.
- Media, volume, display brightness, focus timers, a stopwatch, system readings and app shortcuts.
- Local task lists, flashcards, Git summaries, Persian text tools and JSON conversion.
- Optional startup at login, recovery after abnormal exits and a reconnect action after wake.
- [Guide to all 100 features](IDEAS.md), grouped by use case. Search the instructions in Studio and save favorites.
- Nine optional shortcut profiles. Fresh installs use built-in Mac apps. In Studio, choose **Customize → Profiles** to add a supported app, or **+ Custom → Choose an app on this Mac** to add your own launcher.

Some designs are illustrative. Predictive Dock uses a recent-app list. Dynamic Island and Adaptive Music use decorative graphics. Pinch Control takes a single-finger drag. Weather World opens Weather. Apple Shortcuts bindings require an existing shortcut.

## Build from source

Use a Mac with a physical Touch Bar and a recent Xcode toolchain. This experimental build was developed on Apple silicon with the macOS 27 SDK. It uses private AppKit and display APIs that can change across macOS releases. It is locally ad-hoc signed. No administrator access is required by the installer.

```sh
git clone https://github.com/therealvandad/RibbonBar.git
cd RibbonBar
bash build.sh
bash test.sh
bash install.sh
```

For automatic login startup, use `bash install.sh --login` instead of the last command. Python 3 is needed for tests and the optional login installer. The app goes in `~/Applications`. Studio resources are bundled in the app. User settings live under `~/Library/Application Support/RibbonBar`. Installation stops if an existing copy is present.

## Daily use

Choose **Customize RibbonBar** in the menu bar and select **Use design**. Choose **Customize** to edit the controls and **Apply to Touch Bar** to save. **Setup & Tools** opens the guide and settings. The native Touch Bar services drive the hardware. RibbonBar covers their interface while active and checks for lost visibility. macOS can take priority for secure prompts, login or sleep. Quit to return to the stock interface. There is no switch back to the Apple layout on the strip.

### Version 2 highlights

- A guided setup, accessibility preferences, per-button holds, gesture lessons and a keyboard mirror.
- Physical-width calibration, reserved gaps, pinned keys, a drawer and three saved layout backups.
- Device presets, multiple countdowns, two-zone comparison and optional Calendar access.
- File selection and review, local media playback, loops, video chapters, palette sampling and contrast testing.
- Local schedules, limited action sequences, privacy settings and compatible layout sharing.

Find the new tools by tapping the grid, or by selecting the desired page in Studio and applying it. Existing settings are merged with new defaults at launch. New pages are added without replacing a customized Home row.

**Limitations.** The app cannot guarantee display recovery after a hardware failure. Direct touch gestures and external device controls need compatible hardware. Calendar events must expose an HTTPS URL for Join. The display picker moves Studio, and system playback uses media keys. The video timeline and bookmarks operate on locally opened files. The app does not monitor screen contents to detect sharing. Document titles are omitted by design. Leave task masking enabled when sharing. Verify each file operation before committing it. A failure during a batch stops subsequent operations, with earlier changes retained.

Keyboard actions may require Accessibility permission and matching keyboard layouts. Check the destination app and shortcut before use. Audio and display sliders depend on device support. Unsupported devices may show a settings shortcut. Some pages assume specific apps are installed.

Text converters replace clipboard text. The manual Keep clip button stores one clip in memory until expiry, clearing or quit. Import study cards from copied lines of `question|answer`. Git actions read the folder you choose. Tasks, custom snippets and recovery events are stored locally in plain text. Avoid storing sensitive data in controls. Saved player positions use local file paths. Folder favorites, audio preferences and selected colors persist locally. Calendar reads are opt-in. The app does not collect usage analytics or send snippets to an AI service.

## Recovery and removal

If the display is blank, try **Reconnect Touch Bar**. The app watches service processes and attempts to reconnect after wake. It cannot verify the physical panel or repair a missing device. Login recovery uses the current user's LaunchAgent. A normal quit should remain in effect until a new login.

To disable login startup after opting in, run

```sh
launchctl bootout "gui/$(id -u)/local.ribbonbar.RibbonBar"
```

Move `~/Library/LaunchAgents/local.ribbonbar.RibbonBar.plist` to Trash. Quit RibbonBar and move its app to Trash. Keep the Application Support folder if you want to retain settings and tasks.

## Development

The Objective-C entry point is `main.m`. Rendering and actions live in `engine.h`, drawing modules and utility modules. Studio is a local WebKit view. The included sample renderer reads only default.json and uses fixed values. It can regenerate the illustrative gallery without capturing your screen.

```sh
clang -framework CoreMedia -framework Carbon -framework EventKit -framework AVKit -framework UniformTypeIdentifiers -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit samples.m -o build/samples
build/samples
```

Run `bash package.sh` in a graphical Mac session to build both architectures, run tests and produce a DMG. Automated checks cover data integrity, selected transformations, WebKit Studio interactions and installer behavior in a temporary directory. Tests also construct each page and design, check gap boundaries, exercise simulated slider input and run Studio panels in WebKit. Physical gestures, media behavior, actual sleep and wake, Calendar access and third-party integrations require separate verification.
