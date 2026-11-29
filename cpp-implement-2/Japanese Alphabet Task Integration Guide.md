# Japanese Alphabet Task: Integration Guide

*A step-by-step guide for adding a "draw the kana" task to WordLock (cpp-implement-2). Written for a beginner: every step says which file to open, what to paste, and how to check it worked.*

## 1. What you are building

One new task screen. The app shows one hiragana at a time. The user traces it on a canvas, every stroke is scored the moment the mouse is released, and pressing **Enter** finishes the task once the score is **70% or more**.

```text
countdown ends -> ShowMainWindow() -> GetNextTaskType() returns Alphabet
  -> alphabet.html loads -> app.call('kana:getRandom')
  -> C++ picks a non-ignored kana from SQLite (least practised first, with randomness)
  -> user draws, JS scores every stroke
  -> Enter + score >= 70 -> app.call('kana:correct') -> app.exitTask() -> countdown
```

## 2. Design decisions (and why)

1. **The canvas lives in the WebView, not in C++.** A browser canvas is anti-aliased, DPI-aware (`devicePixelRatio`) and GPU accelerated, so the blur and lag we had with Tkinter disappear. It also reads your theme CSS variables, so all 10 themes work for free.
2. **Stroke data lives in the database** as KanjiVG SVG paths, generated once by a script. The page never needs internet.
3. **`id` = Unicode code point** (あ = 12354). Ids never depend on insert order, and katakana or kanji can never collide with hiragana.
4. **One character per row**, enforced by `CHECK (length(glyph) = 1)`. A `script` column (`hiragana`, `katakana`, `kanji`) lets the same table hold everything later.
5. **The counter reuses `word_show_progress`** with `language = 'kana'`. No new counter table.
6. **Even but random:** `ORDER BY show_count + random() * 1.5`. A kana can only win if it was practised at most 1 time more than the least practised kana. Inside that window the pick is random.
7. **Wrong strokes are rejected** (erased with a red flash), like the Python version. This keeps stroke order aligned with the reference.
8. **Score** = 70% stroke accuracy + 30% whole-shape overlap. Pass mark is 70.
9. **No separate info page.** Romaji and the example word stay on screen while drawing, so the user always knows what character this is.

## 3. Extras I designed for you

- A Settings toggle "Japanese alphabet" (default on).
- A Guide toggle (key `G`) for the ghost outline. Numbered badges always stay.
- The next stroke is highlighted; finished badges turn green.
- Shake + red flash on a wrong stroke, with the reason (wrong direction or off shape).
- Keyboard: `Enter` finish, `Backspace` or `Ctrl+Z` undo, `Delete` clear, `G` guide.
- Safety net: if every kana is ignored (or the DB is unavailable) the page says so and Enter exits, so the user is never locked in.
- Buttons never keep focus, so pressing Enter cannot accidentally re-click "Undo".
- The seed script is repeatable (upsert), so fixing a typo later is just a re-run.

## 4. Before you start

I could not see these files: `app.h`, `config.h`, your build file (CMake or vcxproj), `settings.js`, `ignoreWordsUI.js`, `english.js`. I assumed the names `TaskType`, `TaskSettings`, `IgnoreWords` and `extern` constants. Adjust to what you really have.

**Golden trick:** search the whole project for each of `dumbbellWorkout`, `TaskType::Dumbbell`, `kDumbbellHtml`, `kDefaultDumbbellTask`. Every hit needs a sibling for the alphabet task. If you do this, you will not forget a file.

Two facts about your app that matter:

- Pages are served **flat** from the exe folder (`https://app/alphabet.html`). That is why `english.html` can say `href="ui.css"`. Copy the new files the same way your build copies the others.
- `HandleHostMessage` reads ids through `TryGetStringField`, so JS must send ids **as strings**: `{ idValue: String(id) }`.

Names used in this guide:

| Thing | Name |
| --- | --- |
| Task enum | `TaskType::Alphabet` |
| Setting key | `japaneseAlphabet` |
| Page | `alphabet.html` |
| Table | `kana_character` |
| Messages | `kana:getRandom`, `kana:get`, `kana:correct` |
| Ignore list key | `kana` |

## Step 1. Generate the seed data (46 hiragana)

Stroke shapes come from **KanjiVG** (license CC BY-SA 3.0, so add a credit line in your README). Create `tools/build_kana_seed.py` and run it **once** with internet:

