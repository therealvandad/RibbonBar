# RibbonBar 3 guide

Tap the leftmost grid slot for pages. Hold it and slide until the tool name appears, then release. A colored icon in that same slot means a tool is suggested for the current app. Use **Smart tools** in the menu bar for a slower picker. The chevron dismisses temporary tools.

**Studio → Behavior** controls gestures, tool order, per-app suggestions, timing, prompts and device preferences. **Appearance** controls typography, motion and colors. Some features require the compact layout. App switching stays off by default.

The first 50 entries follow the original brief. Entries 51–100 are the second set. Each entry describes its scope in this build. A feature listed here may still require an app, a permission or a hardware test.

## Navigation and motion

1. **Keep your place.** Open a page from the grid and tap its title to return to the same group. The previous choice lights up briefly.
2. **Two-page switch.** Double-tap a tool page title to alternate between recently opened tool pages.
3. **One-use controls.** Slide past the named tools in the grid hold gesture to reach five configurable media or keyboard actions. Releasing runs one action on the current page. Full tools stay open until dismissed.
4. **Alphabet index.** Choose Index, slide to a letter and lift to jump to that group in All pages.
5. **Command layer.** Hold Command on shortcut pages to see key combinations.
6. **Connected transitions.** A control shared between pages keeps its position when its frame matches. New keys fade in.
7. **Page preview.** Drag from a paging arrow to reveal the adjacent group's labels. Pull back before lifting to cancel.
8. **Rolling counters.** Same-length numeric labels animate the changed digits.
9. **Continuous levels.** Drag a Home meter to adjust it relative to its starting value. Tap it for the full tick scale.
10. **Confirmed transport.** Video changes Play to Pause when its player reports playback. Generic media keys remain play/pause toggles.

## Windows and writing

Windows requires macOS Accessibility permission. Use normal, resizable windows. Minimized windows, full-screen spaces and windows with size restrictions can behave differently.

11. **Window map.** Choose Windows → Map to select from miniature window positions for the front app. The diagrams show geometry, without capturing screen contents.
12. **Split ratio.** Drag Split to tile the first two available windows on the main screen. Front-app windows come first.
13. **Desk memory.** Save then Restore the bounds of still-open windows during this session.
14. **Peek.** Hold to raise the second available window. Release to raise the original. Window order follows Accessibility enumeration, which can differ from visual stacking.
15. **App pairs.** Pair opens the two bundle IDs from Behavior and tiles their first available windows. Slow launches may require a retry.
16. **Word shuttle.** In an editable field use Words and slide to send Option-arrow steps. Hold Shift to select. Requires Accessibility.
17. **Named history.** Drag History in RibbonBar Editor to inspect up to 60 draft states. Lift to commit.
18. **Accent fan.** Hold a vowel, N or C inside Editor, then tap a variant.
19. **Line mover.** Place the caret and drag Move line to reorder that line in Editor.
20. **Find map.** Enter text in Editor and choose Map matches. Tap a dense group to zoom in and then pick a result.

## Web and files

Browse uses a separate, in-memory WebKit browser for HTTPS pages. Its controls operate on its own tabs. Finder integration may request Automation. You can also choose files through a picker.

21. **Tab dial.** Scrub the domain and available same-origin favicon. Lift to change tabs.
22. **Reopen shelf.** Closed keeps the last three normal tab URLs during this session. Private tabs stay out of it.
23. **Chapter ruler.** Page → Headings locates H1–H3 elements and marks the current section. Slide for a title and lift to jump.
24. **Reference return.** Page → Return restores the scroll position saved at a same-page anchor link or heading jump.
25. **Site sound.** Audio lists playing, unmuted top-level HTML media. Tap to mute. Page → Sound on restores sound. Embedded frames and Web Audio can be missed.
26. **Breadcrumbs.** Files → Parents opens an ancestor folder of the first selection.
27. **Quick Look filmstrip.** Files → Quick Look browses the selected files in a Quick Look view. Supported images get thumbnails and other formats show names.
28. **Capture shelf.** Screenshots taken through Capture briefly offer Copy, Annotate in Preview, Reveal and Copy path. Captures save to Desktop. Screen Recording permission may be needed.
29. **Screenshot frames.** Select 16∶9, square, portrait or 4∶3 for a pointer-centered crop on the primary display. Free uses the macOS picker.
30. **ZIP inspector.** Files → ZIP info reads an entry count and common top-level name without extraction. The listing limit is 2 MiB.

## Audio, creation and presenting

31. **Crossfade.** Mix uses Automation with Music and Spotify running. It adjusts both app volumes with a configurable ceiling.
32. **Input level.** Mic requests microphone access and meters the first input channel until stopped or timed out. It writes no recording.
33. **Frame jog.** Choose a local clip in Video and enter its frame rate. Jog uses time-based steps. Variable-rate and keyframe-dependent seeking can be approximate. Edits navigates marks.
34. **Brush ribbon.** Slide over stroke samples inside Canvas to pick the next brush size.
35. **Layer stack.** Canvas → Layers previews the selected layer. Tap its visibility dot to hide or show it.
36. **Slide glance.** Slides presents numerically sorted images. The strip previews the next image. Share only the full-screen slide area to keep presenter controls private.
37. **Presenter pace.** Time remaining or overrun uses rehearsed durations or a per-slide default.
38. **Push to talk.** Talk holds Space in a focused Zoom Meeting window. Use it while muted with Zoom's temporary unmute setting enabled. RibbonBar releases Space on touch-up, exit or timeout. It cannot verify the microphone's state. Check Zoom's indicator.
39. **Question queue.** Mark slides and use Q to revisit them in marking order.
40. **Pointer pad.** Slide horizontally over Pointer in Slides. Hide clears it. Set height in Behavior.

