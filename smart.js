let pendingDrop, dragLibrary
function proposeDrop(id, slot) {
  const token = String(Date.now())
  pendingDrop = { id, slot, page: p, token }
  $('message').textContent = 'Confirm placement on the Touch Bar'
  bridge.postMessage({ previewKey: c.actions[id].label, page: p, slot, token })
}
function acceptDrop(token) {
  const pending = pendingDrop
  if (!pending || pending.token !== token || p !== pending.page || !c.actions[pending.id]) return
  before()
  c.pages[p].splice(pending.slot, 0, pending.id)
  index = pending.slot
  pendingDrop = null
  panel = 'key'
  draw()
}
function copyKey(list, id, i) {
  const next = 'copy' + Date.now()
  c.actions[next] = { ...clone(c.actions[id]), alias: c.actions[id].alias || id }
  list.splice(i + 1, 0, next)
  index = i + 1
}
function handles(strip, start) {
  const keys = [...strip.children]
  keys.forEach((b, j) => {
    b.ondragend = () => {
      drag = dragLibrary = null
    }
    const drop = b.ondrop
    b.ondrop = (e) => {
      if (dragLibrary) {
        e.preventDefault()
        proposeDrop(dragLibrary, start + j)
        dragLibrary = null
      } else drop(e)
    }
    if (j === keys.length - 1) return
    b.style.position = 'relative'
    const grip = document.createElement('span')
    grip.className = 'grip'
    grip.style[c.reverse ? 'left' : 'right'] = '0'
    grip.title = 'Resize adjacent keys'
    grip.draggable = false
    grip.onclick = (e) => e.stopPropagation()
    grip.onpointerdown = (e) => {
      e.preventDefault()
      e.stopPropagation()
      const next = keys[j + 1],
        list = c.pages[p],
        a = c.actions[list[start + j]],
        z = c.actions[list[start + j + 1]]
      if (a === z) {
        $('message').textContent = 'Make an independent copy first'
        return
      }
      before()
      b.draggable = false
      grip.setPointerCapture(e.pointerId)
      const from = e.clientX,
        w = a.w,
        sum = w + z.w,
        pixels = b.offsetWidth + next.offsetWidth
      grip.onpointermove = (ev) => {
        const newW = Math.max(
          0.5,
          Math.min(sum - 0.5, w + ((ev.clientX - from) * (c.reverse ? -1 : 1) * sum) / pixels),
        )
        a.w = +newW.toFixed(2)
        z.w = +(sum - a.w).toFixed(2)
        b.style.flex = a.w
        next.style.flex = z.w
      }
      grip.onlostpointercapture = () => draw()
    }
    b.append(grip)
  })
}
function pathCost(id) {
  const order = Object.keys(c.pages).sort((a, b) => a.localeCompare(b, undefined, { numeric: true }))
  const costs = new Map(
    order.map((name, i) => [
      name,
      (c.floating ? 3 : 2) +
        Math.min(Math.floor(i / c.limit), Math.ceil(order.length / c.limit) - Math.floor(i / c.limit)),
    ]),
  )
  costs.set('Home', 0)
  if (c.floating)
    for (const name of ['Launch', 'Windows', 'Capture', 'Focus']) if (costs.has(name)) costs.set(name, 2)
  let result = Infinity
  for (let iteration = 0; iteration <= order.length; iteration++) {
    let changed = false
    for (const [name, base] of costs) {
      const keys = c.pages[name],
        limit = name === 'Home' ? 16 : c.limit,
        pages = Math.ceil(keys.length / limit)
      keys.forEach((key, i) => {
        const j = Math.floor(i / limit),
          cost = base + 1 + Math.min(j, pages - j),
          a = c.actions[key]
        if (key === id) result = Math.min(result, cost)
        if (a?.kind === 'page' && cost < costs.get(a.value)) {
          costs.set(a.value, cost)
          changed = true
        }
      })
    }
    if (!changed) break
  }
  return result
}
function editSymbol(box, a, id) {
  let input = document.createElement('input'),
    matches = document.createElement('div')
  input.placeholder = 'Find a symbol by meaning'
  const symbols = {
    'listen music audio sound': 'headphones',
    'organize sort files': 'folder',
    'write edit': 'pencil',
    'photo camera': 'camera',
    'save download': 'square.and.arrow.down',
    'share send': 'paperplane',
    'think ai assistant': 'sparkles',
    'day light': 'sun.max',
    'night focus': 'moon',
    'favorite love': 'heart',
    'work job': 'briefcase',
    'window app': 'macwindow',
    'time date': 'clock',
    'add new': 'plus',
    'tools options': 'gearshape',
    'task done': 'checkmark.circle',
    'chat message': 'bubble.left',
    'search find': 'magnifyingglass',
    'help info': 'questionmark.circle',
    'video movie': 'film',
    'microphone record': 'mic',
    'home start': 'house',
  }
  input.oninput = () => {
    matches.replaceChildren()
    if (!input.value.trim()) return
    for (const [words, sym] of Object.entries(symbols))
      if ((words + ' ' + sym).includes(input.value.toLowerCase())) {
        const b = document.createElement('button')
        b.textContent = sym
        b.onclick = () => {
          before()
          a.icon = sym
          draw()
        }
        matches.append(b)
      }
  }
  box.append(input, matches)
  const n = pathCost(id),
    hint = document.createElement('p')
  hint.textContent = Number.isFinite(n)
    ? n + ' taps from Home' + (n > 1 ? ' · Place on Home for one tap' : ' · Shortest route')
    : 'Add to a page first'
  box.append(hint)
}
function smartSettings(title, field, box) {
  const s = c.smart
  title('Automation')
  field('Close idle sliders (seconds, 0 stays open)', s, 'collapseAfter', 'range', [0, 30, 1])
  field('Clear interrupted touches', s, 'releaseStuck', 'checkbox')
  field('Reconnect if the bar detaches', s, 'restoreAttachment', 'checkbox')
  field('Reduce motion in Low Power Mode', s, 'quietBattery', 'checkbox')
  field('Keep suggestion positions steady', s, 'stableSlots', 'checkbox')
  for (const [k, name] of Object.entries({
    autoAccess: 'Follow larger text and increased contrast',
    offerWidth: 'Offer wider controls after missed touches',
    mediaSeek: 'Media seek and time remaining',
    outputNotice: 'Show audio output changes',
    presentation: 'Presentation controls and timer',
    focusFinish: 'Quiet focus countdown and break offer',
    sharingPrivacy: 'Hide previews while mirroring',
    finderNames: 'Preview names for Finder selections',
    linkPreview: 'Check new clipboard links locally for tracking parameters',
  }))
    field(name, s, k, 'checkbox')
  title('AI apps')
  field('Suggest the AI toolbar', s, 'aiToolbar', 'checkbox')
  field('Extra AI app bundle IDs, comma separated', s, 'aiBundles', 'text')
  title('Context across apps')
  field('Let local AI choose Home controls', s, 'adaptive', 'checkbox')
  field('Suggestions', s, 'suggestionCount', 'range', [1, 2, 1])
  field('Wait before ranking (seconds)', s, 'smartDelay', 'range', [0.25, 3, 0.25])
  title('Typing · tap to insert')
  field('Follow the keyboard language', s, 'followLanguage', 'checkbox')
  field('Offer Undo after a correction', s, 'undoWord', 'checkbox')
  field('Navigation instead of prose in code editors', s, 'quietCode', 'checkbox')
  field('Copy and Find on selection', s, 'selectionTools', 'checkbox')
  field('Hide weak second choices', s, 'focusSuggestions', 'checkbox')
  field('Editor suggestions', s, 'editorWords', 'checkbox')
  field('Other apps · requires Accessibility', s, 'wordBar', 'checkbox')
  field('Add space after a word', s, 'wordSpace', 'checkbox')
  const description = document.createElement('p')
  description.textContent =
    'Uses up to 48 characters before the cursor locally for spelling and completions. Skips recognized password fields. Excluded apps are skipped.'
  box.append(description)
  title('Ranking')
  field('Prefer task-specific controls', s, 'taskFirst', 'checkbox')
  field('Learn frequent picks until quit', s, 'learnPicks', 'checkbox')
  field('Rest used suggestions (seconds)', s, 'suggestionRest', 'range', [0, 120, 5])
  field('Skip actions already on Home', s, 'avoidPinned', 'checkbox')
  field('Use recent clipboard change timing', s, 'copySignal', 'checkbox')
  field(
    'Excluded bundle IDs',
    { list: s.excludedApps.join(', ') },
    'list',
    'text',
    null,
    (v) =>
      (s.excludedApps = v
        .split(',')
        .map((id) => id.trim())
        .filter(Boolean)),
  )
  const hint = document.createElement('p')
  hint.textContent =
    'Uses app identity. With Accessibility enabled, also uses the control type and whether text is selected. Clipboard timing is optional. Ranking never receives typed text. Typing suggestions have a separate switch.'
  box.append(hint)
  const choices = document.createElement('details')
  choices.innerHTML = '<summary>Allowed suggestions</summary>'
  for (const name of [
    'Copy',
    'Find',
    'Select all',
    'Tabs',
    'Next tab',
    'Address',
    'Zoom in',
    'Quick Look',
    'Parent',
    'Words',
    'Files',
    'Windows',
    'Capture',
    'Ask AI',
    'Talk',
    'Clipboard',
    'Focus',
    'Sound',
    'Checklist',
    'Folders',
    'Timer',
    'System',
    'Calendar',
    'Notes',
    'Downloads',
    'Previous',
    'Next',
    'Mute',
    'Calculator',
  ]) {
    const b = document.createElement('button')
    b.textContent = name
    b.className = s.hiddenSuggestions.includes(name) ? '' : 'sel'
    b.onclick = () => {
      before()
      s.hiddenSuggestions = s.hiddenSuggestions.includes(name)
        ? s.hiddenSuggestions.filter((n) => n !== name)
        : [...s.hiddenSuggestions, name]
      b.className = s.hiddenSuggestions.includes(name) ? '' : 'sel'
    }
    choices.append(b)
  }
  box.append(choices)
  title('Smart tools')
  for (const [k, l] of Object.entries({
    autoContext: 'Show the relevant icon in the grid slot',
    autoReturn: 'Exit workspace controls when changing apps',
    suggest: 'Prioritize the relevant tool',
    ai: 'On-device assistant',
    returnSpot: 'Return to the same group',
    doubleTitle: 'Double-tap page title',
    command: 'Show shortcuts with Command',
    freeze: 'Keep keys still during touch',
    continuous: 'Drag Home meters',
    undo: 'Undo adjustments',
    accents: 'Hold vowels in Editor',
    spell: 'Editor spelling checks',
    connected: 'Keep shared keys still',
    swipe: 'Preview adjacent pages',
    roll: 'Roll changing digits',
  }))
    field(l, s, k, 'checkbox')
  const edit = document.createElement('button')
  edit.textContent = 'Customize last workspace row'
  edit.onclick = () => bridge.postMessage('positions')
  const area = document.createElement('div')
  area.id = 'positions'
  box.append(edit, area)
  const reset = document.createElement('button')
  reset.textContent = 'Reset workspace rows'
  reset.onclick = () => {
    before()
    s.overrides = {}
    draw()
  }
  box.append(reset)
  title('One-use shortcuts after the tools')
  const pool = Object.entries(c.actions)
    .filter(([id, a]) => ['key', 'media'].includes(a.kind))
    .map(([id]) => id)
  for (let i = 0; i < 5; i++) field('Slot ' + (i + 1), s.oneShot, i, 'select', ['', ...pool])
  title('Touch and timing')
  for (const [key, label, min, max, step] of [
    ['hold', 'Grid and vowel hold (seconds)', 0.25, 1, 0.05],
    ['doubleTime', 'Double tap (seconds)', 0.15, 0.6, 0.05],
    ['ticks', 'Word and frame ticks', 8, 80, 1],
    ['undoSeconds', 'Undo window (seconds)', 2, 15, 1],
    ['lock', 'Cleaning time (seconds)', 5, 90, 5],
    ['textSize', 'Editor type size', 12, 32, 1],
    ['mixMax', 'Mix ceiling %', 5, 100, 5],
    ['micTime', 'Mic timeout (seconds)', 15, 300, 15],
    ['frame', 'Screenshot scale %', 20, 100, 5],
    ['shotTime', 'Capture shelf (seconds)', 5, 60, 1],
    ['pointerY', 'Pointer height %', 5, 95, 5],
    ['pace', 'Target seconds per slide', 5, 300, 5],
    ['split', 'Left window %', 20, 80, 5],
  ])
    field(label, s, key, 'range', [min, max, step])
  title('Tool order · drag to rearrange')
  const list = document.createElement('div')
  box.append(list)
  let moving
  for (const tool of d.smart.tools
    .slice()
    .sort(
      (a, b) =>
        (s.tools.includes(a) ? s.tools.indexOf(a) : 99) - (s.tools.includes(b) ? s.tools.indexOf(b) : 99),
    )) {
    const b = document.createElement('button')
    b.textContent = tool
    b.draggable = true
    b.className = s.tools.includes(tool) ? 'sel' : ''
    b.ondragstart = () => (moving = tool)
    b.ondragover = (e) => e.preventDefault()
    b.ondrop = (e) => {
      e.preventDefault()
      if (!moving || moving === tool) return
      before()
      s.tools = s.tools.filter((t) => t !== moving)
      s.tools.splice(s.tools.includes(tool) ? s.tools.indexOf(tool) : s.tools.length, 0, moving)
      moving = null
      draw()
    }
    b.onclick = () => {
      before()
      s.tools = s.tools.includes(tool) ? s.tools.filter((t) => t !== tool) : [...s.tools, tool]
      draw()
    }
    list.append(b)
  }
  title('Preferred tool by app')
  for (const bundle of new Set([...Object.keys(c.profiles), ...Object.keys(s.assignments)]))
    field(bundle.split('.').pop(), s.assignments, bundle, 'select', ['', ...d.smart.tools])
  const add = document.createElement('input')
  add.placeholder = 'App bundle ID, then Return'
  add.onkeydown = (e) => {
    if (e.key === 'Enter' && /^[\w-]+(\.[\w-]+)+$/.test(add.value)) {
      before()
      s.assignments[add.value] = ''
      draw()
    }
  }
  box.append(add)
  title('Window pair · bundle IDs')
  field('Left', s, 'leftApp', 'text')
  field('Right', s, 'rightApp', 'text')
  title('Local AI prompts')
  for (const k of Object.keys(s.prompts)) field(k, s.prompts, k, 'text')
}
function tokenSettings(title, field) {
  let s = c.smart
  title('Consistent styles')
  field('Use shared styles', s, 'tokens', 'checkbox')
  if (!s.tokens) return
  for (let [k, label] of [
    ['nav', 'Navigation'],
    ['act', 'Action'],
    ['read', 'Reading'],
  ]) {
    field(
      label + ' tint',
      { value: '#' + s[k].color },
      'value',
      'color',
      null,
      (v) => (s[k].color = v.slice(1)),
    )
    field(label + ' size', s[k], 'size', 'range', [10, 18, 1])
    field(label + ' bold', s[k], 'bold', 'checkbox')
  }
}
function positions(name, slots) {
  const area = $('positions')
  if (!area) return
  area.replaceChildren()
  const h = document.createElement('p')
  h.textContent = slots.length
    ? 'Last row in ' + name + ' · changes apply when you reopen the tool.'
    : 'Open a workspace tool first, then return to Studio.'
  area.append(h)
  slots.forEach(({ id, label }) => {
    const row = document.createElement('label')
    row.textContent = label
    const prefs = c.smart.overrides[id] || {}
    for (const type of ['checkbox', 'range', 'color']) {
      const el = document.createElement('input')
      el.type = type
      if (type === 'range') {
        el.min = 0.5
        el.max = 2.5
        el.step = 0.1
        el.value = prefs.scale || 1
        el.title = 'Relative width'
      }
      if (type === 'checkbox') {
        el.checked = !prefs.hide
        el.title = 'Show this position'
      }
      if (type === 'color') {
        el.value = '#' + (prefs.color || 'A9C6FF')
        el.title = 'Tint'
      }
      el.onchange = () => {
        before()
        const entry = (c.smart.overrides[id] ??= {})
        if (type === 'checkbox') entry.hide = !el.checked
        if (type === 'range') entry.scale = Number(el.value)
        if (type === 'color') entry.color = el.value.slice(1)
      }
      row.append(el)
    }
    area.append(row)
  })
}

