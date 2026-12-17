# RibbonBar 2.0 feature guide

Find pages with the grid button. Open **Setup & Tools** from the menu bar for settings. **Apply** saves changes locally. These notes describe the intended behavior and limitations. Hardware and application support vary.

## Getting started

**1. Let people try a sample strip before installation**

Open Try RibbonBar.html in the disk image. The simulated controls stay inside your browser.

**2. Test each part of the strip with a guided tap exercise**

Start → Test strip. Tap the seven numbered zones in order.

**3. Show which features work without permissions**

Tools → Privacy lists the data and permission requirements of each integration.

**4. Recommend layouts by preferred hand and reach**

Tools → Start selects a side, preferred target size and task.

**5. Offer a three-button starter layout**

Use Standard on the Start questionnaire or tap Starter. The three main controls sit between navigation keys.

**6. Teach one gesture at a time with a replay button**

Tools → Start includes replayable drag, reset and hold lessons.

**7. Let people practice shortcuts in a harmless sandbox**

Use the shortcut sandbox in Start. Reserved macOS shortcuts can still be handled by the system.

**8. Suggest a layout from a short questionnaire**

Use recommendation creates an editable Home row from the three answers. Apply to keep it.

**9. Explain unfamiliar icons on the Mac display**

Hover over a key in Studio or open Layout to read the control map.

**10. Offer a printable map of the current controls**

Tools → Layout → Print map prints the selected page.

## Layouts

**11. Keep two controls fixed while the center changes**

Key → Pin keeps up to two controls at the start of the row. The positions mirror in reverse mode.

**12. Snap controls to a grid based on finger width**

Layout → Finger grid snaps boundaries to the chosen interval when room permits.

**13. Reserve a blank zone above frequently mistyped keys**

Layout → Blank zone sets a permanent untouchable width and position.

**14. Show which buttons will overflow before applying changes**

The Controls pane and Layout list overflow keys by name.

**15. Compare two designs with a temporary A/B switch**

Pick two designs in Layout and switch between their previews without applying either.

**16. Link the same control across multiple pages**

Add the same library key to several pages. Its label, width, symbol and color are shared.

**17. Collapse infrequently used tools into a drawer**

Select a rarely used control and choose Move selected to drawer. Open Drawer from the grid.

**18. Save independent left-handed and right-handed arrangements**

Use Save Left and Save Right on independent arrangements. Load either onto the selected page.

**19. Preview the layout at actual physical size**

Actual-width preview uses the display-reported size and manual calibration. Adjust it to your device.

**20. Restore one page without resetting the rest**

Choose Restore this page for any page from the default set.

## Touch and motion

**21. Slow a slider when the finger moves toward its edge**

Touch → Fine adjustment reduces movement when dragging near the top or bottom of a level rail.

**22. Return to the previous value by sliding off a control**

Slide off an audio or brightness control to restore the previous level if enabled.

**23. Make repeated taps move a slider in one-percent steps**

Turn on single percentage steps and tap on either side of the current level.

**24. Let a held icon reveal a temporary slider**

Hold a volume or brightness button in Sound to open Sliders for six seconds.

**25. Give volume and brightness different tactile sound cues**

Sound cues play different notes after light and volume adjustments.

**26. Turn a flick into a gently decelerating dial**

Enable Flick momentum to apply a short, limited deceleration to a level control.

**27. Use a double tap to restore a personal default**

Set personal defaults under Touch and enable Double tap.

**28. Show a fading trail indicating the last adjustment**

Enable adjustment trails. Reduce Motion suppresses decorative effects.

**29. Let a second finger temporarily lock a value**

Enable Second finger locks and place a second contact on the same slider. Direct touch support is required.

**30. Play an animation once when an action succeeds**

A successful save or text conversion triggers a check mark and one fade.

## Accessibility

**31. Offer an extra-large layout with four generous targets**

Use Access → Four large targets or Start → Large.

**32. Speak the control name before a second tap activates it**

Turn on spoken confirmation. Tap a button again within four seconds to activate.

**33. Allow separate hold durations for different actions**

Select a key, then choose its hold duration in Touch.

**34. Replace color-only feedback with distinctive shapes**

Outline keys, text labels, status symbols and selected markers supplement color.