```python
"""Run once:  python tools/build_kana_seed.py   (needs internet)
Writes src/kana_seed_data.cpp. Fields: glyph romaji example reading meaning (_ = space)."""
import re, urllib.request

URL = "https://raw.githubusercontent.com/KanjiVG/kanjivg/master/kanji/{:05x}.svg"
ROWS = """
あ a ありがとう arigatou thank_you
い i いぬ inu dog
う u うみ umi sea
え e えき eki station
お o おちゃ ocha tea
か ka かさ kasa umbrella
き ki きのこ kinoko mushroom
く ku くるま kuruma car
け ke けしき keshiki scenery
こ ko こども kodomo child
さ sa さくら sakura cherry_blossom
し shi しお shio salt
す su すし sushi sushi
せ se せんせい sensei teacher
そ so そら sora sky
た ta たまご tamago egg
ち chi ちず chizu map
つ tsu つくえ tsukue desk
て te てがみ tegami letter
と to ともだち tomodachi friend
な na なつ natsu summer
に ni にく niku meat
ぬ nu ぬの nuno cloth
ね ne ねこ neko cat
の no のり nori seaweed
は ha はな hana flower
ひ hi ひかり hikari light
ふ fu ふゆ fuyu winter
へ he へや heya room
ほ ho ほし hoshi star
ま ma まど mado window
み mi みず mizu water
む mu むし mushi insect
め me めがね megane glasses
も mo もり mori forest
や ya やま yama mountain
ゆ yu ゆき yuki snow
よ yo よる yoru night
ら ra らくだ rakuda camel
り ri りんご ringo apple
る ru るす rusu away_from_home
れ re れもん remon lemon
ろ ro ろうそく rousoku candle
わ wa わに wani crocodile
を wo ほんを_よむ hon_o_yomu read_a_book
ん n ほん hon book
"""

def strokes(ch):
    svg = urllib.request.urlopen(URL.format(ord(ch))).read().decode("utf-8")
    return re.findall(r'<path[^>]*\sd="([^"]+)"', svg)   # document order = stroke order

out = ['// GENERATED by tools/build_kana_seed.py. Do not edit by hand.',
       '#include "kana_seed.h"', '#include <iterator>', 'namespace wordlock {',
       'const KanaSeedRow kKanaSeed[] = {']
rows = ROWS.strip().splitlines()
for row in rows:
    g, ro, ex, rd, me = (x.replace("_", " ") for x in row.split())
    s = strokes(g)
    js = "[" + ",".join('"%s"' % d for d in s) + "]"
    out.append('  {%d, "hiragana", "%s", "%s", "%s", "%s", "%s", %d, R"JSON(%s)JSON"},'
               % (ord(g), g, ro, ex, rd, me, len(s), js))
out += ['};', 'const std::size_t kKanaSeedCount = std::size(kKanaSeed);',
        '}  // namespace wordlock', '']
open("src/kana_seed_data.cpp", "w", encoding="utf-8").write("\n".join(out))
print("wrote", len(rows), "rows")
```

Then create the hand-written header `src/kana_seed.h`:

```cpp
#pragma once
#include <cstddef>
namespace wordlock {
struct KanaSeedRow {
    int id; const char* script; const char* glyph; const char* romaji;
    const char* example; const char* reading; const char* meaning;
    int strokeCount; const char* strokes;   // strokes = JSON array of SVG path strings
};
extern const KanaSeedRow kKanaSeed[];
extern const std::size_t kKanaSeedCount;
}  // namespace wordlock
```

**Check it worked:** the script prints `wrote 46 rows`, and `src/kana_seed_data.cpp` has 46 lines each containing `R"JSON(["M`. Add both `.cpp` files to your build. Your `database_init.cpp` already contains Japanese text, so UTF-8 source handling (`/utf-8`) is already on.

## Step 2. Create the table and seed it

In `database_init.cpp`, next to the other `CREATE TABLE` calls:

```cpp
ExecuteSql("CREATE TABLE IF NOT EXISTS kana_character ("
           "id INTEGER PRIMARY KEY, "   // Unicode code point
           "script TEXT NOT NULL CHECK (script IN ('hiragana','katakana','kanji')), "
           "glyph TEXT NOT NULL UNIQUE CHECK (length(glyph) = 1), "
           "romaji TEXT NOT NULL, "
           "example_word TEXT NOT NULL DEFAULT '', "
           "example_reading TEXT NOT NULL DEFAULT '', "
           "example_meaning TEXT NOT NULL DEFAULT '', "
           "stroke_count INTEGER NOT NULL, "
           "strokes TEXT NOT NULL DEFAULT '[]')");
ExecuteSql("CREATE INDEX IF NOT EXISTS idx_kana_script ON kana_character(script)");
```

At the end of `InitializeDatabase()`, just before `SeedTestData();`, add `SeedKanaData();`.

Create `src/database_kana.cpp`:

```cpp
#include "app.h"
#include "kana_seed.h"

namespace wordlock {

void SeedKanaData() {
    if (g_db == nullptr) return;
    ExecuteSql("BEGIN");   // one transaction = fast
    sqlite3_stmt* st = nullptr;
    const char* sql =
        "INSERT INTO kana_character (id, script, glyph, romaji, example_word, "
        "example_reading, example_meaning, stroke_count, strokes) "
        "VALUES (?,?,?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET "
        "romaji=excluded.romaji, example_word=excluded.example_word, "
        "example_reading=excluded.example_reading, example_meaning=excluded.example_meaning, "
        "stroke_count=excluded.stroke_count, strokes=excluded.strokes";
    if (sqlite3_prepare_v2(g_db, sql, -1, &st, nullptr) == SQLITE_OK) {
        for (std::size_t i = 0; i < kKanaSeedCount; ++i) {
            const KanaSeedRow& r = kKanaSeed[i];
            sqlite3_reset(st);
            sqlite3_bind_int(st, 1, r.id);
            sqlite3_bind_text(st, 2, r.script, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 3, r.glyph, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 4, r.romaji, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 5, r.example, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 6, r.reading, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 7, r.meaning, -1, SQLITE_STATIC);
            sqlite3_bind_int(st, 8, r.strokeCount);
            sqlite3_bind_text(st, 9, r.strokes, -1, SQLITE_STATIC);
            sqlite3_step(st);
        }
        sqlite3_finalize(st);
    }
    ExecuteSql("COMMIT");
}

}  // namespace wordlock
```

