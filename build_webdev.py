"""~/webdev: web development basics: HTML, CSS, JavaScript, fetch, Node, React, shipping. Called from build.py. Standard library only.

Chapters live in content/webdev/<slug>.txt, same format as the ~/learn guides (see build_learn.py).
A chapter's :: ref is published as a cheatsheet (header: sheet: <slug>). Order and blurbs are in CHAPTERS below.
Labs are simulated and use fictional data.
"""
import os, html
import build_learn as L

esc = html.escape
CHAPTERS = [
 [
  "wd-html",
  "HTML",
  "Structure, forms and alt text. Lab: find images with no alt"
 ],
 [
  "wd-css",
  "CSS",
  "Selectors, the box model, flexbox, grid and responsive rules. Lab: count !important"
 ],
 [
  "wd-javascript",
  "JavaScript",
  "Variables, functions, arrays, events and traps. Lab: find loose equality"
 ],
 [
  "wd-dom-fetch",
  "requests and APIs",
  "HTTP, status codes, fetch, JSON, CORS. Lab: count 404s"
 ],
 [
  "wd-node-express",
  "Node and Express",
  "Routes, middleware, data, auth basics. Lab: find the open POST route"
 ],
 [
  "wd-react",
  "React",
  "Components, props, state, effects. Lab: count stateful components"
 ],
 [
  "wd-ship-a11y",
  "ship it and make it usable",
  "Git, GitHub Pages, performance, accessibility. Lab: total the page weight"
 ]
]
SHEET_DEFAULTS = {
 "webdev": [
  "webdev",
  "Web dev quick reference: HTML tags, CSS selectors and layout, JavaScript, fetch, Node and npm"
 ]
}
HOWMAP = {"shell": ("sandbox shell", "Solve it in the sandbox. Type <code>hint</code> when stuck and <code>submit &lt;answer&gt;</code> when you have it. Everything is simulated."),
          "ticket": ("ticket queue", "Open the attachments, investigate in the console, then resolve the ticket with your answer. Everything is simulated.")}


def build(page, SHEETS):
    os.makedirs("webdev", exist_ok=True)
    chs = [(s, n, b, L.parse_guide(open(f"content/webdev/{s}.txt").read())) for s, n, b in CHAPTERS]
    for s, n, b, g in chs:  # publish :: ref blocks as cheatsheets
        if not g.get("ref"): continue
        tgt = g["meta"].get("sheet", "webdev")
        sh = next((x for x in SHEETS if x["slug"] == tgt), None)
        if sh is None:
            nm, summ = SHEET_DEFAULTS[tgt]
            sh = {"slug": tgt, "name": nm, "section": "7", "category": "skills", "summary": summ, "groups": []}
            SHEETS.append(sh)
        have = {x["title"].lower() for x in sh["groups"]}
        sh["groups"] += [x for x in g["ref"] if x["title"].lower() not in have]
    for i, (slug, name, blurb, g) in enumerate(chs):
        lab = L.lab_json(g, slug, name)
        tiers = [t for t in L.TIERS[:3] if t[0] in g["tiers"]] + ([L.TIERS[3]] if lab else [])
        nav = "".join(f'<a href="#tier-{n}" class="tier" data-tier="{key}"><span class="tier__n">{n}</span>{lbl}</a>' for key, n, lbl, _ in tiers)
        secs = ""
        for key, n, lbl, sub in L.TIERS[:3]:
            if key in g["tiers"]:
                secs += (f'<section class="lvl" id="tier-{n}" data-tier="{key}"><h2><span class="lvl__n">0{n}</span> {lbl} <span class="muted">// {sub}</span></h2>'
                         f'{L.md(g["tiers"][key])}<p><button class="btn got" type="button" data-tier="{key}">[ ] got it</button></p></section>')
        if lab:
            how = HOWMAP[g["lab"].get("style", "shell")]
            secs += (f'<section class="lvl lvl--lab" id="tier-4" data-tier="lab"><h2><span class="lvl__n">04</span> hands-on <span class="muted">// {how[0]}</span></h2>'
                     f'{L.md(g["lab"]["brief"])}<p class="muted">{how[1]}</p></section>')
        if g.get("ref"):
            g["meta"].setdefault("sheet", "webdev")
            nav += '<a href="#ref" class="tier tier--ref" data-tier="ref"><span class="tier__n">+</span>ref</a>'
            secs += L.ref_html(g, slug)
        pv = chs[i - 1] if i else None
        nx = chs[i + 1] if i + 1 < len(chs) else None
        pager = '<nav class="pager">' + (f'<a href="{pv[0]}.html">&lt; {esc(pv[1])}</a>' if pv else "<span></span>") + (f'<a href="{nx[0]}.html">{esc(nx[1])} &gt;</a>' if nx else "<span></span>") + "</nav>"
        body = f'''<p class="cmd">webdev --chapter {slug}</p>
<h1>~/webdev/{slug}</h1>
<p>{L.inline(g["meta"].get("tagline", ""))}</p>
<nav class="tiers" aria-label="levels">{nav}</nav>
<div class="learn" data-skill="{slug}">
<div class="learn__doc">{secs}{pager}<p><a href="../webdev.html">cd ~/webdev</a></p></div>
{'<aside class="learn__lab"><div id="sandbox" class="term sb"></div><noscript><p>The sandbox needs JavaScript.</p></noscript></aside>' if lab else ""}
</div>
{f'<script type="application/json" id="lab-data">{lab}</script>' if lab else ""}'''
        page(f"webdev/{slug}.html", f"{name} :: ~/webdev :: 0xDay", body, depth=1, cur="learn", htmlcls="wide" if lab else "",
             scripts=("sandbox.js", "learn.js") if lab else ("learn.js",), desc=f"Hardware projects, {name}: {blurb}.")
    rows = "".join(
        f'''<li class="guiderow" data-skill="{s}"><a class="ls-row" href="webdev/{s}.html"><span class="ls-perm gprog">[----]</span><span class="ls-title">{esc(n)} <span class="muted small">{esc(b)}</span></span><span class="ls-tags">{g["lab"].get("style", "shell") if g["lab"].get("brief") else "read"}</span></a></li>'''
        for s, n, b, g in chs)
    page("webdev.html", "web development :: 0xDay", f'''<p class="cmd">ls ~/webdev</p><h1>~/webdev</h1>
<p>Build websites from zero: <strong>HTML, CSS, JavaScript</strong>, talking to servers, a small <strong>Node and Express</strong> backend, <strong>React</strong>, and shipping with Git and GitHub Pages. Seven chapters, each <strong>simple, mid, complex</strong> with a short lab. Each one links to the matching security idea so you build safely from the start.</p>
<p class="callout">Start with HTML, then CSS, then JavaScript, and make something small after each chapter. The full-stack guide in <a href="learn.html">~/learn</a> and the security chapters in <a href="web.html">~/web</a> go deeper. Commands and tags are on <a href="man/webdev.html">man webdev</a>. Labs are simulated.</p>
<ul class="ls guides">{rows}</ul>
<p class="muted small">progress: <span class="bar__on">[####]</span> = all levels read (plus lab solved, if any). Saved in your browser.</p>''',
         cur="learn", scripts=("learn.js",), desc="Web development basics: HTML, CSS, JavaScript, requests and APIs, Node and Express, React, and shipping with Git and GitHub Pages, with labs.")
    return chs
