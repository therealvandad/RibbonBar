# RibbonBar 4.2

A customizable Touch Bar for MacBook Pro. Keep Home steady and let up to two controls adapt to the task at hand.

![Home with media controls and the two AI shortcuts](docs/home-42.png)

**[Download the 4.2.0 installer](https://github.com/therealvandad/RibbonBar/releases/download/v4.2.0/RibbonBar-4.2.0.dmg)** · [Release notes and checksum](https://github.com/therealvandad/RibbonBar/releases/tag/v4.2.0) · [All 20 automations](AUTOMATION.md) · [Feature guide](IDEAS.md)

Requires macOS 13 or later and a physical Touch Bar. This build is ad-hoc signed and has no Apple notarization. macOS may block it. [Build from source](#build-from-source) if needed. The optional on-device model requires Apple silicon, macOS 26 or newer and Apple Intelligence.

## What’s new

Tap **AI tools** in a supported desktop AI app or choose **Automations → AI toolbar** in the menu bar. Copy a prompt template, ask a question or bring selected text into a review window. Choose a tone or target language and check the text before tapping **Run locally**. RibbonBar never submits a chat to another app.

![AI toolbar with local prompts and review tasks](docs/ai-toolbar.png)

Seek in Music or Spotify and see the remaining time. The scrubber moves below the label so the time stays readable.

![Draggable playback timeline](docs/media-seek.png)

Select multiple Finder items to preview numbered names. The preview leaves the files untouched.

![Sample Finder name preview](docs/name-preview.png)

The privacy shield hides Touch Bar previews when macOS reports a mirrored display. For other sharing sessions, enable **Automations → Privacy shield** yourself.

![Privacy shield with simple volume controls](docs/privacy-shield.png)

These previews use the native renderer with sample data. See the [automation guide](AUTOMATION.md) for all triggers, including focus breaks, presentation mode, larger labels and tap-only typing corrections.

## Permissions

Open the divided rectangle in the menu bar and choose **Permissions…**. Select individual features or **Set Up All** to review access in sequence. Approve each macOS prompt yourself. Setup can open installed music apps in the background. **Stop Setup** ends the sequence. **Recheck** updates the status after you change System Settings.

| Access | What it enables |
|---|---|
| Accessibility | Focused fields, tap-only word corrections, shortcuts, window placement and selected-text review |
| Automation | Finder selections, Music and Spotify controls, separately for each app |
| Microphone | The input meter when you open it |
| Screen Recording | Screenshots initiated from Capture |
| Clipboard | Optional copied-link checks and clipboard tools. macOS can prompt when you use them. |

Use **Customize RibbonBar → Behavior → Typing → Other apps** to opt into cross-app suggestions. Link checks are also optional under **Behavior → Automation**. No Full Disk Access is required.

## Recovery and motion

Open **Behavior → Automation** to tune idle slider collapse, recovery after interrupted touches or a lost Touch Bar attachment, reduced motion in Low Power Mode and stable suggestion positions. Automatic recovery observes macOS state and cannot diagnose a failed panel. Applying a changed Studio layout backs up the previous settings in the app support folder. If the saved file cannot be decoded or fails the initial layout checks, RibbonBar tries the previous settings and leaves the failed file intact.

## Appearance and typing

The Appearance panel adds vector icons, finer meters, neutral labels and staggered Ripple transitions. Behavior can prioritize task-specific actions and remember repeated choices by app and field type until quit. Turn off learning to clear counts.

Typing suggestions are tap-only. In Editor, tap a suggestion to replace the current word, then Undo to restore it. For other apps, enable **Behavior → Typing → Other apps** and grant Accessibility. This requires adaptive controls on a Home layout with up to seven assigned controls. Supported text controls must expose their caret and allow range replacement. RibbonBar requests up to 48 UTF-16 units before the caret and checks one character after it. Recognized secure fields, selected text and excluded apps are skipped. Disable this option or exclude apps for sensitive work. The fragment is used for local spelling and completion, separately from model ranking. Language coverage depends on installed dictionaries. Built-in next-word pairs are limited to common English and Persian phrases.

## Full-width canvas

![RibbonBar 4 transition from Home to Focus and back](docs/canvas.gif)

This preview uses the native renderer with simulated taps and sample readings.

RibbonBar starts with borderless controls on compact pages and tool rows. Turn off **Borderless controls** to restore tinted backgrounds. Tune **Press movement** and **Meter width** in Appearance. Touch animations keep the hit targets stationary.

Open **Customize RibbonBar → Appearance**. Try Lagoon, Dusk or Ice, or choose individual colors. Change the meter shape, icon size, AI labels and widths, touch light, tool row tint, typography and corners. Choose Ripple, Slide, Fade or None under Motion. Reduce Motion also suppresses the canvas touch waves. **Key → Ink color** overrides the default foreground on an individual key. **Reset canvas** restores canvas defaults. Turn off **Use the full-width canvas** to return to the previous renderer.

The canvas paints Home, page controls, expanded rails and tool rows. Existing AppKit controls handle input and accessibility. macOS still owns the display services and system screens. Some controls, gesture overlays, picture content and hardware-defined areas retain fixed styling.

## Adaptive controls

On compact and gallery layouts with up to seven assigned Home controls, one or two suggestions appear beside Play or near the center. Local rules and the on-device model choose suggestions. Switching apps keeps the rest of Home in place. Tap to run an action. Pause suggestions from the menu bar or configure **Behavior → Context across apps** to change the delay, hide actions or exclude apps by bundle ID.

The bar skips suggestions matching a Home label and keeps an unchanged pair in the same positions. After a tap, most suggestions rest for 45 seconds in that app. Media and Zoom In allow immediate repeats. Set the delay to zero in Behavior to disable it. The recent-action list lives in memory and clears on quit.

RibbonBar checks the foreground app identifier. Choose **Enable detailed app context…** in the menu bar to grant Accessibility for focused control types, selection presence and shortcuts. Some apps expose limited information or use different shortcuts. Detected secure fields suppress suggestions. Optional clipboard timing uses a change counter. The separate link cleanup option uses local link detection. On macOS 15.4 or newer it waits for a tap before reading text unless clipboard access is set to Always Allow. Tap **Copy Clean Link** to replace the copied link. Ranking excludes document text, URLs, window titles, clipboard contents and screen images.

## Start here

- **Tap the grid slot** to open pages. **Hold and slide** to pick a tool. On a supported app, the grid can change to a related icon in the same position. Use **Smart tools** from the menu bar for a list.
- **Ask on this Mac** opens the local assistant. Enter a question, or try Editor → AI to review a selection before submitting it. Review answers before using them.
- **Customize RibbonBar → Behavior** controls tool order, app suggestions, one-use actions, prompt instructions, touch timing and per-tool preferences. Drag a tool to change order. Click to hide or restore it.
- **Customize last workspace row** edits visibility, relative widths and tints by position for Editor, Canvas, Slides, Video and AI. Styles are shared between rows with the same tool and slot count. All-hidden rows fall back to their defaults. System permission prompts, some native layouts and safety controls stay fixed.
- **Appearance** controls shared styles and motion. In the compact layout, try sliding the volume meter, dragging an arrow on a long page or holding Command on a shortcut page.

## Where the tools work

Editor, Browse, Canvas, Slides and Video are built into RibbonBar. Bring a draft, an HTTPS address, a local movie or a set of slide images. These workspaces are separate from existing browser tabs and editing histories. Use **Automations → Presentation controls** to send slide navigation shortcuts to a foreground app. Save drafts and images explicitly before quitting. Private tabs use a separate temporary data store.

Windows and Words need Accessibility. Finder and the Music/Spotify mixer can ask for Automation. Capture can require Screen Recording. Mic measures levels without saving audio. Review microphone access in Permissions or when opening the meter. Talk sends a held Space to a focused Zoom meeting and depends on Zoom's push-to-talk option. Check Zoom's actual mute indicator. No system protections are disabled.

The AI helper requires native Apple silicon execution, macOS 26 or newer, Apple Intelligence enabled and an available on-device model. It has no cloud fallback, external API key or remote inference. Ask uses submitted text and the selected instruction. Adaptive ranking uses the context described above and a fixed list of allowed actions. The assistant does not execute its answers. You can turn it off in Behavior.


![Liquid Glass sample](gallery/29.png)
![Northern Lights sample](gallery/30.png)
![Tiny City sample](gallery/34.png)

These previews use synthetic values. The physical bar can show different icons, spacing, device levels and colors.

## Install

For a source build, run `bash package.sh`. The disk image is written to `build/RibbonBar-4.2.0.dmg`.

Open the disk image and launch **Install RibbonBar**. Check the version, choose whether to start at login and click **Install** or **Update**. The installer verifies the bundled app before replacing the current copy. It can ask a running copy to quit.

Save drafts and Studio edits before upgrading. Back up `~/Library/Application Support/RibbonBar` if you want to keep a copy of your current settings. The app migrates compatible layouts on first launch. Removed controls and their preferences are discarded. The installer needs neither administrator privileges nor Xcode.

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

The Objective-C entry point is `main.m`. The renderer is in `canvas.h` with integration and actions in `engine.h`. Context selection is in `context.h` and `live.h`. Studio is a local WebKit view. The included sample renderer reads only default.json and uses fixed values. It can regenerate the illustrative gallery without capturing your screen.

```sh
clang -framework Quartz -framework ImageIO -framework UniformTypeIdentifiers -framework Carbon -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit samples.m -o build/samples
build/samples
```

Run `bash package.sh` in a graphical Mac session to build both architectures, run tests and produce a DMG. Automated checks cover core layouts, navigation, settings migration, selected text transformations, WebKit Studio and workspace interactions, and installer behavior in a temporary directory. These tests do not certify every gesture, third-party application, permission state or hardware configuration.