Because of the upsert, running the app again after you fix the seed updates rows without touching `word_show_progress`. **Never delete kana rows**; only add new ones.

**Check it worked:** run the app once, open `%USERPROFILE%\pomodoro_lock_cpp\pomodoro_lock_cpp.db` in *DB Browser for SQLite*. `SELECT COUNT(*) FROM kana_character;` must return 46.

## Step 3. Queries (pick a kana, evenly but randomly)

Create `src/kana_queries.cpp`:

```cpp
#include "app.h"

namespace wordlock {

std::wstring GetRandomKanaJson(const std::wstring& script) {
    std::vector<std::string> params{WideToUtf8(script.empty() ? L"hiragana" : script)};
    std::string sql =
        "SELECT k.* FROM kana_character k "
        "LEFT JOIN word_show_progress p ON p.language='kana' AND p.word_id=k.id "
        "WHERE k.script = ?";
    const auto& ignored = g_settings.ignoreWords.kana;
    if (!ignored.empty()) {
        sql += " AND k.glyph NOT IN (";
        for (std::size_t i = 0; i < ignored.size(); ++i) {
            sql += (i == 0 ? "?" : ",?");
            params.push_back(WideToUtf8(ignored[i]));
        }
        sql += ")";
    }
    // Fewest shows first, but a random 0..1.5 bonus lets near-ties swap places.
    sql += " ORDER BY COALESCE(p.show_count,0) + (ABS(RANDOM() % 1000) / 1000.0) * 1.5 ASC LIMIT 1";
    return QueryRowJson(sql, params, {"strokes"});   // "strokes" is already JSON
}

std::wstring GetKanaJson(int id) {
    return QueryRowJson("SELECT * FROM kana_character WHERE id = ?", {std::to_string(id)}, {"strokes"});
}

}  // namespace wordlock
```

**How the randomness works:** with show counts `[2, 2, 3, 5]`, the kana with 5 shows can never beat the kana with 2 (5 > 2 + 1.5), so it is skipped until the others catch up. The three others can all appear. No kana ever gets more than 2 shows ahead of the least practised one.

Declare in `app.h`:

```cpp
void SeedKanaData();
std::wstring GetRandomKanaJson(const std::wstring& script);
std::wstring GetKanaJson(int id);
```

Add `database_kana.cpp` and `kana_queries.cpp` to your build.

## Step 4. Host messages

In `host_message_content.cpp`, add three branches inside `HandleContentMessage` (before the final `else`):

```cpp
} else if (type == L"kana:getRandom") {
    std::wstring script;
    TryGetStringField(message, L"script", script);   // optional, defaults to hiragana
    reply(GetRandomKanaJson(script));
} else if (type == L"kana:get") {
    reply(GetKanaJson(number));
} else if (type == L"kana:correct") {
    RecordWordShow("kana", number);
    reply(LR"({"ok":true})");
```

In `database_progress.cpp`, `RecordWordShow` currently turns every unknown language into `english`. Replace the `value` line:

```cpp
const char* value = language == "japanese" ? "japanese"
                  : language == "kana" ? "kana" : "english";
```

If `kana:getRandom` finds nothing (everything ignored), `QueryRowJson` returns `null`, and the page handles it.

## Step 5. Register the task and its setting

Use the golden trick (search `Dumbbell`). The edits, one per file:

```cpp
// config/paths.cpp (+ extern in config.h)
const wchar_t kAlphabetHtml[] = L"alphabet.html";
// config/theme.cpp (+ extern in config.h)
const bool kDefaultAlphabetTask = true;
// app.h
enum class TaskType { English, Mcq, Japanese, Dumbbell, Alphabet };   // add Alphabet
// inside TaskSettings: bool japaneseAlphabet = kDefaultAlphabetTask;
// countdown.cpp, TaskAsset()
case TaskType::Alphabet: return kAlphabetHtml;
// task_next.cpp, GetNextTaskType()
if (g_settings.tasks.japaneseAlphabet) enabled.push_back(TaskType::Alphabet);
// settings_store.cpp, LoadSettings()
g_settings.tasks.japaneseAlphabet = TryGetBoolField(json, L"japaneseAlphabet", kDefaultAlphabetTask);
// settings_store.cpp, SaveSettings() (next to the other tasks)
json += LR"(  "japaneseAlphabet": )" + std::wstring(BoolLiteral(g_settings.tasks.japaneseAlphabet)) + L",\n";
// settings_apply.cpp, ApplySettingsFromJson()
g_settings.tasks.japaneseAlphabet = TryGetBoolField(values, L"japaneseAlphabet", g_settings.tasks.japaneseAlphabet);
// settings_data.cpp, BuildSettingsDataJson()
json += LR"(,"japaneseAlphabet":)" + std::wstring(BoolLiteral(g_settings.tasks.japaneseAlphabet));
```

In `settings.html`, copy one task row (for example the Dumbbell row) inside the Tasks section and change the ids and text:

```html
<div class="row">
  <div class="row__text">
    <label for="japaneseAlphabet">Japanese alphabet</label>
    <small>Draw one hiragana, stroke by stroke</small>
  </div>
  <label class="switch">
    <input type="checkbox" id="japaneseAlphabet" checked>
    <span class="switch__track"><span class="switch__thumb"></span></span>
  </label>
</div>
```

