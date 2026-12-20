# RibbonBar 4.2 automations

Use **Customize RibbonBar → Behavior** to choose triggers. **Automations** in the menu bar opens the tools directly. Compact Home and gallery presets support one or two suggestion slots when Home has up to seven assigned controls. To keep your current layout, leave automatic page switching off. Context actions need adaptive controls and AI enabled. Some suggestions take priority over others, including typing, selected text and a presentation.

## Two ways to use AI

- **AI tools** opens a Touch Bar row with Ask locally, Copy prompt, Rewrite, Summarize, Translate and Explain. RibbonBar recognizes desktop bundle IDs for ChatGPT, Claude, Codex, Gemini, Perplexity and Copilot. Set additional IDs under **Behavior → AI apps**. It does not inspect browser tabs. **Copy prompt** copies a template you choose. Paste or send it yourself.
- **Ask locally** opens an editable review. Enter text, or use one of the four selection actions in a supported app. Choose a tone, customize instructions or set a target language. **Run locally** sends your reviewed input to the on-device model. Use **Copy answer** to take the result elsewhere. The review accepts up to 4,300 UTF-16 units of source text. Built-in generation requires Apple silicon, macOS 26 or newer and an available Apple Intelligence model.

The optional action ranker receives the app ID, activity category, allowed control names and an optional recent-copy flag. Clipboard text, selected text and word suggestions stay out of ranking. RibbonBar uses local rules while the ranker is unavailable.

## When the bar changes

| # | Trigger | What happens |
|---|---|---|
| 1 | Two interrupted launches with the same layout | The next launch uses a minimal layout. **Recovery mode → Restore layout** offers the last saved copy or defaults and preserves the failed layout. A normal launch clears the startup marker after 15 seconds. |
| 2 | Reconnect keeps failing | After three failed checks the menu explains the problem and pauses retries. Use **Reconnect Touch Bar** to try again. |
| 3 | Startup or a Mac or OS change | RibbonBar checks its display interface, brightness, output volume, Accessibility and helper support. Click the compatibility item to check again. Model availability is checked when used. |
| 4 | An app rejects two text edits | Typing pauses in that app. Use **Suggestions for this app → Restore suggestions and retry typing** to reset it. |
| 5 | Rapid app switching | Ranking waits for the current app and context to settle. Set the delay in Behavior. |
| 6 | A weak second choice | Local rules can leave one suggestion slot empty. Enable **Keep suggestion positions steady** to preserve its space. |
| 7 | Dismissing an ordinary suggestion | In **Suggestions for this app**, dismiss once for 30 seconds. Dismiss again to hide it in that app until quit or reset. |
| 8 | Keyboard language changes | Typing uses a matching installed spelling dictionary when available. |
| 9 | A recognized editor or terminal is active | Code navigation favors Find and Next tab with Accessibility. Recognized terminals always skip prose correction. |
| 10 | Tapping a word correction | Undo is available for up to eight seconds while the app, field, caret, text length and replacement still match. |
| 11 | Selecting text | The bar offers Copy and Find, or AI tools and Copy in a supported AI app. It checks for a selection without reading its contents. The AI review reads its content only when you choose a selection action. |
| 12 | Copying an eligible web link | Tap **Check link** or **Clean link** to preview the host and tracking keys. **Copy Clean Link** updates the clipboard only if it still contains the previewed item. |
| 13 | Selecting multiple Finder items | Preview numbered alternatives such as `Item 001.png` for the first 100 items. The preview leaves files untouched. |
| 14 | Music or Spotify is playing in the foreground | Tap the remaining time to open a seek slider. First choose **Connect Music or Spotify** with the player active. |
| 15 | The default audio output changes | The bar offers the output name and volume for eight seconds. Bluetooth and wired headphones qualify when they become the active output. Playback continues normally. |
| 16 | macOS reports a mirrored display | Privacy shield hides Touch Bar previews and shows volume or slide controls. Use the manual shield for meeting apps or recording sessions that do not mirror the display. It covers the Touch Bar only. |
| 17 | A supported presentation app is full screen | Keynote, PowerPoint and LibreOffice can show arrows and elapsed time. Full screen is a hint. Toggle **Presentation controls** manually for other apps or to stop the timer. |
| 18 | A focus timer enters its final minute | A countdown and five-minute extension appear. At the end, a five-minute break is offered for 40 seconds. |
| 19 | macOS reports larger text or increased contrast | Canvas labels get brighter and larger. Subpages show up to five items. **High contrast and larger labels** also works manually. |
| 20 | Three possible misses within 30 seconds of each other | Gap touches and canceled taps on narrow controls can trigger a wider layout offer. Tap to accept or dismiss. **Wider targets** toggles the setting manually. |

## Permissions and privacy

Open **RibbonBar → Permissions…** to review one feature or choose **Set Up All** for a guided sequence. Allow Accessibility in System Settings to continue. Setup may open installed Music or Spotify apps to ask for Automation. You can stop at any point and use **Recheck** after a manual change.

- **Enable detailed app context…** requests Accessibility for supported focused fields, selections, typing and app shortcuts. Turn on **Typing → Other apps** to get tap-only corrections. Recognized protected fields and excluded apps are skipped. Some apps expose limited information or reject replacements.
- **Automation** permission for Finder, Music and Spotify is per app. Use the matching menu command to connect each app when needed.
- **Check new clipboard links locally** is off on fresh installs. When enabled, it skips items marked concealed, transient or auto-generated. On macOS 15.4 or newer it uses system URL detection first. With Always Allow, it reads a matching item locally to offer cleanup. Otherwise, tap **Check link** to inspect a possible URL. On older versions the local check reads eligible text directly. Only a single HTTP or HTTPS link is eligible for cleanup. It never visits the URL. Use **Check copied link** for a one-time check. Optional clipboard timing is a separate setting.
- **Privacy shield** is also available manually. Use it before sharing confidential material. Automatic mirroring detection cannot identify every screen-sharing session.

## Existing safeguards

An expanded slider closes after six idle seconds by default, once released and past the Undo window. Set the delay to zero to leave it open. RibbonBar clears stale gestures, reduces motion in Low Power Mode and resets typing context on sleep. Applying a changed Studio layout backs up the previous settings in `~/Library/Application Support/RibbonBar/settings.previous.json`.

RibbonBar relies on the macOS Touch Bar services. Reconnection checks their status and the software attachment. Those checks cannot verify physical light output or touch sensitivity.
