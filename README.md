# RibbonBar

A native, customizable Touch Bar for MacBook Pro. Start with a sparse row, open the grid for tools, and tap the sliders icon for Studio.

![Liquid Glass sample](gallery/29.png)
![Northern Lights sample](gallery/30.png)
![Tiny City sample](gallery/34.png)

These previews use synthetic values. The physical bar can show different icons, spacing, device levels and colors.

## What's in this build

- 78 selectable layouts and 48 tool pages with customizable widths, colors, ordering, pins and motion.
- Media, volume, display brightness, focus timers, a stopwatch, system readings and app shortcuts.
- Local task lists, flashcards, Git summaries, Persian text tools and JSON conversion.
- Optional startup at login, recovery after abnormal exits and a reconnect action after wake.
- [Feature tracker](coverage.csv) with 1,000 original proposals and 100 additional ideas. The catalog is a roadmap. Built means code exists, Shortcut means the host app handles a keyboard command, Partial means a smaller version exists, and Planned means unimplemented.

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

For automatic login startup, use `bash install.sh --login` instead of the last command. Python 3 is needed for tests and the optional login installer. The app goes in `~/Applications`. Studio resources and user settings live under `~/Library/Application Support/RibbonBar`. Installation stops if an existing copy is present.

## Daily use

Choose **Customize RibbonBar** in the menu bar and select **Use design**. Choose **Customize** to edit the controls and **Apply to Touch Bar** to save. Switch back through **Show Apple Touch Bar** or quit. The app leaves the Apple system services installed.

Keyboard actions may require Accessibility permission and matching keyboard layouts. Check the destination app and shortcut before use. Audio and display sliders depend on device support. Unsupported devices may show a settings shortcut. Some pages assume specific apps are installed.

Text converters replace clipboard text. The manual Keep clip button stores one clip in memory until cleared or quit. Import study cards from copied lines of `question|answer`. Git actions read the folder you choose. Tasks, custom snippets and recovery events are stored locally in plain text. Avoid storing sensitive data in controls. The app does not collect usage analytics or send snippets to an AI service.

## Recovery and removal

If the display is blank, try **Reconnect Touch Bar**. The app watches service processes and attempts to reconnect after wake. It cannot verify the physical panel or repair a missing device. Login recovery uses the current user's LaunchAgent. A normal quit should remain in effect until a new login.

To disable login startup after installing with `--login`, run

```sh
launchctl bootout "gui/$(id -u)/local.ribbonbar.RibbonBar"
```

Move `~/Library/LaunchAgents/local.ribbonbar.RibbonBar.plist` to Trash. Quit RibbonBar and move its app to Trash. Keep the Application Support folder if you want to retain settings and tasks.

## Development

The Objective-C entry point is `main.m`. Rendering and actions live in `engine.h`, drawing modules and utility modules. Studio is a local WebKit view. The included sample renderer reads only default.json and uses fixed values. It can regenerate the illustrative gallery without capturing your screen.

```sh
clang -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit samples.m -o build/samples
build/samples
```

Automated checks cover data integrity and selected transformations. Physical gestures, third-party application shortcuts and hardware recovery require separate verification.