In `settings.js`, search `dumbbellWorkout` and add `japaneseAlphabet` everywhere it appears (reading the checkbox, filling it from `settings:get`, and sending it in `settings:set` / `settings:confirm`).

**Check it worked:** Settings shows the new switch, and after Confirm, `settings.json` contains `"japaneseAlphabet": true`.

## Step 6. Ignore list: a third tab

**C++ side.**

```cpp
// app.h, inside struct IgnoreWords
std::vector<std::wstring> kana;
// app.h, declaration
std::vector<std::wstring> ParseIgnoreKana(const std::wstring& value);
```

```cpp
// ignore_words.cpp
std::vector<std::wstring> ParseIgnoreKana(const std::wstring& value) {
    // Same rules as Japanese words: one line, commas, Japanese script only...
    std::vector<std::wstring> words = ParseIgnoreWords(value, true);
    for (const std::wstring& w : words) {
        // ...plus exactly one character per entry.
        if (w.size() != 1) throw std::runtime_error("invalid ignore words");
    }
    return words;
}
```

In `host_message_ignore.cpp`:

```cpp
// ignoreWords:get and the success reply of ignoreWords:save: append
//   + LR"(,"kana":)" + JsonStringArray(g_settings.ignoreWords.kana)
// ignoreWords:save: read and parse the third string
std::wstring kanaText;
TryGetStringField(message, L"kana", kanaText);
words.kana = ParseIgnoreKana(kanaText);   // next to the english/japanese lines
```

In `settings_store.cpp` and `settings_data.cpp`, mirror the `japanese` list:

```cpp
// LoadSettings()
if (TryGetStringArrayField(json, L"kana", words)) g_settings.ignoreWords.kana = words;
// SaveSettings(): the japanese line must now end with ",\n", then add
json += L"    \"kana\": " + JsonStringArray(g_settings.ignoreWords.kana) + L"\n";
// BuildSettingsDataJson(): inside the ignoreWords object add
//   + LR"(,"kana":)" + JsonStringArray(g_settings.ignoreWords.kana)
```

**HTML/JS side.** In `ignoreWords.html` add a third tab button, and extend the hint:

```html
<button type="button" class="tab" id="tabKana" role="tab" aria-selected="false">Alphabet</button>
<!-- hint line: --> Alphabet: <code>あ, い, う</code> (one character per entry)
```

In `ignoreWordsUI.js`, search `japanese` and `tabJapanese`, and copy every place for `kana` / `tabKana`: the tab click handler, the string kept in memory, loading it from `ignoreWords:get`, and sending it as `kana` in `ignoreWords:save`. The error text stays the same ("can't save ignore words").

**Check it worked:** type `あ, い` in the Alphabet tab, Save, reopen: the values are still there. Type `ab` or `ああ`: you get the error.

## Step 7. The page (front end)

Create five files in `src/alphabet/`. They all end up flat next to the exe, like `english.html`.

### 7.1 `alphabet.html`

It reuses your shared classes (`ui-screen`, `ui-kicker`, `ui-chip`, `ui-panel`, `ui-btn`, `ui-keycap`), so it matches the other tasks in every theme.

```html
<!DOCTYPE html>
<html lang="en" data-loading>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Japanese Alphabet</title>
  <link rel="stylesheet" href="ui.css">
  <link rel="stylesheet" href="themes.css">
  <link rel="stylesheet" href="alphabet.css">
</head>
<body class="ui-screen">
  <p class="ui-kicker">Draw this character</p>
  <div class="flex flex-wrap justify-center gap-2">
    <span class="ui-chip">romaji <b id="romaji"></b></span>
    <span class="ui-chip">example <b id="example"></b></span>
  </div>
  <div id="pad-wrap" class="ui-panel ui-pad-wrap">
    <canvas id="pad" class="ui-pad" aria-label="Drawing area"></canvas>
  </div>
  <p id="feedback" class="ui-feedback" role="status"></p>
  <div class="flex flex-wrap items-center justify-center gap-2">
    <button id="undo" type="button" class="ui-btn ui-btn--sm">Undo last stroke</button>
    <button id="clear" type="button" class="ui-btn ui-btn--sm">Clear</button>
    <button id="guide" type="button" class="ui-btn ui-btn--sm">Guide: on</button>
    <span id="score-chip" class="ui-chip">score <b id="score">0%</b></span>
  </div>
  <p class="ui-hint">Press <span class="ui-keycap">Enter</span> to finish when the score is 70% or more</p>
  <script src="kana-score.js"></script>
  <script src="kana-pad.js"></script>
  <script src="alphabet.js"></script>
</body>
</html>
```

### 7.2 `alphabet.css`

```css
body.ui-screen { gap: 0.9rem; padding: 1rem 1.5rem; }
.ui-pad-wrap { padding: 0.5rem; line-height: 0; }
.ui-pad { display: block; width: min(52vh, 90vw); aspect-ratio: 1 / 1; touch-action: none; cursor: crosshair; }
.ui-chip[data-state="ok"] b { color: var(--c-ok); }
.ui-chip[data-state="bad"] b { color: var(--c-bad); }
.ui-pad.is-shaking { animation: ui-shake 0.28s; }
@keyframes ui-shake { 25% { transform: translateX(-6px); } 75% { transform: translateX(6px); } }
```

The green border when the score passes comes for free from the existing `.ui-panel.is-done` rule in `ui.css`.