function canvasSettings(title, field, button) {
  const s = c.smart
  title('RibbonBar 4 · Canvas')
  field('Use the full-width canvas', s, 'canvas', 'checkbox')
  if (!s.canvas) return
  for (const [name, accent, sun, sound] of [
    ['Lagoon', '74EBD4', 'FFCA76', '80CBFF'],
    ['Dusk', 'C6AAFF', 'FFAC90', '81CBFF'],
    ['Ice', 'D8F6FF', 'F7FAFF', '98DFFF'],
  ]) {
    button(name, () => Object.assign(s, { canvasAccent: accent, canvasSun: sun, canvasSound: sound }))
  }
  for (const [label, k] of [
    ['Accent', 'canvasAccent'],
    ['Brightness', 'canvasSun'],
    ['Volume', 'canvasSound'],
  ])
    field(label, { [k]: '#' + s[k] }, k, 'color', null, (v) => (s[k] = v.slice(1)))
  field('Use accent across controls', s, 'canvasMono', 'checkbox')
  field('AI controls', s, 'canvasLabels', 'select', ['Both', 'Icons', 'Text'])
  field('AI control width', s, 'canvasAIWidth', 'range', [0.7, 3, 0.05])
  field('Icon size', s, 'canvasIcon', 'range', [12, 24, 1])
  field('Draw custom icons', s, 'vectorMarks', 'checkbox')
  field('Neutral labels with color icons', s, 'softLabels', 'checkbox')
  field('Fine meter with position marker', s, 'fineMeter', 'checkbox')
  field('Stagger Ripple by control', s, 'cascade', 'checkbox')
  field('Borderless controls', s, 'canvasBare', 'checkbox')
  field('Press movement', s, 'canvasSpring', 'range', [0, 0.15, 0.005])
  field('Meter width', s, 'canvasSpan', 'range', [88, 180, 2])
  field('Home tint', s, 'canvasFill', 'range', [0, 0.4, 0.01])
  field('Meter shape', s, 'canvasMeter', 'select', ['Bars', 'Dots', 'Line'])
  field('Values on wide meters', s, 'canvasPercent', 'checkbox')
  field('Touch light', s, 'canvasGlow', 'range', [0, 0.75, 0.01])
  field('Waves across the bar', s, 'canvasWave', 'checkbox')
  field('Tool tint', s, 'canvasToolFill', 'range', [0, 0.45, 0.01])
  field('Tool type size', s, 'canvasToolSize', 'range', [9, 18, 1])
  field('Tool corners', s, 'canvasPadRadius', 'range', [0, 15, 1])
  button('Reset canvas', () => {
    for (const k of Object.keys(d.smart)) if (k.startsWith('canvas')) s[k] = d.smart[k]
  })
}
