'use strict'
const $ = (s) => document.getElementById(s),
  send = (m) => window.webkit.messageHandlers.work.postMessage(m)
let mode = '',
  options = {},
  handlers = {},
  serial = 0,
  content = $('content'),
  footer = document.querySelector('footer')
const btn = (t, fn, extra = {}) => ({
  t,
  fn: (x, p) => {
    if (p === 2) fn()
  },
  ...extra,
})
const drag = (t, fn, extra = {}) => ({ t, fn, drag: true, w: 3, ...extra })
const text = (id, value) => {
  if ($(id)) $(id).textContent = value
}
function touch(k, x, p) {
  handlers[k]?.(x, p)
}
function strip(...items) {
  for (const key in handlers) if (+key < serial - 90) delete handlers[key]
  footer.replaceChildren()
  const row = items.filter(Boolean).map(({ fn, ...props }) => {
    const key = String(++serial)
    handlers[key] = fn
    const b = document.createElement(props.drag ? 'input' : 'button')
    b.dataset.key = key
    if (props.progressID) b.dataset.progress = props.progressID
    if (props.alt) b.setAttribute('aria-label', props.alt)
    if (props.drag) {
      b.type = 'range'
      b.min = 0
      b.max = 1000
      b.value = (props.x ?? 0.5) * 1000
      b.title = props.t
      b.onpointerdown = () => fn(b.value / 1000, 0)
      b.oninput = () => fn(b.value / 1000, 1)
      b.onchange = () => fn(b.value / 1000, 2)
    } else {
      b.textContent = props.t
      b.onclick = () => fn(0.5, 2)
      if (props.image) {
        let i = new Image()
        i.src = props.image
        b.append(i)
      }
    }
    footer.append(b)
    return { ...props, key }
  })
  send({ name: mode, row })
}
function updateProgress(id, caption, x) {
  const b = footer.querySelector('[data-progress="' + id + '"]')
  if (!b || b.matches(':active')) return
  if (x != null) {
    b.value = Math.round(x * 1000)
    b.title = caption
    b.setAttribute('aria-valuetext', caption)
  } else b.textContent = caption
  send({ progress: b.dataset.key, caption, name: mode, ...(x != null ? { x } : {}) })
}
function timeLabel(seconds) {
  const n = Math.max(0, Math.floor(seconds))
  return String(Math.floor(n / 60)).padStart(2, '0') + ':' + String(n % 60).padStart(2, '0')
}
function openTool(name, settings) {
  request = null
  wordToken++
  clearTimeout(wordTimer)
  wordBarVisible = false
  document.body.classList.remove('hide')
  pauseWork()
  options = settings
  mode = name
  text('msg', '')
  const nav = document.querySelector('nav')
  nav.replaceChildren()
  for (const n of ['Editor', 'Canvas', 'Video', 'Slides', 'AI']) {
    if (n === 'AI' && !options.ai) continue
    const b = document.createElement('button')
    b.textContent = n
    b.className = n === mode ? 'on' : ''
    b.onclick = () => openTool(n, options)
    nav.append(b)
  }
  ;(
    ({ Editor: editor, Canvas: canvasTool, Video: videoTool, Slides: slides, AI: assistant })[name] || editor
  )()
}
function pauseWork() {
  if ($('video')) {
    videoTime = $('video').currentTime
    $('video').pause()
  }
  clearInterval(ticker)
  clearTimeout(accentTimer)
  if ($('draft')) draft = $('draft').value
}
let query = '',
  reply = '',
  pending = false,
  classic = false,
  task = '',
  instruction = '',
  tone = '',
  targetLanguage = '',
  promptOffset = 0