**35. Offer a monochrome preview for checking contrast**

Access → Monochrome previews the strip without hue.

**36. Show an enlarged live mirror on the main display**

Open Mirror & Keyboard from the menu bar. The enlarged strip refreshes once per second.

**37. Suppress accidental repeat taps within a chosen interval**

Set the minimum interval between repeated button activations in Access.

**38. Let users skip damaged regions of the strip**

Position a blank zone over a damaged area in Layout. One contiguous zone is supported.

**39. Allow keyboard navigation of every control**

Use the mirror’s keyboard row. Tab navigates, Space activates and arrows adjust sliders. Some shortcuts need Accessibility.

**40. Replace all motion with static progress markers**

Use Reduce motion to disable decorative animations, transitions and trails while keeping progress visible.

## Everyday controls

**41. Remember a comfortable volume for each output device**

Devices → Save volume stores a level for the active output. Enable recall under Devices.

**42. Restore the exact previous volume after a quiet interval**

Quiet lowers volume temporarily. Restore now or let the timer return the same output to its previous level.

**43. Choose an audio output directly from the strip**

Devices → Output lists up to eight system audio outputs.

**44. Show when the selected microphone is unavailable**

Devices shows a microphone availability marker. Tap it for the default input name. No recording is made.

**45. Set separate brightness presets for home and travel**

Choose preset levels in Tools → Devices and apply Home light or Travel on the strip.

**46. Add a temporary reading light preset with timed return**

Read restores the old brightness after a configurable interval or on the next tap.

**47. Show the battery estimate as a range**

Estimate shows the macOS remaining-time estimate with a ±15 percent display margin. The margin is illustrative.

**48. Warn before a connected accessory runs out of power**

Enable accessory alerts for compatible HID devices reporting BatteryPercent. The check runs every ten minutes.

**49. Show when external power is connected but charging is paused**

Power shows external power status separately from charging. Idle also includes a fully charged battery.

**50. Offer a compact picker for connected displays**

Devices → Display moves Studio to a selected connected screen. It does not change the main display.

## Time and focus

**51. Start a timer by dragging across a minute scale**

On Schedule drag the 1–120 minute scale and tap Start.

**52. Show remaining time as a shrinking line under existing keys**

A shrinking progress indicator sits along the bottom of the main timer row.

**53. Let a timer finish silently during a call**

Time → Silent timers completely disables timer sounds. Call mode also checks active audio input and common foreground call apps.

**54. Offer a single tap to extend a break**

Tap +1 min during an active interval, including a break.

**55. Keep a queue of independent countdowns**

Set the scale and tap + Timer. Countdowns holds four independent clocks. Tap one to cancel.

**56. Compare two chosen time zones with a sliding clock**

Select two time zones in Time, then drag the Clocks rail to compare a full day.

**57. Show the next free interval on a private calendar**

Schedule → Calendar requests read access and finds a free gap across accessible calendars in the next day. All-day events are ignored.

**58. Turn a meeting countdown into a join button**

Read the calendar first. An event with an HTTPS URL field becomes a confirmed Join action five minutes before the event.

**59. Pin one task until it is complete**

Choose a task in Checklist and use Schedule → Pin task. The pin lasts until completion or app exit.

**60. Save a personal sequence of work and rest intervals**

Time → Work and rest minutes stores a sequence. Start it with Sequence and cancel with Reset.

## Writing and files

**61. Wrap selected text in language-appropriate quotation marks**

Selection → Quote uses system-locale punctuation in apps exposing an editable Accessibility selection.

**62. Show a word count without copying text to the clipboard**

Word count reads the focused Accessibility selection without modifying the clipboard.

**63. Preview pasted text with formatting removed**

Preview reads only the text representation of copied content.

**64. Choose a recent destination for a file move**

File tools → Select, then Move or Previous. Review paths before confirming.

**65. Show the total size of selected files**

Size totals the selected files in bytes, excluding folders.

**66. Preview batch file names before committing changes**

Rename previews numbered names and refuses existing destinations. The limit is 25 files per batch.

**67. Offer a temporary shelf for moving files between windows**

Shelf presents draggable file paths from a temporary selection.

**68. Switch between favorite folders with a short swipe**