### 7.3 `kana-score.js` (geometry and scoring)

All points live in KanjiVG space (0 to 109), so screen size never matters. This is the Python algorithm ported to JavaScript.

```js
(function () {
  'use strict';
  const BOX = 109, N = 32;
  const GATE = 0.12;   // stroke accepted if mean distance <= 12% of the box
  const D_MAX = 0.20;  // distance worth 0 points (0.06 -> 70 points)
  const PASS = 70;

  // Hidden <svg> so getPointAtLength works on any path string.
  const NS = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(NS, 'svg');
  const probe = document.createElementNS(NS, 'path');
  svg.setAttribute('width', '0'); svg.setAttribute('height', '0');
  svg.style.position = 'absolute';
  svg.appendChild(probe);
  document.body.appendChild(svg);

  function samplePath(d, n) {
    probe.setAttribute('d', d);
    const len = probe.getTotalLength(), out = [];
    for (let i = 0; i < n; i++) {
      const p = probe.getPointAtLength(len * i / (n - 1));
      out.push({ x: p.x, y: p.y });
    }
    return out;
  }

  function resample(pts, n) {          // n evenly spaced points along a polyline
    const dist = [0];
    for (let i = 1; i < pts.length; i++) {
      dist.push(dist[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y));
    }
    const total = dist[dist.length - 1], out = [];
    if (total === 0) { for (let k = 0; k < n; k++) out.push({ x: pts[0].x, y: pts[0].y }); return out; }
    let j = 0;
    for (let k = 0; k < n; k++) {
      const t = total * k / (n - 1);
      while (j < dist.length - 2 && dist[j + 1] < t) j++;
      const u = (t - dist[j]) / ((dist[j + 1] - dist[j]) || 1);
      out.push({ x: pts[j].x + (pts[j + 1].x - pts[j].x) * u, y: pts[j].y + (pts[j + 1].y - pts[j].y) * u });
    }
    return out;
  }

  function chaikin(pts, iters) {       // corner cutting; first and last point stay fixed
    for (let it = 0; it < iters && pts.length > 2; it++) {
      const out = [pts[0]];
      for (let i = 0; i < pts.length - 1; i++) {
        const a = pts[i], b = pts[i + 1];
        out.push({ x: 0.75 * a.x + 0.25 * b.x, y: 0.75 * a.y + 0.25 * b.y },
                 { x: 0.25 * a.x + 0.75 * b.x, y: 0.25 * a.y + 0.75 * b.y });
      }
      out.push(pts[pts.length - 1]);
      pts = out;
    }
    return pts;
  }

  function smooth(raw) {               // called by the pad when the mouse is released
    let len = 0;
    for (let i = 1; i < raw.length; i++) len += Math.hypot(raw[i].x - raw[i - 1].x, raw[i].y - raw[i - 1].y);
    return chaikin(resample(raw, Math.max(8, Math.min(120, Math.round(len)))), 2);
  }

  const meanDist = (a, b) => a.reduce((s, p, i) => s + Math.hypot(p.x - b[i].x, p.y - b[i].y), 0) / a.length / BOX;
  const toScore = (d) => Math.round(100 * Math.max(0, 1 - d / D_MAX));

  function checkStroke(user, refPts) {
    const u = resample(user, N), r = resample(refPts, N);
    const d = meanDist(u, r), dRev = meanDist(u.slice().reverse(), r);
    return { ok: d <= GATE, reversed: d > GATE && dRev <= GATE, score: toScore(d) };
  }

  function mask(strokes, width, res) { // alpha channel of the strokes drawn at res x res
    const c = document.createElement('canvas');
    c.width = c.height = res;
    const g = c.getContext('2d', { willReadFrequently: true }), k = res / BOX;
    g.lineCap = g.lineJoin = 'round'; g.lineWidth = width * k;
    strokes.forEach((s) => {
      g.beginPath();
      s.forEach((p, i) => (i ? g.lineTo(p.x * k, p.y * k) : g.moveTo(p.x * k, p.y * k)));
      g.stroke();
    });
    return g.getImageData(0, 0, res, res).data;
  }

  function overlap(user, ref) {        // thin vs thick masks replace the dilation code
    const R = 128, rt = mask(ref, 3, R), ut = mask(user, 3, R), rk = mask(ref, 9, R), uk = mask(user, 9, R);
    let refN = 0, refHit = 0, usrN = 0, usrHit = 0;
    for (let i = 3; i < rt.length; i += 4) {
      if (rt[i]) { refN++; if (uk[i]) refHit++; }
      if (ut[i]) { usrN++; if (rk[i]) usrHit++; }
    }
    const cov = refN ? refHit / refN : 0, pre = usrN ? usrHit / usrN : 0;
    return { f1: cov + pre ? 2 * cov * pre / (cov + pre) : 0 };
  }

  function total(scores, ov) {         // 70% stroke accuracy + 30% overall shape
    const avg = scores.reduce((a, b) => a + b, 0) / scores.length;
    return Math.round(0.7 * avg + 30 * ov.f1);
  }

  window.KanaScore = { BOX, PASS, samplePath, smooth, checkStroke, overlap, total };
})();
```

### 7.4 `kana-pad.js` (smooth drawing surface)