function prompts() {
  return Object.entries(options.prompts || {}).filter(([, value]) => value.trim())
}
function reviewSelection(settings, review) {
  if (!settings.ai || pending) return
  classic = false
  query = review.text
  reply = ''
  task = settings.prompts?.[review.task] ? review.task : ''
  instruction = settings.prompts?.[task] || ''
  promptOffset = 0
  openTool('AI', settings)
  text('msg', 'Review the selection and instructions. Tap Run locally when ready.')
}
function chooseTask(name) {
  task = name
  instruction = options.prompts?.[name] || ''
  $('task').value = task
  $('instruction').value = instruction
  $('language').hidden = task !== 'Translate'
  aiStrip()
}
function assistant() {
  content.innerHTML = `
    <div class="line"><h1>Ask on this Mac</h1><button id="switchAI"></button></div>
    <p>Apple’s on-device model receives the instructions and text you submit. Review the answer before using it.</p>
    <section id="controls">
      <div class="line">
        <select id="task" aria-label="Task"></select>
        <select id="tone" aria-label="Tone"><option value="">Original tone</option><option>Friendly</option><option>Professional</option><option>Concise</option><option>Plain language</option></select>
        <input id="language" maxlength="60" aria-label="Translate to" placeholder="Target language">
      </div>
      <textarea id="instruction" aria-label="Task instructions" maxlength="520" rows="2" placeholder="Optional instructions"></textarea>
    </section>
    <textarea id="prompt" aria-label="Question or source text" maxlength="4300" placeholder="Ask a question or review selected text here…"></textarea>
    <div class="line"><button class="on" id="submit"></button><button id="copy">Copy answer</button><button id="clear">Clear</button><small id="count"></small></div>
    <article id="answer" aria-live="polite"></article>
  `
  $('switchAI').textContent = classic ? 'Review tools' : 'Classic prompts'
  $('switchAI').onclick = () => {
    classic = !classic
    promptOffset = 0
    assistant()
  }
  $('controls').hidden = classic
  $('task').append(new Option('Custom task', ''))
  for (const [label] of prompts()) $('task').append(new Option(label, label))
  $('task').value = task
  $('task').onchange = (e) => chooseTask(e.target.value)
  $('tone').value = tone
  $('tone').onchange = (e) => (tone = e.target.value)
  $('language').hidden = task !== 'Translate'
  $('language').value = targetLanguage
  $('language').oninput = (e) => (targetLanguage = e.target.value)
  $('instruction').value = instruction
  $('instruction').oninput = (e) => (instruction = e.target.value)
  $('prompt').value = query
  const updateCount = () => text('count', query.length + ' / 4300')
  updateCount()
  $('prompt').oninput = (e) => {
    query = e.target.value
    updateCount()
  }
  $('submit').textContent = classic ? 'Ask' : 'Run locally'
  $('submit').onclick = () => ask()
  $('copy').onclick = () => {
    if (reply) send({ copy: reply })
  }
  $('clear').onclick = () => {
    if (!pending) {
      query = reply = instruction = task = tone = targetLanguage = ''
      text('msg', '')
      assistant()
    }
  }
  $('prompt').onkeydown = (e) => {
    if (e.metaKey && e.key === 'Enter') {
      e.preventDefault()
      ask()
    }
  }
  text('answer', pending ? 'Working locally…' : reply)
  aiStrip()
}
function aiStrip() {
  for (const id of ['submit', 'switchAI', 'clear', 'prompt', 'task', 'tone', 'language', 'instruction'])
    $(id).disabled = pending
  $('copy').disabled = pending || !reply
  if (pending) return strip(btn('Working on this Mac…', () => {}))
  const entries = prompts()
  if (promptOffset >= entries.length) promptOffset = 0
  const sorted = ['Rewrite', 'Summarize', 'Translate', 'Explain']
    .filter((k) => options.prompts?.[k])
    .map((k) => [k, options.prompts[k]])
  const ordered = classic
    ? entries
    : [...sorted, ...entries.filter(([k]) => !sorted.some(([name]) => name === k))]
  const page = ordered.slice(promptOffset, promptOffset + 4)
  strip(
    btn(classic ? 'Ask' : 'Run locally', () => ask(), { color: '91E4CA', w: 1.2 }),
    ...page.map(([name, value]) =>
      btn((!classic && name === task ? '✓ ' : '') + name, () => (classic ? ask(value) : chooseTask(name))),
    ),
    entries.length > 4 &&
      btn('More', () => {
        promptOffset += 4
        aiStrip()
      }),
    reply && btn('Copy', () => send({ copy: reply })),
    reply &&
      btn('Refine', () => {
        query = reply
        assistant()
      }),
  )
}
function composePrompt(quick = '') {
  if (classic) return [quick, query].filter(Boolean).join('\n')
  const target = targetLanguage.trim()
  const direction =
    task === 'Translate' && target
      ? [
          instruction.trim() === 'Translate into English.' ? '' : instruction.trim(),
          'Use ' + target + ' as the translation language.',
        ]
          .filter(Boolean)
          .join('\n')
      : instruction.trim()
  return [direction, tone && 'Use a ' + tone.toLowerCase() + ' tone.', query].filter(Boolean).join('\n\n')
}
function ask(quick = '') {
  if (pending) return
  if (!query.trim()) {
    text('msg', 'Enter text before asking.')
    return
  }
  const request = composePrompt(quick)
  if (request.length > 5000 || query.length > 4300) {
    text('msg', 'Shorten the source or instructions first.')
    return
  }
  pending = true
  text('msg', '')
  text('answer', 'Working locally…')
  aiStrip()
  send({ ask: request })
}
function receive(answer) {
  pending = false
  reply = answer
  if (mode === 'AI') {
    text('answer', reply)
    aiStrip()
  }
}
let draft = '',
  historyList = [{ name: 'Start', v: '' }],
  cursor = 0,
  accentTimer,
  historyStart = -1
