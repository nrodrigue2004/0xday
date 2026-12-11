# 0xDay

Personal site of Nathan: cybersecurity, computer science and tech. Live at https://nrodrigue2004.github.io/0xday/

## Editing

Content lives in `content/`:

- `content/posts.json` lists posts (slug, title, date, tags)
- `content/posts/<slug>.html` holds each post body
- `content/projects.json` lists projects: `{"name","slug","category":"it|cyber|software|general","desc","tags","url","status":"active|done|planned"}` (grouped by category on ~/projects)
- `content/hardware/*.txt` is ~/hardware, the hands-on hardware path (same format as ~/cloud, built by `build_hardware.py`)
- `content/certs.json` holds the cert roadmap, Security+ domain progress (0-100), practice scores (`{"date","score","source"}`, scaled 100-900), study log, and your TryHackMe username (`thm_username`)
- `content/skills.json` holds the skills matrix (levels 1-5, each with a proof link)
- `content/now.json` is the ~/now page (update monthly)
- `content/changelog.json` is the git-log style changelog
- `content/resume.json` is the public resume (no phone, email, address or employer names)
- `content/cheatsheets.json` holds the man-page cheatsheets
- `content/ctf.json` rooms: `{"name","url","date","difficulty":"easy|medium|hard|insane","category","writeup":"<post-slug or URL>"}`
- `content/tools/*.txt` is ~/tools, the toolbox (sections, tools, install line, `$ command  # what it does`); format in the `build_ref.py` docstring
- `content/detections/*.txt` is ~/detections, the SOC rule library: one block per rule with ATT&CK IDs, tactic, log source, triage steps and `--- sigma` / `--- spl` / `--- kql` blocks (format in `build_ref.py`). Add `tested: <date> <where>` to a rule once you have made it fire in the lab
- `content/roadmap.json` is ~/roadmap, future project ideas: `{"name","slug","area","status":"next|building|idea|shipped|shelved","difficulty":1-5,"size":"weekend|weeks|months","pitch","stack":[...],"first_step"}` (built by `build_roadmap.py`; `area` can be anything, new areas get their own filter chip)
- `content/books.json` is ~/books: `tracks` plus `books` (`{"title","author","track","level","status":"read|reading|queued","take","pairs":[site pages],"free":"url"}`); flip `status` as you read

Then rebuild the HTML and push:

```sh
python3 build.py
git add -A && git commit -m "Update site" && git push
```

## Hubs

~/study is for learning (roadmap, courses, certs, careers, guides, books), ~/lab is for doing (drills, games, simulators, the SOC workbench, the homelab), and ~/map lists every page. Both hubs are grouped by the goals in `GOALS` in `build_map.py`: ~/lab shows the `practice`, `workbench` and `lab` goals, ~/study shows the rest. A new hub tile must be placed in a goal or the build stops.