Smoothness comes from three things: a low-pass filter on mouse points (`FILTER`), quadratic curves through midpoints while drawing, and Chaikin smoothing on release. DPI sharpness comes from sizing the canvas by `devicePixelRatio` and drawing in box units.

```js
(function () {
  'use strict';
  const BOX = window.KanaScore.BOX;
  const PEN = 1.7, GHOST = 3.6;        // line widths in box units
  const FILTER = 0.5, MIN_STEP = 0.3;  // 1 = raw mouse; lower = smoother but laggier

  class KanaPad {
    constructor(canvas, onStroke) {
      this.cv = canvas; this.g = canvas.getContext('2d'); this.onStroke = onStroke;
      this.ref = []; this.strokes = []; this.cur = null; this.rejected = null;
      this.guide = true; this.raf = 0; this.k = 1;
      this.restyle(false);
      new ResizeObserver(() => this.resize()).observe(canvas);
      window.addEventListener('resize', () => this.resize());
      canvas.addEventListener('pointerdown', (e) => this.down(e));
      canvas.addEventListener('pointermove', (e) => this.move(e));
      canvas.addEventListener('pointerup', (e) => this.up(e));
      canvas.addEventListener('pointercancel', () => { this.cur = null; this.schedule(); });
    }

    setReference(paths) {               // array of SVG path strings from the DB
      this.ref = paths.map((d) => ({ path: new Path2D(d), pts: window.KanaScore.samplePath(d, 100) }));
      this.resize();
    }
    restyle(redraw = true) {             // re-read theme colors (call on theme:changed)
      const cs = getComputedStyle(document.documentElement);
      const v = (n, d) => cs.getPropertyValue(n).trim() || d;
      this.pal = { ink: v('--c-ink', '#111'), muted: v('--c-muted', '#888'), accent: v('--c-accent', '#2563eb'),
        ok: v('--c-ok', '#16a34a'), bad: v('--c-bad', '#dc2626'), surface: v('--c-surface', '#fff'),
        font: v('--font-display', 'sans-serif') };
      if (redraw) this.schedule();
    }
    resize() {
      const r = this.cv.getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
      this.cv.width = Math.round(r.width * dpr);
      this.cv.height = Math.round(r.height * dpr);
      this.k = this.cv.width / BOX;
      this.schedule();
    }
    point(e) {
      const r = this.cv.getBoundingClientRect();
      return { x: (e.clientX - r.left) * BOX / r.width, y: (e.clientY - r.top) * BOX / r.height };
    }

    down(e) {
      if (e.button !== 0) return;
      this.cv.setPointerCapture(e.pointerId);
      this.cur = [this.point(e)]; this.rejected = null; this.schedule();
    }
    move(e) {
      if (!this.cur) return;
      const events = e.getCoalescedEvents ? e.getCoalescedEvents() : [e];
      for (const ev of (events.length ? events : [e])) {
        const p = this.point(ev), l = this.cur[this.cur.length - 1];
        const f = { x: l.x + FILTER * (p.x - l.x), y: l.y + FILTER * (p.y - l.y) };
        if (Math.hypot(f.x - l.x, f.y - l.y) >= MIN_STEP) this.cur.push(f);
      }
      this.schedule();
    }
    up(e) {
      if (!this.cur) return;
      const raw = this.cur.concat([this.point(e)]);   // snap the end to the release point
      this.cur = null;
      if (raw.length >= 3) {
        const pts = window.KanaScore.smooth(raw);
        if (this.onStroke(pts)) this.strokes.push(pts);
        else this.rejected = { pts, t: performance.now() };
      }
      this.schedule();
    }
    undo() { this.strokes.pop(); this.schedule(); }
    clear() { this.strokes = []; this.rejected = null; this.schedule(); }
    setGuide(on) { this.guide = on; this.schedule(); }

    schedule() {
      if (this.raf) return;
      this.raf = requestAnimationFrame(() => {
        this.raf = 0; this.draw();
        if (this.rejected && performance.now() - this.rejected.t < 450) this.schedule();
      });
    }
    trace(pts) {                          // smooth curve through midpoints
      const g = this.g;
      g.beginPath(); g.moveTo(pts[0].x, pts[0].y);
      for (let i = 1; i < pts.length - 1; i++) {
        g.quadraticCurveTo(pts[i].x, pts[i].y, (pts[i].x + pts[i + 1].x) / 2, (pts[i].y + pts[i + 1].y) / 2);
      }
      g.lineTo(pts[pts.length - 1].x, pts[pts.length - 1].y);
      g.stroke();
    }
    badge(p, n, color) {                 // numbered circle at the start of a stroke
      const g = this.g, x = p.x - 3.4, y = p.y - 3.4;
      g.beginPath(); g.arc(x, y, 2.7, 0, Math.PI * 2); g.fillStyle = color; g.fill();
      g.fillStyle = this.pal.surface; g.font = '700 3.5px ' + this.pal.font;
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(String(n), x, y + 0.2);
    }
    draw() {
      const g = this.g, P = this.pal, next = this.strokes.length;
      g.setTransform(1, 0, 0, 1, 0, 0);
      g.clearRect(0, 0, this.cv.width, this.cv.height);   // transparent: the theme shows through
      g.setTransform(this.k, 0, 0, this.k, 0, 0);
      g.lineCap = 'round'; g.lineJoin = 'round';
      if (this.guide) {
        g.lineWidth = GHOST;
        this.ref.forEach((s, i) => {
          g.globalAlpha = i === next ? 0.5 : 0.2;
          g.strokeStyle = i === next ? P.accent : P.muted;
          g.stroke(s.path);
        });
        g.globalAlpha = 1;
      }
      this.ref.forEach((s, i) => this.badge(s.pts[0], i + 1, i < next ? P.ok : i === next ? P.accent : P.muted));
      g.lineWidth = PEN; g.strokeStyle = P.ink;
      this.strokes.forEach((s) => this.trace(s));
      if (this.cur && this.cur.length > 1) this.trace(this.cur);
      if (this.rejected) {
        g.globalAlpha = Math.max(0, 1 - (performance.now() - this.rejected.t) / 450);
        g.strokeStyle = P.bad; this.trace(this.rejected.pts); g.globalAlpha = 1;
      }
    }
  }
  window.KanaPad = KanaPad;
})();
```

