# RibbonBar

A customizable Touch Bar for MacBook Pro. Keep Home steady and bring up tools when you need them.

[Download RibbonBar 3.0.0](https://github.com/therealvandad/RibbonBar/releases/download/v3.0.0/RibbonBar-3.0.0.dmg) · [Guide to all 100 features](IDEAS.md) · [Release and checksum](https://github.com/therealvandad/RibbonBar/releases/tag/v3.0.0)

## Start here

- **Tap the grid slot** to open pages. **Hold and slide** to pick a tool. On a supported app, the grid can change to a related icon in the same position. Use **Smart tools** from the menu bar for a list.
- **Ask on this Mac** opens the local assistant. Enter a question, or try Editor → AI to review a selection before submitting it. Review answers before using them.
- **Customize RibbonBar → Behavior** controls tool order, app suggestions, one-use actions, prompt instructions, touch timing and per-tool preferences. Drag a tool to change order. Click to hide or restore it.
- **Customize last workspace row** edits visibility, relative widths and tints by position for Editor, Canvas, Slides, Video and AI. Styles are shared between rows with the same tool and slot count. All-hidden rows fall back to their defaults. System permission prompts, some native layouts and safety controls stay fixed.
- **Appearance** controls shared styles and motion. In the compact layout, try sliding the volume meter, dragging an arrow on a long page or holding Command on a shortcut page.

## Where the tools work

Editor, Browse, Canvas, Slides and Video are built into RibbonBar. Bring a draft, an HTTPS address, a local movie or a set of slide images. These tools do not control existing Chrome or Safari tabs, third-party editing histories or PowerPoint decks. Save drafts and images explicitly before quitting. Private tabs use a separate temporary data store.

Windows and Words need Accessibility. Finder and the Music/Spotify mixer can ask for Automation. Capture can require Screen Recording. Mic requests microphone access only when opened and measures levels without saving audio. Talk sends a held Space to a focused Zoom meeting and depends on Zoom's push-to-talk option. Check Zoom's actual mute indicator. No system protections are disabled.

The AI helper requires native Apple silicon execution, macOS 26 or newer, Apple Intelligence enabled and an available on-device model. It has no cloud fallback, external API key or automatic access to other apps. Only submitted text and the selected instruction are passed to the model. The assistant does not execute its answers. You can turn it off in Behavior.


![Liquid Glass sample](gallery/29.png)
![Northern Lights sample](gallery/30.png)
![Tiny City sample](gallery/34.png)

These previews use synthetic values. The physical bar can show different icons, spacing, device levels and colors.

## Install

For a source build, run `bash package.sh`. The disk image is written to `build/RibbonBar-3.0.0.dmg`.

Open the disk image, launch **Install RibbonBar**, and choose **Install**. Start at login is optional. When upgrading, first quit RibbonBar from its menu. The app migrates compatible layouts on first launch. Removed controls and their preferences are discarded. Back up your settings before upgrading. The installer needs neither administrator privileges nor Xcode.

This universal binary targets macOS 13 or later on Apple silicon and Intel Macs with a physical Touch Bar. Only Apple silicon on macOS 27 was tested. The build is ad-hoc signed and **not notarized**. macOS may block it. You can build locally using the instructions below.

## What's in this build

- 78 selectable layouts and 39 default tool pages with customizable widths, colors, ordering and motion.
- Media, volume, display brightness, focus timers, a stopwatch, system readings and app shortcuts.
- Local task lists, flashcards, Git summaries, Persian text tools and JSON conversion.
- Optional startup at login, recovery after abnormal exits and a reconnect action after wake.
- Nine optional shortcut profiles. Fresh installs use built-in Mac apps. In Studio, choose **Customize → Profiles** to add a supported app, or **+ Custom → Choose an app on this Mac** to add your own launcher.

Some designs are illustrative. Predictive Dock uses a recent-app list. Dynamic Island and Adaptive Music use decorative graphics. Pinch Control takes a single-finger drag. Weather World opens Weather. Apple Shortcuts bindings require an existing shortcut.

## Build from source

Use a Mac with a physical Touch Bar and an Xcode toolchain with the Foundation Models framework and macOS 26 SDK or newer. This experimental build was developed on Apple silicon with the macOS 27 SDK. It uses private AppKit and display APIs that can change across macOS releases. It is locally ad-hoc signed. No administrator access is required by the installer.

```sh
git clone https://github.com/therealvandad/RibbonBar.git
cd RibbonBar
bash build.sh
bash test.sh
bash install.sh
```

For automatic login startup, use `bash install.sh --login` instead of the last command. Python 3 is needed for tests and the optional login installer. The app goes in `~/Applications`. Studio resources are bundled in the app. User settings live under `~/Library/Application Support/RibbonBar`. Installation stops if an existing copy is present.

## Daily use

Choose **Customize RibbonBar** in the menu bar to open the editor. The gallery is under **78 designs**. Choose **Customize** to edit the controls and **Apply to Touch Bar** to save. Use **⌘K** in Studio to search pages and controls. Quit RibbonBar to return to macOS. The app leaves the Apple system services installed.

Keyboard actions may require Accessibility permission and matching keyboard layouts. Check the destination app and shortcut before use. Audio and display sliders depend on device support. Unsupported devices may show a settings shortcut. Some pages assume specific apps are installed.

Text converters replace clipboard text. The manual Keep clip button stores one clip in memory until cleared or quit. Import study cards from copied lines of `question|answer`. Git actions read the folder you choose. Tasks, custom snippets and recovery events are stored locally in plain text. Avoid storing sensitive data in controls. Browse loads the sites you request. The assistant runs locally. RibbonBar has no analytics service.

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
clang -framework UniformTypeIdentifiers -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit samples.m -o build/samples
build/samples
```

Run `bash package.sh` in a graphical Mac session to build both architectures, run tests and produce a DMG. Automated checks cover core layouts, navigation, settings migration, selected text transformations, WebKit Studio and workspace interactions, and installer behavior in a temporary directory. These tests do not certify every gesture, third-party application, permission state or hardware configuration.