`site.js` holds the menu and **ghost**, the scripted terminal assistant (press `` ` `` or Ctrl+K on any page).

The hidden site CTF flags live in `FLAGS` in `build.py` (only their SHA-256 hashes ship to the browser, but the flags themselves are discoverable on purpose).

## ~/code

The programming path. Chapters are `content/code/<slug>.txt` in the same format as the learn guides; order, stage labels and cross-links are in `CHAPTERS` in `build_code.py`. Each chapter's `:: ref` is merged into the cheatsheet named by its `sheet:` header, so commands show up on ~/man too. Lab data is generated, so keep answers and `:: verify` lines in sync when you edit it.

## ~/comptia

Later/optional certs after Security+. `content/comptia/certs.json` lists them; each built cert has `content/comptia/<slug>.txt` (format in the `build_comptia.py` docstring: per objective `@notes`, `@cards`, `@check`, `@lab`, `@answer`). CySA+ (CS0-004) is built. Network+ (`netplus.txt`), A+ Core 1 (`aplus.txt`) and A+ Core 2 (`aplus2.txt`) are built from Nate's own notes; a new cert is a `.txt` file plus a certs.json entry with `built: true` and a `domains` map.

## ~/detect, ~/crypto, ~/sdl, ~/mobile

Advanced security chapters for courses BLU310, CRY300 and SDL300. Chapters are `content/<section>/<slug>.txt` in the learn-guide format; sections, order and blurbs are in `SECTIONS` in `build_adv.py`, which also publishes each chapter's `:: ref` as a cheatsheet (`man sigma`, `man yara`, `man openssl`, `man appsec`, `man mobile`). Question banks are `content/courses/<CODE>.txt`; the courses are listed in `content/courses.json`.

## ~/ai

Chapters are `content/ai/<slug>.txt` in the same format as the learn guides (tiers plus optional lab); order and blurbs are in `CHAPTERS` in `build_ai.py`. The reading list is `content/ai/news.json` (hand-curated and dated, the site is static, so update it by hand and bump `updated`).

## ~/drills and ~/glossary

Drills are `content/drills/<slug>.txt` in the learn-guide format (tiers plus one lab, all data fictional); order and blurbs are in `CHAPTERS` in `build_drills.py`. The glossary is `content/glossary.json` (`t`, `d`, `c`, `l`); each link is `g:`/`s:`/`m:`/`d:`/`a:` plus a slug and the build fails if one is missing.

## ~/cloud

Cloud chapters are `content/cloud/<slug>.txt` in the learn-guide format; order and blurbs are in `CHAPTERS` in `build_cloud.py`. A chapter's `:: ref` becomes a man page named by `sheet:` in its header (`cloud`, `aws` or `az`). Labs are simulated (files, or canned `aws`/`az` output with `:: cmd ...$`, anchored so pipes still work); no lab touches a real account.

## ~/basics

Foundations chapters are `content/basics/<slug>.txt` in the same format as the learn guides (tables with `|` rows are supported); order and blurbs are in `CHAPTERS` in `build_basics.py`.

## Weird UI (all optional)

`fx.js` adds the tmux status bar, settings (`set` in ghost, or the toggles in the bar: crt, snd, fx, vim, boot), the first-visit boot + GRUB screen, glitch page transitions, sound, opt-in vim keys (`:` commands), the Ctrl+P fuzzy finder, the split-pane reader on the posts page and the `[ xxd ]` toggle on posts. `tty.js` is the shell at `tty.html`, `htop.js` the homelab dashboard at `htop.html`, `desktop.js` the i3 desktop at `desktop.html` (pages load inside it with `?embed=1`).

## ~/dojo (coding katas)

`dojo.html` and `dojo/<lang>.html` are built by `build_dojo.py` from `content/dojo/<lang>.kata` (format documented at the top of `build_dojo.py`). Python, C, x86, JavaScript, TypeScript and SQL katas run in the browser inside a Web Worker (`dojo/worker.js`): Pyodide, picoc compiled to WebAssembly (`dojo/picoc.wasm`, see `dojo/picoc/README.md`), `dojo/x86.js`, the TypeScript compiler and sql.js. Java, Bash and PowerShell katas hand out a self-test file to run locally. After adding or editing a kata, check that every reference solution passes:

```sh
npm i --no-save pyodide@0.26.4 sql.js@1.10.3 typescript@5.4.5
node scripts/check_dojo.js        # or: node scripts/check_dojo.js c python
```

## ~/arcade (games)

`arcade.html` and `arcade/<game>.html` are built by `build_arcade.py`, with `arcade.css` and `arcade.js`. **iptables** is a packet-triage reflex game (its levels and rule sets are at the top of the iptables section in `arcade.js`). **crack** is a Wordle-style game whose word list is `content/arcade/acronyms.txt` (`ACRONYM | expansion | note | category`, 3-6 letters). High scores and the daily streak live in the visitor's localStorage.

## ~/start, ~/jobs, ~/bullets

`content/start.json` is the ordered curriculum for `~/start` (stages, then steps: `id`, `t`, `h`, `w`, `m` minutes, `topic` = a ~/log topic key). Progress is keyed on `id`, so don't rename ids. Add `"if": "page.html"` to a step to include it only when that built page exists, which is how sections from other branches (cloud, programming, web) link in once they land; hrefs without `if` must exist or the build fails. `~/jobs` (application tracker) and `~/bullets` (bank built from `content/resume.json`, plus a job-posting keyword matcher whose terms are `KEYWORDS` in `build_start.py`) keep all data in the browser. All three are built by `build_start.py`, called last in `build.py`.

## ~/osdev
`content/osdev/<slug>.txt` (learn-guide format) is the staged "build your own OS" course; order is `OSDEV` in `build_osdev.py`, and all chapters' `:: ref` merge into `man osdev`. Reference code for each stage is in `os-src/sN-*/` (32-bit x86, Multiboot, NASM + C, QEMU). Every stage must build with `make` and boot in QEMU before its chapter ships. To add a stage: chapter file, `OSDEV` entry, `os-src` folder, flip its row in the roadmap table.

## ~/history and ~/cases

`content/history/<slug>.txt` (tech history from Lovelace to quantum, hacking timeline, future) and `content/cases/<slug>.txt` (real exploit and malware case studies) use the learn-guide format; order and blurbs are in `HISTORY` and `CASES` in `build_history.py`. A header `sources:` line is printed as a sources section; `sheet: history|cases` publishes the `:: ref` as a man page. Case studies explain public bugs for defenders: abridged excerpts of the public vulnerable source with the fix, never working exploits or malware. Labs are fictional toy programs with the same bug class (debug style stepper, or sandbox files).

## ~/langs and ~/rev

`build_langs.py` builds two sections from `content/langs/<slug>.txt` and `content/rev/<slug>.txt` (learn-guide format). Order, blurbs and the course each chapter belongs to are in `SECTIONS` at the top of the file. `~/langs` feeds CS340, CS310 and CS301; `~/rev` adds labs for MAL300 (dynamic analysis, unpacking, reading a check function) and EXP400 (format strings, mitigations, ROP concepts). A header `sources:` line prints a further-reading section, and `sheet:` merges the `:: ref` into the `langs` or `rev` man page. The Python labs run in Pyodide in the browser; every lab has a `:: verify` block with commands that solve it, so after editing one, run those commands in a scratch copy of the lab files and check the output matches `:: answer`. Everything is fictional or a toy: no working exploit, shellcode or malware.

## ~/ai/chat

Browser-only study assistant (`chat.js`, page from `build_chat.py`). `build_chat.index()` runs last in `build.py`: it reads the finished HTML of guides, Security+ notes, cheatsheets, drills, basics, cloud, code, careers, interview and ai pages, plus the glossary and Security+ flashcards, and writes `ai/chat-index.json` (about 1.4 MB). The browser ranks chunks with BM25 and quotes the best ones with links. The optional local model mode loads WebLLM from jsDelivr (version pinned in `chat.js`) and runs a small model on the visitor's GPU; it is off by default. There is no API key anywhere and there must never be one: a hosted model would need a small proxy server to hold the key.

## ~/qa and ~/devops

Job-track sections for QA and DevOps/SRE. Chapters are `content/<section>/<slug>.txt` in the learn-guide format; order, blurbs and the course link (QA300, DVO300) are in `SECTIONS` in `build_sectracks.py`. A chapter's `sheet:` header publishes its `:: ref` as a man page (`man qa`, `man devops`, `man docker`, `man kubectl`, `man terraform`), and `sheet_summary:` sets a new page's summary. Question banks are `content/courses/QA300.txt` and `DVO300.txt`. Lab data is fictional; keep `:: answer` and `:: verify` in sync when you edit.

## ~/appdev, ~/product and ~/roles

Same format as ~/qa and ~/devops (`SECTIONS` in `build_sectracks.py`, courses MOB200 and PM200, banks in `content/courses/`). `content/roles.json` drives ~/roles (`build_roles.py`): the 15 common CS-degree jobs, each with listing asks, an ordered route through the site, a free toolbox, labs, a portfolio idea and an honest "what the site cannot give you" note. Route and lab hrefs must exist or the build fails.

## ~/map and the finder

`build_map.py` runs near the end of `build.py`, after every other page exists, and reads the finished HTML. It writes `map.html` (every page, grouped by goal, with a live filter in `map.js`) and `siteindex.js` (the full page list that Ctrl+P loads on first open). A new chapter appears in both with no edit. To place a new section, add its hub key to a goal in `GOALS` in `build_map.py`; `~/study` uses the same goals. A hub key that no goal lists lands in "everything else", so nothing is left off the map.

Links inside `content/interview/*.txt` are written for pages under `interview/`, so site pages need a `../` prefix.

## Recruiter site (the front door)

`build_recruiter.py` builds a separate, self-contained recruiter site (home, resume with role views, projects) into `recruiter/` on every `python3 build.py`. The root `index.html` is the recruiter home (the link on the resumes), and the learning site home moved to `hub.html`. The full recruiter pages are at `/0xday/recruiter/`. To host it as its own site, copy `recruiter/` to the root of a new repo and rebuild with `RECRUITER_URL=https://<new-url>/ python3 build.py`.

## Readability layer

`read.js` (loaded on every page) folds long static pages into collapsed `<details class="fold">` sections, folds long callouts, and adds a `[calm]` toggle in the footer (no scanlines, glow or blink; remembered in localStorage). Pages that load their own interactive script are left alone, and `data-nofold` on `<main>` opts a page out. Hub groups on ~/study and ~/lab are built folded in `build.py`. Nothing is removed, only moved behind an expander.