Add folders with Favorite. Swipe the folder slider and tap Open.

**69. Insert dates using the system language and region**

Selection → Date inserts the local medium-format date into an editable selection.

**70. Display the active input language beside a typing shortcut**

Selection shows the input source and has a Next input key.

## Media and creativity

**71. Scrub a track with a zoomable timeline**

Open a local file in Playback. Zoom cycles through 1×, 2×, 4× and 8× around the playhead.

**72. Bookmark the current moment in a podcast**

Bookmark stores a position for each local audio file. Return seeks to the saved point.

**73. Loop a section between two draggable markers**

Start opens Markers. Set From and To with two rails, then tap Loop.

**74. Slow speech for language practice**

Speed cycles through half speed, three-quarter speed and normal speed for local media.

**75. Make playback controls follow the current audio source**

Transport controls target RibbonBar’s local player while active. System returns control to the macOS media session.

**76. Use recent album colors as an optional accent**

Accent samples embedded artwork from the loaded file. Palette remembers recent samples.

**77. Sample a color from the screen into a saved palette**

Create → Sample invokes the system color picker. Palette saves up to twelve swatches.

**78. Show contrast between two chosen colors**

Tools → Color shows the contrast ratio of two selected colors.

**79. Offer a pressure-free rhythm practice pad**

Create → Rhythm uses equal-strength note pads and tap tempo.

**80. Use a miniature storyboard to jump between video chapters**

Chapters opens a seekable storyboard. Videos with no chapter metadata use eight evenly spaced frames.

## Privacy and automation

**81. Hide document titles whenever screen sharing begins**

Document titles are kept off the strip at all times. Keep Privacy masking enabled for task and folder names during sharing.

**82. Show exactly which data an integration reads**

Tools → Privacy explains integration data use. Inspect custom Apple Shortcuts separately.

**83. Clear manually stored clips after a chosen interval**

Set a lifetime for the manually kept text clip. Zero retains it for the session.

**84. Exclude selected apps from recent activity**

Exclude apps using comma-separated names or bundle identifiers under Privacy.

**85. Require a hold before actions that send information**

Enable protected launches for URLs, Apple Shortcuts, Join and sequences. Add holds individually for custom keys.

**86. Preview every step of a multi-action shortcut**

Use Preview to review all steps in a RibbonBar sequence. External Apple Shortcuts remain opaque to RibbonBar.

**87. Provide one stop button for running automations**

Stop Automations cancels queued steps and suspends layout rules. It cannot undo completed actions or cancel work inside other apps.

**88. Switch layouts when a chosen display connects**

Choose a display name fragment and target page in Privacy. The page opens on a matching display change.

**89. Run scheduled layout changes entirely offline**

Enter time-to-page pairs in Privacy. The app must be running and awake at the scheduled minute.

**90. Export a layout with personal paths and text removed**

Share exports a restricted layout containing built-in control IDs, widths, colors and spacing. Custom bindings are excluded.

## Reliability and community

**91. Offer a safe mode that loads only essential controls**

Choose Safe Mode from the menu bar or start the executable with --safe. Applying a layout exits safe mode.

**92. Keep the last three working layouts for quick recovery**

Restore → Recent, Older or Oldest recovers earlier saved configurations. Each save rotates the previous three slots.

**93. Report the last successful reconnection time**

Status reports the last reconnect observed through macOS visibility, not a physical panel test.

**94. Explain what to do when macOS cannot detect the display**

Recovery and Status explain the difference between a missing device and a hidden layout.

**95. Show an energy budget for animated designs**

Use the redraw-rate budget under Recovery. It is a frame limit, not a power meter.

**96. Pause animations when the Mac is on low power**

Enable low-power motion suppression. The app consults macOS Low Power Mode.

**97. Preview compatibility before importing a community layout**

Paste shared JSON, check compatibility, and review the built-in keys before importing into Community.

**98. Let translators preview strings on real-width keys**

Use the calibrated preview in Layout to type alternate labels before saving them.

**99. Export a diagnostic report with a privacy review**

Report shows diagnostic text for review before opening a local save dialog.

**100. Let people share a single control without sharing their whole setup**

Export selected control in Share to copy just one supported key.