## Studio and everyday controls

41. **In-place placement.** Drag a library item onto a Studio strip position and confirm on the physical strip. Apply saves it.
42. **Independent copies.** Key → Independent copy creates separate styling and a label for that occurrence.
43. **Spacing handles.** Drag a strip key's edge in Studio to trade width with its neighbor. Make an independent copy first if the same key appears twice.
44. **Meaning search.** Key includes a small local symbol dictionary. Try “listen” or “organize”.
45. **Reusable styles.** Appearance → Use shared styles sets color, size and weight by role.
46. **Unavailable actions.** Tap a dimmed missing app or folder for an explanation. Device and permission errors appear when a tool checks them.
47. **Undo adjustment.** After moving a volume or brightness slider, use the temporary return arrow to restore its starting value.
48. **Cleaning lock.** Clean blocks touch until the configured timeout. The RibbonBar menu also has Unlock strip.
49. **Stable targets.** Active tool drags defer incoming replacement rows until release. Navigation gestures hold the current layout.
50. **Tap distance.** Key shows the estimated shortest route from Home through the built-in page graph. It excludes custom gestures and app state.

## Second set · windows, audio and files

51. **Left or right docking.** Windows → Arrange snaps the foremost available window to either half.
52. **Center without resizing.** Center preserves the current width and height.
53. **Fill available space.** Fill expands to the visible desktop area.
54. **Minimize in place.** Minimize sends the current window to the Dock.
55. **Swap the pair.** Swap pair reverses a two-window split.
56. **Move to the next display.** Cycle a window across connected screens.
57. **Restore the mix.** Restore recalls both app volumes from when Mix opened.
58. **Peak reset.** Clear peak starts a fresh measurement without stopping the mic meter.
59. **Mic cutoff.** Set an automatic end time for metering in Behavior.
60. **Copy selected paths.** Files copies one path per line.
61. **File glance.** Info shows the first file's extension, name and modification time.
62. **Reveal together.** Reveal asks Finder to select the chosen items.
63. **Natural sort.** Sort orders the Quick Look selection numerically so image 2 precedes image 10.
64. **Screenshot handoff.** Copy path passes the latest RibbonBar capture location to another app.
65. **Capture sizing.** Set the fraction of the display to use for fixed-ratio captures.

## Second set · editing

66. **Document outline.** Editor → Review → Outline scrubs Markdown headings.
67. **Link collection.** Links copies distinct HTTP and HTTPS strings from the draft.
68. **Repeated words.** Repeated selects the first adjacent repeated English word.
69. **Task conversion.** Checklist turns nonempty draft lines into Markdown tasks.
70. **Task progress.** Progress counts checked boxes in the draft.
71. **Whitespace cleanup.** Spaces trims trailing spaces and tabs.
72. **Paragraph cleanup.** Paragraphs reduces runs of empty lines.
73. **Sort a selection.** Text → Sort uses locale-aware comparison.
74. **Number lines.** Number prefixes each line with its position.
75. **Markdown wrapping.** Bold and Code add Markdown delimiters.
76. **Indentation.** Shift a selection in or out by one indentation level.
77. **Join wrapped text.** Join merges line breaks into spaces.
78. **Reverse order.** Reverse flips the selected lines.
79. **Distraction-free writing.** Focus hides the workspace header and footer. Show tools restores them.
80. **Save a draft.** Save text writes a UTF-8 file to a location you select.

## Second set · canvas, video, slides and AI

81. **Mirror drawing.** Mirror reflects new strokes across the vertical center.
82. **Straightedge.** Line connects the first and last points of each stroke.
83. **Eraser.** Erase affects the current layer only.
84. **Stroke undo.** Undo and Redo step through the active layer's marks.
85. **Layer cloning.** Clone makes an independent copy of the active layer.
86. **Layer order.** Raise and Lower move the current layer in the stack.
87. **Paper and opacity.** Change the background and transparency of new strokes.
88. **PNG export.** Save the composite visible canvas.
89. **Still extraction.** Video → Still saves the current decodable frame as a PNG.
90. **Cut list.** Tap the cut count to copy marked times in seconds.
91. **Playback speed.** Cycle between quarter, half, normal and double speed.
92. **Audience blackout.** Black hides the slide and pointer. Reveal brings back the slide.
93. **Isolated tabs.** Private creates a separate, nonpersistent web data store. Websites still receive requests.
94. **Reading zoom.** Page adjusts WebKit zoom and resets it to 100%.
95. **Per-app suggestions.** Assign a preferred tool to a bundle ID. This changes the grid shortcut without rearranging Home.
96. **Local drafting assistant.** Ask on this Mac runs the installed Apple language model on your submitted text.
97. **Custom prompt strip.** Behavior edits instructions for Shorten, Polish, Translate, Tasks and Explain. Leave an instruction blank to hide it.
98. **Selection handoff.** Editor → AI stages selected text or the draft for review. Choose a prompt to run it.
99. **Refine.** Move a previous answer into the input and run a different instruction.
100. **Append with review.** Editor → Append answer adds the last response as a separate, undoable edit. Save explicitly to keep it.