function commit(name, value) {
  draft = value
  if ($('draft')) $('draft').value = value
  if (historyList[cursor].v === value) return
  historyList.splice(cursor + 1)
  historyList.push({ name, v: value })
  if (historyList.length > 60) historyList.shift()
  cursor = historyList.length - 1
}
let wordToken = 0,
  wordTimer,
  wordBarVisible = false,
  request
function refreshWords(e, composing = false) {
  clearTimeout(wordTimer)
  let token = ++wordToken
  request = null
  const caret = e.selectionStart
  if (
    !options.editorWords ||
    composing ||
    caret !== e.selectionEnd ||
    caret < 2 ||
    /\S/.test(e.value[caret] || '')
  ) {
    if (wordBarVisible) editBar()
    wordBarVisible = false
    return
  }
  const prefix = e.value.slice(Math.max(0, caret - 48), caret)
  request = { e, caret, prefix, token }
  wordTimer = setTimeout(() => send({ spelling: prefix, token }), 115)
}
function showWords(token, info) {
  if (!request || request.token !== token) return
  if (!info.words?.length) {
    if (wordBarVisible) editBar()
    wordBarVisible = false
    return
  }
  const { e, caret, prefix } = request
  const valid = () =>
    e === $('draft') &&
    e.selectionStart === caret &&
    e.selectionEnd === caret &&
    e.value.slice(Math.max(0, caret - 48), caret) === prefix &&
    prefix.endsWith(info.replace) &&
    !/\S/.test(e.value[caret] || '')
  if (!valid()) return
  wordBarVisible = true
  strip(
    ...info.words.map((word, i) =>
      btn(
        word,
        () => {
          if (!valid() || token !== wordToken) return
          const v =
            word + ((options.wordSpace && caret === e.value.length) || info.replace.endsWith(' ') ? ' ' : '')
          const pos = caret - info.replace.length
          commit(info.type, e.value.slice(0, pos) + v + e.value.slice(caret))
          e.focus()
          e.setSelectionRange(pos + v.length, pos + v.length)
          text('stats', Array.from(e.value).length + ' characters')
          refreshWords(e)
        },
        { color: i ? 'DAE6F2' : '79EACE', alt: info.type + ' ' + word },
      ),
    ),
    btn('Undo', () => restore(cursor - 1)),
    btn('Tools', () => {
      wordToken++
      editBar()
    }),
  )
}
function editor() {
  content.innerHTML =
    '<h1>Writing desk</h1><div class="line"><input id="find" placeholder="Find text"><button id="search">Map matches</button><button id="save">Save text…</button><button id="take">Copy</button><small id="stats"></small></div><textarea id="draft" placeholder="Type here or paste a draft. Hold a vowel to see accents."></textarea><div class="line"><button id="prev">Undo</button><button id="redo">Redo</button><span id="hint"></span></div>'
  let e = $('draft')
  e.value = draft
  const focus = document.createElement('button')
  focus.textContent = 'Focus'
  focus.onclick = () => {
    document.body.classList.toggle('hide')
    focus.textContent = document.body.classList.contains('hide') ? 'Show tools' : 'Focus'
    e.focus()
  }
  $('stats').before(focus)
  const insert = document.createElement('button')
  insert.textContent = 'Append answer'
  insert.disabled = !reply
  insert.onclick = () => {
    commit('AI appendix', draft + '\n\n' + reply)
    editBar()
  }
  $('stats').before(insert)
  e.style.fontSize = options.textSize + 'px'
  e.spellcheck = options.spell
  if (options.editorWords) e.setAttribute('autocorrect', 'off')
  e.onclick = () => refreshWords(e)
  e.oncompositionend = () => refreshWords(e)
  function stats() {
    text('stats', Array.from(e.value).length + ' characters')
  }
  e.oninput = (ev) => {
    let label =
      ev.inputType === 'insertFromPaste' ? 'Paste' : ev.inputType?.startsWith('delete') ? 'Delete' : 'Type'
    if (historyList[cursor].name === label && label === 'Type' && cursor === historyList.length - 1)
      historyList[cursor].v = draft = e.value
    else commit(label, e.value)
    stats()
    refreshWords(e, ev.isComposing)
  }
  stats()
  $('save').onclick = () => send({ save: e.value })
  $('take').onclick = () => send({ copy: e.value })
  $('prev').onclick = () => restore(cursor - 1)
  $('redo').onclick = () => restore(cursor + 1)
  $('search').onclick = () => matches()
  $('find').onkeydown = (ev) => {
    if (ev.key === 'Enter') matches()
  }
  e.onkeydown = (ev) => {
    if (ev.metaKey && ev.key.toLowerCase() === 'z') {
      ev.preventDefault()
      restore(cursor + (ev.shiftKey ? 1 : -1))
      return
    }
    const variants = {
      a: 'áàâäãåæ',
      e: 'éèêëē',
      i: 'íìîïī',
      o: 'óòôöõøœ',
      u: 'úùûüū',
      y: 'ýÿ',
      n: 'ñń',
      c: 'çćč',
    }[ev.key.toLowerCase()]
    if (!options.accents || !variants || ev.metaKey || ev.altKey || ev.ctrlKey) return
    if (ev.repeat) {
      ev.preventDefault()
      return
    }
    clearTimeout(accentTimer)
    const start = e.selectionStart
    accentTimer = setTimeout(() => {
      if (e.selectionStart !== start + 1) return
      strip(
        ...[...(ev.shiftKey ? variants.toUpperCase() : variants)].map((ch) =>
          btn(ch, () => {
            e.setRangeText(ch, start, start + 1, 'end')
            commit('Accent', e.value)
            editBar()
          }),
        ),
        btn('Done', editBar),
      )
    }, options.hold * 1000)
  }
  e.onkeyup = () => clearTimeout(accentTimer)
  editBar()
}
function restore(n) {
  wordToken++
  request = null
  wordBarVisible = false
  clearTimeout(wordTimer)
  if (!historyList[n]) return
  cursor = n
  draft = $('draft').value = historyList[n].v
  text('hint', historyList[n].name)
  editBar()
}
function editBar() {
  let e = $('draft'),
    line = 0,
    initial = [],
    dest = 0
  strip(
    drag(
      'History',
      (x, p) => {
        if (!p) historyStart = cursor
        let i = Math.round(x * (historyList.length - 1))
        e.value = historyList[i].v
        text(
          'hint',
          historyList
            .slice(Math.max(0, i - 2), i + 2)
            .map((a, j) => (a === historyList[i] ? '[' + a.name + ']' : a.name))
            .join(' · '),
        )
        if (p === 2 || p === 3) restore(p === 3 ? historyStart : i)
      },
      {
        x: cursor / Math.max(1, historyList.length - 1),
        t: historyList
          .slice(-3)
          .map((a) => a.name)
          .join(' · '),
      },
    ),
    drag('Move line', (x, p) => {
      if (!p) {
        initial = e.value.split('\n')
        line = e.value.slice(0, e.selectionStart).split('\n').length - 1
      }
      if (!initial.length) return
      dest = Math.round(x * (initial.length - 1))
      let a = initial.slice()
      a.splice(dest, 0, a.splice(line, 1)[0])
      e.value = a.join('\n')
      text('hint', 'Line ' + (dest + 1))
      if (p === 3) e.value = draft
      if (p === 2) {
        commit('Move line', e.value)
        let at = a.slice(0, dest).join('\n').length + (dest ? 1 : 0)
        e.focus()
        e.setSelectionRange(at, at)
        editBar()
      }
    }),
    btn('Find', matches),
    btn('Text', writingTools),
    btn('Review', reviewTools),
    options.ai &&
      btn('AI', () => {
        if (pending) {
          text('msg', 'Finish the current local request first.')
          return
        }
        reviewSelection(options, {
          text: e.value.slice(e.selectionStart, e.selectionEnd) || e.value,
          task: 'Rewrite',
        })
      }),
  )
}
function writingTools() {
  let e = $('draft')
  function replace(name, fn) {
    let a = e.selectionStart,
      b = e.selectionEnd
    if (a === b) {
      a = 0
      b = e.value.length
    }
    e.setRangeText(fn(e.value.slice(a, b)), a, b, 'select')
    commit(name, e.value)
    e.focus()
    writingTools()
  }
  strip(
    btn('‹', editBar),
    ...Object.entries({
      Sort: (s) =>
        s
          .split('\n')
          .sort((a, b) => a.localeCompare(b))
          .join('\n'),
      Number: (s) =>
        s
          .split('\n')
          .map((l, i) => i + 1 + '. ' + l)
          .join('\n'),
      Bullets: (s) =>
        s
          .split('\n')
          .map((l) => '• ' + l)
          .join('\n'),
      Indent: (s) => s.replace(/^/gm, '    '),
      Outdent: (s) => s.replace(/^( {1,4}|\t)/gm, ''),
      Bold: (s) => '**' + s + '**',
      Code: (s) => '\x60' + s + '\x60',
      Join: (s) => s.replace(/\n+/g, ' '),
      Duplicate: (s) => s + '\n' + s,
      Reverse: (s) => s.split('\n').reverse().join('\n'),
    }).map(([name, fn]) => btn(name, () => replace(name, fn))),
  )
}
function reviewTools() {
  const e = $('draft')
  function patch(name, replace) {
    commit(name, replace(e.value))
    text('hint', name)
    reviewTools()
  }
  strip(
    btn('‹', editBar),
    btn('Outline', () => {
      let pos = 0,
        heads = []
      for (const line of e.value.split('\n')) {
        if (/^#{1,6} /.test(line)) heads.push({ line, pos })
        pos += line.length + 1
      }
      if (!heads.length) {
        text('hint', 'Add Markdown headings first')
        return
      }
      strip(
        btn('‹', reviewTools),
        drag('Slide through sections', (x, p) => {
          let h = heads[Math.min(heads.length - 1, Math.floor(x * heads.length))]
          text('hint', h.line)
          if (p === 2) {
            e.focus()
            e.setSelectionRange(h.pos, h.pos + h.line.length)
            e.scrollTop = Math.max(0, (e.scrollHeight * h.pos) / e.value.length - 40)
          }
        }),
      )
    }),
    btn('Links', () => {
      let links = [...new Set(e.value.match(/https?:\/\/[^\s<>]+/g) || [])]
      if (links.length) send({ copy: links.join('\n') })
      text('hint', links.length + ' unique links copied')
    }),
    btn('Spaces', () => patch('Cleaned line endings', (s) => s.replace(/[ \t]+$/gm, ''))),
    btn('Paragraphs', () => patch('Reduced blank lines', (s) => s.replace(/\n{3,}/g, '\n\n'))),
    btn('Checklist', () => patch('Task list', (s) => s.replace(/^(?!- \[.\] )(?=\S)/gm, '- [ ] '))),
    btn('Progress', () => {
      let all = (e.value.match(/^- \[[ xX]\]/gm) || []).length,
        done = (e.value.match(/^- \[[xX]\]/gm) || []).length
      text('hint', done + ' of ' + all + ' complete')
    }),
    btn('Repeated', () => {
      let hit = /\b([a-z]+)\s+\1\b/i.exec(e.value)
      if (!hit) {
        text('hint', 'No adjacent repeated words')
        return
      }
      e.focus()
      e.setSelectionRange(hit.index, hit.index + hit[0].length)
    }),
  )
}
function picture(w, h, draw) {
  const c = document.createElement('canvas')
  c.width = w
  c.height = h
  draw(c.getContext('2d'))
  return c.toDataURL()
}
function matches(lo = 0, hi = $('draft').value.length) {
  let e = $('draft'),
    q = $('find').value,
    points = []
  if (!q) {
    $('find').focus()
    text('hint', 'Enter a search term first')
    return
  }
  for (let i = lo; (i = e.value.indexOf(q, i)) >= 0 && i < hi; i += q.length) points.push(i)
  if (!points.length) {
    text('hint', 'No matches')
    editBar()
    return
  }
  const img = picture(1200, 48, (g) => {
    g.fillStyle = '#9cf4d7'
    for (const pt of points) g.fillRect(2 + ((pt - lo) / (hi - lo)) * 1194, 6, 4, 36)
  })
  strip(
    btn('‹', editBar),
    drag(
      '',
      (x, p) => {
        if (p !== 2) return
        const target = lo + x * (hi - lo),
          r = Math.max(1, (hi - lo) * 0.034),
          near = points.filter((v) => Math.abs(v - target) < r)
        if (near.length > 1 && hi - lo > 10) {
          matches(Math.max(lo, Math.floor(target - r)), Math.ceil(target + r))
          return
        }
        let at = points.reduce((a, b) => (Math.abs(a - target) < Math.abs(b - target) ? a : b))
        e.focus()
        e.setSelectionRange(at, at + q.length)
        text('hint', 'Match at character ' + (at + 1))
      },
      { image: img, w: 7 },
    ),
    btn(points.length + ' hits', () => matches()),
  )
}

let mirror = false,
  straight = false,
  layers = [],
  layer = 0,
  size = 8,
  ink = '#2e776e',
  opacity = 1,
  erase = false,
  redo = [],
  paper = '#ffffff'
function canvasTool() {
  content.innerHTML =
    '<div class="line"><h1>Sketch</h1><input type="color" id="ink" title="Ink color"><label>Opacity <input type="range" min="1" max="100" id="alpha"></label><label>Paper <input type="color" id="paper"></label><button id="png">Save PNG…</button><small id="brush"></small></div><canvas id="board" width="1400" height="750"></canvas>'
  if (!layers.length) layers.push({ show: true, paths: [] })
  let board = $('board')
  $('ink').value = ink
  $('ink').oninput = (e) => {
    ink = e.target.value
    drawBar()
  }
  $('paper').value = paper
  $('paper').oninput = (e) => {
    paper = e.target.value
    paint()
  }
  $('alpha').value = opacity * 100
  $('alpha').oninput = (e) => (opacity = e.target.value / 100)
  $('png').onclick = () => send({ save: 'image', png: board.toDataURL().split(',')[1] })
  function point(e) {
    let r = board.getBoundingClientRect()
    return [((e.clientX - r.left) * 1400) / r.width, ((e.clientY - r.top) * 750) / r.height]
  }
  board.onpointerdown = (e) => {
    board.setPointerCapture(e.pointerId)
    redo = []
    layers[layer].show = true
    layers[layer].paths.push({ size, ink, opacity, erase, mirror, pts: [point(e)] })
    paint()
  }
  board.onpointermove = (e) => {
    if (board.hasPointerCapture(e.pointerId)) {
      const a = layers[layer].paths.at(-1)
      if (!a) return
      if (straight) a.pts.length = 1
      a.pts.push(point(e))
      paint()
    }
  }
  paint()
  drawBar()
}
function renderLayer(l) {
  let c = document.createElement('canvas')
  c.width = 1400
  c.height = 750
  let g = c.getContext('2d')
  for (const a of l.paths)
    for (let pass = 0; pass < (a.mirror ? 2 : 1); pass++) {
      g.save()
      if (pass) {
        g.translate(1400, 0)
        g.scale(-1, 1)
      }
      g.globalAlpha = a.opacity
      g.globalCompositeOperation = a.erase ? 'destination-out' : 'source-over'
      g.strokeStyle = a.ink
      g.lineWidth = a.size
      g.lineCap = g.lineJoin = 'round'
      g.beginPath()
      g.moveTo(...a.pts[0])
      g.lineTo(a.pts[0][0] + 0.01, a.pts[0][1])
      for (const pt of a.pts) g.lineTo(...pt)
      g.stroke()
      g.restore()
    }
  return c
}
function paint() {
  const g = $('board').getContext('2d')
  g.fillStyle = paper
  g.fillRect(0, 0, 1400, 750)
  for (const l of layers) if (l.show) g.drawImage(renderLayer(l), 0, 0)
  text('brush', 'Layer ' + (layer + 1) + ' · ' + (erase ? 'Eraser' : 'Brush') + ' ' + size + ' px')
}
function drawBar() {
  let widths = [2, 4, 8, 12, 16, 24, 32, 40]
  const image = picture(800, 60, (g) => {
    g.fillStyle = paper
    g.fillRect(0, 0, 800, 60)
    g.strokeStyle = ink
    g.lineCap = 'round'
    widths.forEach((v, i) => {
      g.beginPath()
      g.lineWidth = v
      g.moveTo(i * 100 + 25, 35)
      g.lineTo(i * 100 + 75, 25)
      g.stroke()
    })
  })
  function change(fn) {
    fn()
    paint()
    drawBar()
  }
  const paths = layers[layer].paths
  strip(
    drag(
      '',
      (x, p) => {
        size = widths[Math.min(7, Math.floor(x * 8))]
        paint()
      },
      { image, w: 4, x: (widths.indexOf(size) + 0.5) / 8 },
    ),
    btn(erase ? 'Brush' : 'Erase', () => change(() => (erase = !erase))),
    btn('Undo', () =>
      change(() => {
        if (paths.length) redo.push(paths.pop())
      }),
    ),
    btn('Redo', () =>
      change(() => {
        if (redo.length) paths.push(redo.pop())
      }),
    ),
    btn('Layers', layerBar),
    btn(mirror ? 'Mirror ✓' : 'Mirror', () => change(() => (mirror = !mirror))),
    btn(straight ? 'Line ✓' : 'Line', () => change(() => (straight = !straight))),
    btn('PNG', () => $('png').click()),
  )
}
function layerBar() {
  function refresh(fn) {
    fn()
    redo = []
    paint()
    layerBar()
  }
  const l = layers[layer]
  const thumb = picture(140, 72, (g) => {
    g.fillStyle = paper
    g.fillRect(0, 0, 140, 72)
    g.drawImage(renderLayer(l), 0, 0, 140, 72)
  })
  strip(
    btn('Brush', drawBar),
    btn('‹', () => refresh(() => (layer = (layer + layers.length - 1) % layers.length))),
    btn('', () => {}, { image: thumb, w: 0.65 }),
    btn((l.show ? '◉ ' : '○ ') + (layer + 1), () => refresh(() => (l.show = !l.show))),
    btn('›', () => refresh(() => (layer = (layer + 1) % layers.length))),
    btn('New', () => refresh(() => (layer = layers.push({ show: true, paths: [] }) - 1))),
    btn('Clone', () => refresh(() => (layer = layers.push(JSON.parse(JSON.stringify(l))) - 1))),
    btn('Raise', () =>
      refresh(() => {
        if (layer < layers.length - 1) {
          layers.splice(layer, 1)
          layers.splice(++layer, 0, l)
        }
      }),
    ),
    btn('Lower', () =>
      refresh(() => {
        if (layer > 0) {
          layers.splice(layer, 1)
          layers.splice(--layer, 0, l)
        }
      }),
    ),
  )
}
let movie = '',
  videoTime = 0,
  cuts = [],
  fps = 30
function videoTool() {
  content.innerHTML =
    '<div class="line"><h1>Frame desk</h1><input type=file id=file accept="video/*"><label>Frames per second <input type=number min=1 max=240 step=.001 id=fps></label><small id=position></small></div><video controls id=video playsinline></video><p>Choose a local video. Set its exact frame rate for constant-rate material. Use Edits to mark and revisit cut positions.</p>'
  let v = $('video')
  $('fps').value = fps
  $('fps').onchange = (e) => (fps = Math.max(1, Math.min(240, +e.target.value || 30)))
  $('file').onchange = (e) => {
    let file = e.target.files[0]
    if (!file) return
    if (movie) URL.revokeObjectURL(movie)
    movie = URL.createObjectURL(file)
    cuts = []
    videoTime = 0
    v.src = movie
  }
  v.onloadedmetadata = () => {
    v.currentTime = videoTime
    transport()
  }
  v.onplaying =
    v.onpause =
    v.onended =
      () => {
        if (mode === 'Video' && v.isConnected) transport()
      }
  let lastTime = -1
  v.ontimeupdate = () => {
    if (mode !== 'Video' || !v.isConnected || !Number.isFinite(v.duration) || v.duration <= 0) return
    const left = Math.ceil(v.duration - v.currentTime)
    text('position', 'Frame ' + Math.round(v.currentTime * fps) + ' · −' + timeLabel(left))
    if (options.mediaSeek !== false && lastTime !== left) {
      updateProgress('seek', '−' + timeLabel(left), v.currentTime / v.duration)
      lastTime = left
    }
  }
  if (movie) v.src = movie
  transport()
}
function transport() {
  let v = $('video'),
    lastSeek = v.currentTime,
    last = 0
  if (!v.src || !Number.isFinite(v.duration) || v.duration <= 0)
    return strip(btn('Choose video on Mac', () => $('file').click()))
  function step(n) {
    v.pause()
    v.currentTime = Math.max(0, Math.min(v.duration, (Math.round(v.currentTime * fps) + n) / fps))
  }
  strip(
    btn(v.paused ? '▶ Play' : 'Ⅱ Pause', () =>
      v.paused ? v.play().catch(() => text('msg', 'Cannot play this file')) : v.pause(),
    ),
    options.mediaSeek !== false &&
      drag(
        '−' + timeLabel(Math.ceil(v.duration - v.currentTime)),
        (x, p) => {
          if (p === 0) lastSeek = v.currentTime
          v.currentTime = p === 3 ? lastSeek : Math.max(0, Math.min(v.duration, x * v.duration))
        },
        { x: v.currentTime / v.duration, progressID: 'seek', alt: 'Seek · remaining time', w: 2.5 },
      ),
    btn('−1', () => step(-1)),
    drag('Frame jog', (x, p) => {
      const tick = Math.round(x * options.ticks)
      if (p && p !== 3) step(tick - last)
      last = tick
    }),
    btn('+1', () => step(1)),
    btn('Edits', edits),
    btn('Speed', () => {
      v.playbackRate = v.playbackRate >= 2 ? 0.25 : v.playbackRate * 2
      text('msg', v.playbackRate + '×')
    }),
    btn(v.muted ? 'Unmute' : 'Mute', () => {
      v.muted = !v.muted
      transport()
    }),
    btn('Still', () => {
      const img = picture(v.videoWidth, v.videoHeight, (g) => g.drawImage(v, 0, 0))
      send({ save: 'image', png: img.split(',')[1] })
    }),
  )
}
function edits() {
  const v = $('video')
  function go(t) {
    if (t != null) v.currentTime = t
  }
  strip(
    btn('‹ Jog', transport),
    btn('Mark', () => {
      cuts = [...new Set([...cuts, v.currentTime])].sort((a, b) => a - b)
      edits()
    }),
    btn('Previous', () => go(cuts.filter((t) => t < v.currentTime - 0.001).at(-1))),
    btn('Next', () => go(cuts.find((t) => t > v.currentTime + 0.001))),
    btn(cuts.length + ' cuts', () => send({ copy: cuts.map((t) => t.toFixed(3)).join('\n') })),
    btn('Unmark', () => {
      cuts = cuts.filter((t) => Math.abs(t - v.currentTime) > 0.5 / fps)
      edits()
    }),
  )
}
let deck = [],
  slide = 0,
  questions = [],
  rehearsal = [],
  practice = false,
  started = 0,
  ticker,
  sessionStart = 0,
  questionIndex = 0,
  laser = 0.5
function slides() {
  content.innerHTML =
    '<div class="line"><input id="files" type=file multiple accept="image/*"><button id="full">Present</button><button id="rehearse">Rehearse</button><small id="pace"></small></div><div id="deck"><img id="slide" alt="Load slide images in presentation order"><span hidden id="laser"></span></div>'
  $('files').onchange = async (e) => {
    const files = Array.from(e.target.files).sort((a, b) =>
      a.name.localeCompare(b.name, undefined, { numeric: true }),
    )
    if (!files.length) return
    for (const a of deck) URL.revokeObjectURL(a.src)
    deck = []
    questions = []
    rehearsal = []
    slide = 0
    for (const f of files) {
      let img = new Image()
      img.src = URL.createObjectURL(f)
      try {
        await img.decode()
        deck.push(img)
      } catch {}
    }
    if (mode === 'Slides') {
      sessionStart = Date.now()
      started = 0
      showSlide(0)
    }
  }
  blackout = false
  started = 0
  pointerDown = false
  sessionStart = Date.now()
  $('full').onclick = () => {
    if (!deck.length) {
      text('msg', 'Load slide images first.')
      return
    }
    sessionStart = Date.now()
    const deckView = $('deck')
    deckView.tabIndex = 0
    deckView.focus()
    if (deckView.requestFullscreen)
      deckView.requestFullscreen().catch(() => text('msg', 'Use the slide controls to present here.'))
    else document.body.classList.toggle('hide')
    slideBar()
  }
  $('deck').onkeydown = (ev) => {
    if (!deck.length) return
    const key = ev.key
    if (key === 'ArrowRight' || key === ' ' || key === 'PageDown') showSlide(slide + 1)
    else if (key === 'ArrowLeft' || key === 'PageUp') showSlide(slide - 1)
    else if (key === 'Escape') document.body.classList.remove('hide')
    else return
    ev.preventDefault()
  }
  $('rehearse').onclick = () => {
    if (practice && started) rehearsal[slide] = (Date.now() - started) / 1000
    practice = !practice
    sessionStart = Date.now()
    started = 0
    $('rehearse').textContent = practice ? 'Finish rehearsal' : 'Rehearse'
    showSlide(0)
  }
  showSlide(slide)
}
function showSlide(n) {
  if (!deck.length) return strip(btn('Choose slide images on Mac', () => $('files').click()))
  if (practice && started && n !== slide) rehearsal[slide] = (Date.now() - started) / 1000
  slide = Math.min(deck.length - 1, Math.max(0, n))
  started = Date.now()
  $('slide').src = deck[slide].src
  clearInterval(ticker)
  ticker = setInterval(() => {
    if (mode === 'Slides') {
      text('pace', options.presentation !== false ? elapsed() + ' · ' + pace() : pace())
      if (!pointerDown) {
        updateProgress('pace', pace())
        if (options.presentation !== false) updateProgress('elapsed', elapsed())
      }
    }
  }, 1000)
  slideBar()
}
function elapsed() {
  return timeLabel((Date.now() - sessionStart) / 1000)
}
function pace() {
  const sec = (Date.now() - started) / 1000,
    delta = Math.round((rehearsal[slide] || options.pace) - sec)
  return practice ? Math.round(sec) + 's rehearsal' : Math.abs(delta) + (delta >= 0 ? 's left' : 's over')
}
let pointerDown = false,
  blackout = false
function slideBar() {
  const next = deck[slide + 1],
    preview = next ? picture(120, 62, (g) => g.drawImage(next, 0, 0, 120, 62)) : null
  strip(
    btn('‹', () => showSlide(slide - 1), { alt: 'Previous slide' }),
    btn(slide + 1 + ' / ' + deck.length, () => showSlide(0)),
    btn(next ? '' : 'End', () => showSlide(slide + 1), { image: preview, w: 0.64, alt: 'Next slide' }),
    options.presentation !== false &&
      btn(
        elapsed(),
        () => {
          sessionStart = Date.now()
          updateProgress('elapsed', elapsed())
        },
        { progressID: 'elapsed', alt: 'Elapsed presentation time · tap to restart timer' },
      ),
    btn(pace(), () => (started = Date.now()), {
      progressID: 'pace',
      alt: 'Slide pace · tap to restart timer',
    }),
    btn(questions.includes(slide) ? '★' : '☆ Mark', () => {
      questions = questions.includes(slide) ? questions.filter((n) => n !== slide) : [...questions, slide]
      questionIndex = 0
      slideBar()
    }),
    btn('Q · ' + questions.length, () => {
      if (questions.length) showSlide(questions[questionIndex++ % questions.length])
    }),
    drag(
      'Pointer',
      (x, p) => {
        pointerDown = p < 2
        laser = x
        $('laser').hidden = false
        $('laser').style.cssText = 'left:' + x * 98 + '%;top:' + options.pointerY + '%'
      },
      { w: 2, x: laser },
    ),
    btn('Hide', () => ($('laser').hidden = true)),
    btn(blackout ? 'Reveal' : 'Black', () => {
      blackout = !blackout
      $('slide').style.visibility = blackout ? 'hidden' : 'visible'
      $('laser').hidden = true
      slideBar()
    }),
  )
}
send('ready')