Why ghost uses `--c-muted` at low alpha and not `--c-line`: in the Glass theme `--c-line` is nearly white and the ghost would vanish.

### 7.5 `alphabet.js` (page controller)

```js
(function () {
  'use strict';
  const $ = (id) => document.getElementById(id);
  const S = window.KanaScore;
  let kana = null, pad = null, scores = [], finalScore = null, leaving = false;

  function say(text, state) {
    const el = $('feedback');
    el.textContent = text;
    if (state) el.dataset.state = state; else delete el.dataset.state;
  }

  function refresh(msg, state) {        // updates score chip, green border and message
    const avg = scores.length ? Math.round(scores.reduce((a, b) => a + b, 0) / scores.length) : 0;
    const shown = finalScore !== null ? finalScore : avg;
    $('score').textContent = shown + '%';
    if (scores.length) $('score-chip').dataset.state = shown >= S.PASS ? 'ok' : 'bad';
    else delete $('score-chip').dataset.state;
    $('pad-wrap').classList.toggle('is-done', finalScore !== null && finalScore >= S.PASS);
    say(msg || `Stroke ${scores.length + 1} of ${pad.ref.length}`, state);
  }

  // Called by the pad on mouse release. Return true to keep the stroke.
  function onStroke(pts) {
    const i = scores.length;
    const r = i < pad.ref.length ? S.checkStroke(pts, pad.ref[i].pts) : null;
    if (!r || !r.ok) {
      const cv = $('pad');
      cv.classList.remove('is-shaking'); void cv.offsetWidth; cv.classList.add('is-shaking');
      refresh(!r ? 'All strokes are drawn. Press Enter, or Undo / Clear.'
                 : r.reversed ? `Stroke ${i + 1}: right shape, wrong direction`
                              : `Stroke ${i + 1}: not quite, try again`, 'bad');
      return false;
    }
    scores.push(r.score);
    if (scores.length < pad.ref.length) {
      refresh(`Nice! Now stroke ${scores.length + 1} of ${pad.ref.length}`, 'ok');
      return true;
    }
    const ov = S.overlap(pad.strokes.concat([pts]), pad.ref.map((s) => s.pts));
    finalScore = S.total(scores, ov);
    const pass = finalScore >= S.PASS;
    refresh(pass ? `Great! ${finalScore}%. Press Enter to finish`
                 : `${finalScore}%: you need ${S.PASS}%. Press Clear and try again`, pass ? 'ok' : 'bad');
    return true;
  }

  function undo() { if (!pad || !scores.length) return; pad.undo(); scores.pop(); finalScore = null; refresh(); }
  function clearAll() { if (!pad) return; pad.clear(); scores = []; finalScore = null; refresh(); }
  function toggleGuide() {
    if (!pad) return;
    pad.setGuide(!pad.guide);
    $('guide').textContent = 'Guide: ' + (pad.guide ? 'on' : 'off');
  }

  async function finish() {
    if (leaving) return;
    if (kana) {
      if (finalScore === null) { refresh('Finish all strokes first', 'bad'); return; }
      if (finalScore < S.PASS) { refresh(`${finalScore}%: you need ${S.PASS}%. Press Clear and try again`, 'bad'); return; }
    }
    leaving = true;
    if (kana) { try { await app.call('kana:correct', { idValue: String(kana.id) }); } catch (e) {} }
    app.exitTask();                      // host then shows the countdown
  }

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') { e.preventDefault(); finish(); }
    else if (e.key === 'Backspace' || ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z')) { e.preventDefault(); undo(); }
    else if (e.key === 'Delete') { e.preventDefault(); clearAll(); }
    else if (e.key.toLowerCase() === 'g') toggleGuide();
  }, true);
  // Buttons must never keep focus, or Enter would click them again.
  document.querySelectorAll('button').forEach((b) => b.addEventListener('mousedown', (e) => e.preventDefault()));

  async function start() {
    try { kana = await app.call('kana:getRandom'); } catch (e) { kana = null; }
    if (!kana) {                         // everything ignored, or DB unavailable
      $('romaji').textContent = '-'; $('example').textContent = '-';
      $('pad-wrap').hidden = true;
      say('Nothing to practise (every character is ignored). Press Enter to exit.');
      app.reveal();
      return;
    }
    $('romaji').textContent = kana.romaji;
    $('example').textContent = `${kana.example_word} (${kana.example_reading}) - ${kana.example_meaning}`;
    pad = new window.KanaPad($('pad'), onStroke);
    pad.setReference(kana.strokes);
    app.on('theme:changed', () => pad.restyle());
    $('undo').onclick = undo; $('clear').onclick = clearAll; $('guide').onclick = toggleGuide;
    refresh();
    app.reveal();                        // lifts the data-loading curtain
  }
  start();
})();
```

Things you do **not** need to change: `webview_navigation.cpp` (this page has no Info or Result page) and `webview_focus.cpp` (it only looks for an element with id `answer`; there is none here, and it simply does nothing).

## Step 8. Build and copy

1. Add to the build: `kana_seed_data.cpp`, `database_kana.cpp`, `kana_queries.cpp`.
2. Copy the five web files next to the exe the same way `english.html` is copied. Open your build script, find the line that mentions `english.html`, and add `alphabet.html`, `alphabet.css`, `kana-score.js`, `kana-pad.js`, `alphabet.js`.
3. Optional test hook, mirroring the other tasks: add `kTestOpenAlphabetArg` in `config/flags.cpp`, a `WantsTestAlphabetOpen()` in `runtime_args.cpp`, and in `Run()` extend the block that sets `g_settings.tasks` so `japaneseAlphabet = testOpenAlphabet`.

## Step 9. Test checklist

1. **DB:** `SELECT COUNT(*) FROM kana_character;` returns 46, and `SELECT id, glyph, stroke_count FROM kana_character LIMIT 3;` shows 12354, あ, 3.
2. **Settings:** disable the other tasks, keep only "Japanese alphabet", Confirm.
3. **Happy path:** when the countdown ends you see a kana with romaji and example. Trace it: badges turn green one by one, the score chip updates, and the panel border turns green on pass.
4. **Wrong direction:** draw stroke 1 backwards: red flash, shake, "wrong direction".
5. **Controls:** `Backspace`, `Ctrl+Z`, `Delete`, `G`, and the three buttons all work. Press Enter early: "Finish all strokes first".
6. **Fail then retry:** trace sloppily until the final score is under 70. Enter refuses; Clear; retry.
7. **Counter:** after one success, `SELECT * FROM word_show_progress WHERE language = 'kana';` has one row with `show_count = 1`.
8. **Fairness:** complete 20 rounds; no kana should appear 3 or more times while another has 0.
9. **Ignore:** ignore `あ, い`; they never appear. Ignore all 46: the page says nothing to practise and Enter exits.
10. **Themes:** switch through all 10 themes, check the ghost, badges and ink are readable (Glass, Terminal, Brutal are the risky ones).
11. **125% scaling:** lines are crisp, drawing is smooth.

## Step 10. Tuning knobs

| Constant | Where | Effect |
| --- | --- | --- |
| `GATE` 0.12 | `kana-score.js` | Stroke rejection. 0.09 is stricter, 0.15 is more forgiving. |
| `D_MAX` 0.20 | `kana-score.js` | How fast the score drops. Raise it if good tracing scores below 80. |
| `PASS` 70 | `kana-score.js` | Pass mark (also in the hint text of `alphabet.html`). |
| 0.7 / 30 | `total()` | Stroke accuracy vs shape overlap. |
| `FILTER` 0.5, `MIN_STEP` 0.3 | `kana-pad.js` | Smoothing vs lag. Try 0.35 for a very silky pen. |
| `PEN`, `GHOST` | `kana-pad.js` | Line thickness in box units. |
| `* 1.5` | `kana_queries.cpp` | Randomness. 0.5 is almost strict rotation; 3 is much looser. |

Calibration tip: carefully trace a few characters and note the scores. Careful tracing should land around 85 to 95, sloppy tracing around 50 to 65. Adjust `D_MAX` until that feels right.

## Step 11. Troubleshooting

| Symptom | Likely cause |
| --- | --- |
| Blank page | The page stays hidden until `app.reveal()` runs, so any early JS error means blank. Check the five files sit next to the exe and the `<script>` order is score, pad, alphabet. |
| "Unknown host message: kana:getRandom" | The new branch is missing in `HandleContentMessage`, or you are running an old exe. |
| "Nothing to practise" but the DB has rows | Ignore list contains every glyph, or the SQL placeholders and `params` are out of order. |
| `kana.strokes` is a string, not an array | `{"strokes"}` is missing from the `rawJsonColumns` argument of `QueryRowJson`. |
| `show_count` never increases | The id was sent as a number instead of `String(kana.id)`, or `RecordWordShow` still maps `kana` to `english`. |
| Every stroke is "not quite" | `GATE` too strict, or the user is not tracing near the ghost (Guide off). |
| Lines look soft or blurry | The canvas is being stretched: check `resize()` and that `.ui-pad` has no fixed `width`/`height` attributes on the `<canvas>` tag. |

## Step 12. Later: katakana, kanji, extras

- **Katakana:** add rows to `ROWS` in the generator with a `script` column and re-run it; use `"katakana"` for the `script` field of `kana:getRandom`. Ids are code points, so nothing collides. Add a Settings option for which scripts to practise.
- **Kanji:** same table, same page. Kanji have many strokes, so make the pad a bit larger. One character per row stays true.
- **Dakuten kana** (が, ざ, ば ...): 25 more rows, nothing else changes.
- **Stats:** a `kana_stats(kana_id, attempts, best_score, last_score)` table, filled in `kana:correct` by also sending the score.
- **Challenge mode:** start with the Guide off after a kana has been completed a few times.
