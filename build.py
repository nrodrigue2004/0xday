#!/usr/bin/env python3
"""Builds the 0xDay static site.
Edit content/posts.json + content/posts/<slug>.html (post bodies) and content/projects.json,
then run:  python3 build.py
"""
import json, html, os, hashlib, base64, datetime, re
ROOT = os.path.dirname(os.path.abspath(__file__))
os.chdir(ROOT)
NAME = "Nathan"; FULL_NAME = "Nathan Rodrigue"  # last name only on the resume
USER = "nathan"; HOST = "0xday"
GH = "https://github.com/nrodrigue2004"
LI = "https://www.linkedin.com/in/nathan-rodrigue-669795249/"
NAV = [("recruiter site", "https://nrodrigue2004.github.io/0xday/"), ("projects", "projects.html"), ("homelab", "homelab.html"), ("study", "study.html"), ("lab", "lab.html"), ("map", "map.html"), ("blog", "posts.html"), ("about", "about.html")]
STUDY_PAGES = {"start", "learn", "ai", "lab", "skills", "now"}  # these live under ./study in the menu
# pages whose top-level file or folder is hands-on work: they light up ./lab in the menu instead of ./study
LAB_TOP = {"lab", "dojo", "arcade", "drills", "ossim", "dbsim", "ctf", "weekly", "detections", "tools", "man",
           "harden", "report", "attack-chain", "htop", "tty", "desktop"}
def _menu_cur(fn, cur):
    top = fn.split("/")[0].removesuffix(".html")
    if top == "homelab": return "homelab"
    if top in LAB_TOP: return "lab"
    return "study" if cur in STUDY_PAGES else cur
SITE = "https://nrodrigue2004.github.io/0xday/"
POSTS = json.load(open("content/posts.json"))
PROJECTS = json.load(open("content/projects.json"))
NBUILT = sum(1 for x in PROJECTS if x["status"] != "planned")
CERTS = json.load(open("content/certs.json"))
SKILLS = json.load(open("content/skills.json"))
NOW = json.load(open("content/now.json"))
CHANGELOG = json.load(open("content/changelog.json"))
# hidden site CTF: only hashes ship in data.js; each flag is hidden somewhere on the site
FLAGS = {"source": "0xDAY{v13w_s0urc3_4lw4ys}", "console": "0xDAY{c0ns0l3_c0wb0y}", "robots": "0xDAY{r0b0ts_t3ll_s3cr3ts}"}
for p in POSTS:
    p["body"] = open(f"content/posts/{p['slug']}.html").read()
esc = html.escape
V = hashlib.sha1("".join(open(f).read() for f in ("style.css", "site.js", "fx.js", "tty.js", "htop.js", "desktop.js", "sandbox.js", "learn.js", "study.js", "train.js", "train.css", "resume.js", "glossary.js", "chat.js", "chatcore.js", "sync.js", "map.js", "read.js")).encode()).hexdigest()[:8]  # cache-buster

def short(d):
    import datetime
    return datetime.date.fromisoformat(d).strftime("%b %d").replace(" 0", " ")

BOOT_JS = ("(function(){var d=document.documentElement,s={},b='1';"
           "try{s=JSON.parse(localStorage.getItem('oxday-set')||'{}');b=localStorage.getItem('oxday-booted')}catch(e){}"
           "if(/[?&]embed=1/.test(location.search))d.classList.add('embed');"
           "if(s.crt)d.classList.add('crt');"
           "if(!b&&s.boot!==false&&!d.classList.contains('embed')&&!d.classList.contains('tty-page')"
           "&&!matchMedia('(prefers-reduced-motion: reduce)').matches&&!/bot|crawl|spider|lighthouse/i.test(navigator.userAgent))d.classList.add('booting')})();")

FOOT_DEFAULT = '<a href="{p}study.html">study</a> <a href="{p}index.html">recruiter site</a> <a href="{p}map.html">map</a> <a href="{p}lab.html">lab</a> <a href="{p}skills.html">skills</a> <a href="{p}now.html">now</a> <a href="{p}tags.html">tags</a> <a href="{p}resources.html">resources</a> <a href="{p}changelog.html">changelog</a> <a href="{p}sync.html" id="sync-link">sync</a> <a href="{p}feed.xml">rss</a> <a href="{gh}">github</a> <a href="{li}">linkedin</a> <button class="link ghost-open" type="button">ghost --help</button>'

def page(fn, title, body, depth=0, cur=None, desc=f"0xDay by {NAME}: notes on cybersecurity, computer science and tech.", root=None, head="", htmlcls="", scripts=(), menu=None, foot=None, logo=None):
    p = root if root is not None else "../" * depth
    nav = "".join(
        f'<li><a href="{h if h.startswith("http") else p + h}"{" aria-current=\"page\"" if l == _menu_cur(fn, cur) else ""}>./{l}</a></li>' for l, h in NAV) if menu is None else \
        "".join(f'<li><a href="{h}"{" aria-current=\"page\"" if l == cur else ""}>./{l}</a></li>' for l, h in menu)
    out = f'''<!doctype html>
<html lang="en" data-root="{p}"{f' class="{htmlcls}"' if htmlcls else ""}>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{esc(title)}</title>
<meta name="description" content="{esc(desc)}">
<meta name="theme-color" content="#07090a">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='6' fill='%2307090a'/%3E%3Ctext x='5' y='22' font-family='monospace' font-size='16' fill='%233bff7f'%3E%3E_%3C/text%3E%3C/svg%3E">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@400;500;700&display=swap" rel="stylesheet">
<link rel="stylesheet" href="{p}style.css?v={V}">
<link rel="alternate" type="application/rss+xml" title="0xDay" href="{SITE}feed.xml">{head}
<script src="{p}sync.js?v={V}" defer></script>
<script src="{p}data.js?v={V}" defer></script>
<script src="{p}site.js?v={V}" defer></script>
<script src="{p}fx.js?v={V}" defer></script>\n<script src="{p}read.js?v={V}" defer></script>{"".join(f'\n<script src="{p}{x}?v={V}" defer></script>' for x in scripts)}
<script>{BOOT_JS}</script>
</head>
<body>
<a class="skip" href="#main">skip to content</a>
<div class="container">
<header class="header">
  <a href="{logo or p + "hub.html"}" class="logo" aria-label="0xDay home"><span class="logo__user">{USER}@{HOST}</span><span class="logo__sep">:</span><span class="logo__path">~</span><span class="logo__sep">$</span><span class="cursor"></span></a>
  <nav class="menu" aria-label="Main"><ul>{nav}</ul></nav>
  <button class="menu-trigger" aria-label="Menu" aria-expanded="false">[≡]</button>
</header>
<main id="main">
{body}
</main>
<footer class="footer">
  <span><span class="ok">[ exit 0 ]</span> &copy; <span class="year">2026</span> {NAME}</span>
  <span class="footer__links">{foot if foot is not None else FOOT_DEFAULT.format(p=p, gh=GH, li=LI)}</span>
</footer>
</div>
</body>
</html>
'''
    open(fn, "w").write(out)

def row(p, depth=0):
    r = "../" * depth
    tags = " ".join(f"#{t}" for t in p["tags"][:2])
    return (f'<li><a class="ls-row" href="{r}posts/{p["slug"]}.html">'
            f'<span class="ls-perm">-rw-r--r--</span>'
            f'<span class="ls-date">{short(p["date"])}</span>'
            f'<span class="ls-title">{esc(p["title"])}</span>'
            f'<span class="ls-tags">{tags}</span></a></li>')

# ---------- home ----------
boot = ["[  OK  ] Mounted /home/nathan", "[  OK  ] Started ghost.service", "[  OK  ] Reached target: homelab.target"]
home = f'''<section class="term" aria-label="Intro">
  <div class="term__bar"><span class="dot r"></span><span class="dot y"></span><span class="dot g"></span><span class="term__title">{USER}@{HOST}: ~</span></div>
  <div class="term__body">
    <div class="boot" aria-hidden="true">{"".join(f"<div>{esc(b)}</div>" for b in boot)}</div>
    <p class="cmd">whoami</p>
    <h1 class="glitch" data-text="0xDay">0xDay</h1>
    <p class="who">{NAME} <span class="muted">// cybersecurity @ LSU</span></p>
    <p class="cmd">cat summary.txt</p>
    <p>I'm a computer science grad with a cybersecurity concentration. I'm going for IT support, SOC analyst and software jobs. I've got a seven-VM homelab and malware and forensics writeups, and I'm studying for Security+.</p>
    <p class="cmd">ls ~/hire</p>
    <ul class="ls"><li><a class="ls-row" href="index.html"><span class="ls-perm">-rwxr-xr-x</span><span class="ls-title">recruiter site</span><span class="ls-tags">the 60-second version</span></a></li><li><a class="ls-row" href="resume.html"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">resume</span><span class="ls-tags">IT / cyber / software views</span></a></li><li><a class="ls-row" href="projects.html"><span class="ls-perm">drwxr-xr-x</span><span class="ls-title">projects</span><span class="ls-tags">{NBUILT} builds</span></a></li><li><a class="ls-row" href="homelab.html"><span class="ls-perm">drwxr-xr-x</span><span class="ls-title">homelab</span><span class="ls-tags">interactive map</span></a></li><li><a class="ls-row" href="certs.html"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">certs</span><span class="ls-tags">Security+ in progress</span></a></li></ul>
    <p class="cmd">ls -lt ~/posts | head -4</p>
    <ul class="ls">{"".join(row(p) for p in POSTS[:4])}</ul>
    <p class="cmd typing"><span class="muted">type <kbd>help</kbd> to ghost, or press <kbd>`</kbd></span></p>
  </div>
</section>
<section class="quick">
  <a class="tile tile--go" href="start.html"><span class="tile__k">&gt; ./start</span><span class="tile__v">one 5-minute step. no decisions.</span></a>
  <a class="tile" href="index.html"><span class="tile__k">./recruiter site</span><span class="tile__v">resume + best projects (hiring?)</span></a>
  <a class="tile" href="projects.html"><span class="tile__k">./projects</span><span class="tile__v">{NBUILT} builds, labs &amp; challenges</span></a>
  <a class="tile" href="study.html"><span class="tile__k">./study</span><span class="tile__v">guides, courses, Security+, careers</span></a>
  <a class="tile" href="lab.html"><span class="tile__k">./lab</span><span class="tile__v">drills, detections, tools, homelab</span></a>
  <a class="tile" href="posts.html"><span class="tile__k">./blog</span><span class="tile__v">{len(POSTS)} writeups</span></a>
  <a class="tile" href="map.html"><span class="tile__k">./map</span><span class="tile__v">every page, grouped by goal</span></a>
  <button class="tile ghost-open" type="button"><span class="tile__k">./ghost</span><span class="tile__v">ask my terminal assistant</span></button>
</section>'''
home = f"<!-- psst. not everything on 0xDay is on the screen: {base64.b64encode(FLAGS['source'].encode()).decode()} -->\n" + home
page("hub.html", "0xDay", home)

# ---------- posts index ----------
groups = {}
for p in POSTS:
    groups.setdefault(p["date"][:4], []).append(p)
body = '<p class="cmd">ls -l ~/posts</p><h1>~/posts</h1>'
body += "".join(f'<h2 class="year"># {y}</h2><ul class="ls">{"".join(row(p) for p in ps)}</ul>' for y, ps in groups.items())
page("posts.html", "posts :: 0xDay", body, cur="blog")

# ---------- posts ----------
os.makedirs("posts", exist_ok=True)
for i, p in enumerate(POSTS):
    tags = " ".join(f'<a class="tag" href="../tags.html#{t}">#{t}</a>' for t in p["tags"])
    nxt = POSTS[i - 1] if i > 0 else None
    prv = POSTS[i + 1] if i + 1 < len(POSTS) else None
    pager = '<nav class="pager">'
    pager += f'<a href="{prv["slug"]}.html">&lt; prev: {esc(prv["title"])}</a>' if prv else '<span></span>'
    pager += f'<a href="{nxt["slug"]}.html">next: {esc(nxt["title"])} &gt;</a>' if nxt else '<span></span>'
    pager += '</nav>'
    page(f"posts/{p['slug']}.html", f"{p['title']} :: 0xDay", f'''<article class="post">
<p class="cmd">cat ~/posts/{p["slug"]}.md</p>
<h1>{esc(p["title"])}</h1>
<div class="meta"><span>{p["date"]}</span><span>{NAME}</span><span>{tags}</span></div>
<div class="prose">
{p["body"]}
</div>
{pager}
<p><a href="../posts.html">cd ..</a></p>
</article>''', depth=1, cur="blog", desc=p["title"])

# ---------- projects ----------
def card(x):
    name = esc(x["name"])
    head = f'<a href="{x["url"]}">{name}</a>' if x["url"] else name
    st = f'<span class="status status--{x["status"]}">{x["status"]}</span>'
    return (f'<article class="card"><div class="card__top"><span class="muted">./{x["slug"]}</span>{st}</div>'
            f'<h3>{head}</h3><p>{esc(x["desc"])}</p>'
            f'<p class="card__tags">{" ".join("#" + t for t in x["tags"])}</p></article>')
CATS = [("it", "IT", "support, systems and operations"), ("cyber", "Cyber", "offense, defense and analysis"),
        ("software", "Software / Data", "apps, databases and tools"), ("general", "General tech", "hardware and homelab projects that span all three")]
_ord = {"active": 0, "done": 1, "planned": 2}
def _cat(c):
    xs = sorted((x for x in PROJECTS if x.get("category") == c[0]), key=lambda x: _ord.get(x["status"], 3))
    return (f'<section class="prj-cat" id="{c[0]}"><h2>{esc(c[1])} <span class="muted small">// {esc(c[2])} &middot; {len(xs)}</span></h2>'
            f'<div class="cards">{"".join(card(x) for x in xs)}</div></section>')
_chips = " ".join(f'<a class="tagchip" href="#{c[0]}">{esc(c[1])} <span class="muted">{sum(1 for x in PROJECTS if x.get("category") == c[0])}</span></a>' for c in CATS)
page("projects.html", "projects :: 0xDay",
     f'<p class="cmd">ls ~/projects</p><h1>~/projects</h1><p>Labs, challenges and software I\'ve built, grouped the same way as the <a href="resume.html">resume</a> views. The source is on <a href="{GH}">GitHub</a>. The two labs have full <a href="deep-dives.html">deep-dives</a>. Items marked <span class="status status--planned">planned</span> are not built yet: they link to the guide or idea I am building from. The full idea list is in <a href="roadmap.html">~/roadmap</a>.</p>'
     f'<p class="tagcloud">{_chips}</p>{"".join(_cat(c) for c in CATS)}', cur="projects")

import build_roadmap
ROADMAP = build_roadmap.build(page, esc)

# ---------- resources ----------
RES = json.load(open("content/resources.json"))["groups"]
body = '<p class="cmd">cat ~/bookmarks</p><h1>~/resources</h1><p>Sites and tools I use. Each one says when to use it and what to watch out for.</p>'
for g in RES:
    body += f'<h2>{esc(g["h"])}</h2>' + (f'<p class="muted">{esc(g["note"])}</p>' if g.get("note") else "") + '<ul class="arrow res">' + "".join(
        f'<li><a href="{i["u"]}" rel="noopener">{esc(i["n"])}</a> <span class="muted">{esc(i["w"])}</span>' + (f' <span class="warn">⚠ {esc(i["c"])}</span>' if i["c"] else "") + "</li>" for i in g["items"]) + "</ul>"
page("resources.html", "resources :: 0xDay", body, cur="resources")

# ---------- about ----------
ascii_logo = r"""  ___       ___
 / _ \__ __|   \ __ _ _  _
| (_) \ \ /| |) / _` | || |
 \___//_\_\|___/\__,_|\_, |
                      |__/ """
facts = [("user", NAME), ("school", "Louisiana State University"), ("major", "B.S. Computer Science, Cybersecurity"),
         ("focus", "malware analysis, forensics, homelabs"),
         ("security", "IDA Pro, Ghidra, Wireshark, Autopsy, FTK Imager, Volatility, Kali, Nmap, Metasploit, Security Onion"),
         ("infra", "Proxmox, VMware, VirtualBox, pfSense, Windows Server, Linux"),
         ("langs", "Python, Java, C, TypeScript, JavaScript, Assembly, SQL")]
neo = "".join(f'<div><span class="k">{k}</span><span class="v">{esc(v)}</span></div>' for k, v in facts)
page("about.html", "about :: 0xDay", f'''<p class="cmd">neofetch</p>
<h1 class="sr-only">About</h1>
<div class="neofetch"><pre class="neofetch__logo" aria-hidden="true">{esc(ascii_logo)}</pre><div class="neofetch__info"><div class="neofetch__head">{USER}@{HOST}</div>{neo}
<div class="swatches" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i></div></div></div>
<p class="cmd">cat about.txt</p>
<div class="prose">
<p>I'm Nathan. I study Computer Science at LSU with a cybersecurity concentration. My classes cover reverse engineering and malware analysis, digital forensics, mobile security and applied cryptography, and software vulnerabilities and exploitation.</p>
<p>Outside class I run a Proxmox homelab that acts like a small company network. Most of the writeups on 0xDay come from it.</p>
<h2>work</h2>
<ul><li><strong>Laptop Technician</strong>: I wipe drives securely, repair hardware and software, and set up Windows on refurbished laptops.</li>
<li><strong>AI Trainer</strong>: I review LLM output and help make it better.</li></ul>
<h2>elsewhere</h2>
<ul class="arrow"><li><a href="{GH}">github.com/nrodrigue2004</a></li><li><a href="{LI}">linkedin</a></li></ul>
</div>''', cur="about")


def bar(pct, width=20):
    n = round(pct / 100 * width)
    return f'<span class="bar" aria-label="{pct}%"><span class="bar__on">{"#" * n}</span><span class="bar__off">{"-" * (width - n)}</span></span>'

# ---------- certs ----------
cert_rows = "".join(
    f'<li class="pkg"><span class="pkg__st pkg__st--{c["status"]}">[{c["status"]}]</span>'
    f'<span class="pkg__name">{esc(c["id"])}</span><span class="muted">{esc(c["code"])}</span>'
    f'{bar(c["progress"], 12)}<span class="muted">target: {esc(c["target"] or "TBD")}</span></li>' for c in CERTS["certs"])
sp = CERTS["secplus"]
overall = round(sum(d["weight"] * d["progress"] for d in sp["domains"]) / 100)
dom_rows = "".join(
    f'<li class="dom"><span class="dom__n">{d["n"]}.0</span><span class="dom__name">{esc(d["name"])}</span>'
    f'<span class="muted dom__w">{d["weight"]}%</span>{bar(d["progress"])}<span class="dom__pct">{d["progress"]}%</span></li>' for d in sp["domains"])
if sp["practice"]:
    W, H, pad = 640, 200, 30
    pts = sp["practice"]; bw = (W - pad * 2) / len(pts)
    y = lambda v: H - pad - (v - 100) / 800 * (H - pad * 2)
    bars_svg = "".join(
        f'<rect x="{pad + i * bw + 4:.1f}" y="{y(p["score"]):.1f}" width="{bw - 8:.1f}" height="{H - pad - y(p["score"]):.1f}" '
        f'class="{"pass" if p["score"] >= 750 else "fail"}"><title>{esc(p["date"])}: {p["score"]} ({esc(p.get("source", ""))})</title></rect>'
        for i, p in enumerate(pts))
    chart = (f'<svg class="chart" viewBox="0 0 {W} {H}" role="img" aria-label="Practice exam scores">'
             f'<line x1="{pad}" x2="{W - pad}" y1="{y(750):.1f}" y2="{y(750):.1f}" class="passline"/>'
             f'<text x="{W - pad}" y="{y(750) - 6:.1f}" text-anchor="end" class="passlabel">pass 750</text>{bars_svg}</svg>')
else:
    chart = '<p class="muted">No practice exams logged yet.</p>'
log = "".join(f'<li><span class="ls-date">{esc(e["date"])}</span> {esc(e["msg"])}</li>' for e in sp["log"]) or '<li class="muted">nothing logged yet</li>'
thm = CERTS.get("thm_username")
thm_html = (f'<p><a href="https://tryhackme.com/p/{esc(thm)}">tryhackme.com/p/{esc(thm)}</a> · <a href="ctf.html">see my rooms in ~/ctf</a></p>'
            if thm else '<p class="muted">TryHackMe profile coming soon.</p>')
page("certs.html", "certs :: 0xDay", f"""<p class="cmd">apt list --installed | grep cert</p><h1>~/certs</h1>
<p>Certs I have, certs I'm working on and certs I plan to take.</p>
<ul class="pkgs">{cert_rows}</ul>
<h2>security+ tracker</h2>
<p class="cmd">./progress --exam SY0-701</p>
<p>I'm studying with my own setup: <a href="secplus.html">~/secplus</a> (objectives, notes, flashcards, labs). Later, and optional: <a href="comptia.html">~/comptia</a> (CySA+, Network+, A+, Linux+, PenTest+, Data+).</p>
<p>Overall, weighted by exam domain: <strong class="ok">{overall}%</strong></p>
<ul class="doms">{dom_rows}</ul>
<h3>practice exams</h3>{chart}
<h3>study log</h3><ul class="arrow">{log}</ul>
<h2>tryhackme</h2>{thm_html}""", cur="certs")

# ---------- skills ----------
LV = {1: "aware", 2: "familiar", 3: "working", 4: "strong", 5: "expert"}
import build_learn
def learnlink(k):
    s = build_learn.slug(k["name"])
    out = f' <a href="learn/{s}.html">learn</a>' if os.path.exists(f"content/guides/{s}.txt") else ""
    return out + (' <a href="bigo.html">big-o</a>' if s == "data-structures-and-algorithms" else "")
def proof(u):
    return f'<a href="{u}">proof</a>' if u else '<span class="muted">soon</span>'
groups_html = "".join(
    f'<h2>{esc(g["name"])}</h2><ul class="skills">' + "".join(
        f'<li><span class="sk__name">{esc(k["name"])}</span><span class="sk__lv" aria-label="level {k["level"]} of 5">'
        f'<span class="bar__on">{"■" * k["level"]}</span><span class="bar__off">{"□" * (5 - k["level"])}</span></span>'
        f'<span class="muted sk__label">{LV[k["level"]]}</span><span class="sk__proof">{proof(k["proof"])}{learnlink(k)}</span></li>'
        for k in g["skills"]) + "</ul>" for g in SKILLS["groups"])
page("skills.html", "skills :: 0xDay", f"""<p class="cmd">skills --matrix</p><h1>~/skills</h1>
<p>Self-rated, and every rating links to the work behind it. Each <strong>learn</strong> link opens a guide (simple, mid, complex) with a hands-on sandbox lab. <span class="muted">1 aware · 2 familiar · 3 working · 4 strong · 5 expert</span></p>
{groups_html}""", cur="skills")
GUIDES, SP, NCARDS = build_learn.build(page, SKILLS, LV, bar)
import build_comptia
COMPTIA = build_comptia.build(page)
import build_ai
AI = build_ai.build(page)
import build_ml, build_dist
build_ml.build(page, esc)
import build_llmlab
build_llmlab.build(page, esc)
DIST = build_dist.build(page, esc)
import build_chat
build_chat.build(page)
import build_careers
CAREERS = build_careers.build(page, esc)
import build_interview, build_log
INTERVIEW = build_interview.build(page, esc)
build_log.build(page, esc)
import build_basics
BASICS = build_basics.build(page)
import build_cs
CS = build_cs.build(page)

# ---------- now ----------
def nl(xs): return "".join(f"<li>{esc(x)}</li>" for x in xs)
page("now.html", "now :: 0xDay", f"""<p class="cmd">cat ~/now</p><h1>~/now</h1>
<p class="muted">What I'm focused on right now. Last updated {esc(NOW["updated"])}.</p>
<div class="prose">{"".join(f"<h2>{k}</h2><ul>{nl(NOW[k])}</ul>" for k in ("studying", "building", "reading") if NOW.get(k))}</div>""", cur="now")

# ---------- tags ----------
TAGS = {}
for p in POSTS:
    for t in p["tags"]:
        TAGS.setdefault(t, []).append(p)
cloud = " ".join(f'<a class="tagchip" href="#{t}">#{t} <span class="muted">{len(v)}</span></a>' for t, v in sorted(TAGS.items()))
sections = "".join(f'<section id="{t}" class="tagsec"><h2 class="year"># {t}</h2><ul class="ls">{"".join(row(p) for p in v)}</ul></section>' for t, v in sorted(TAGS.items()))
page("tags.html", "tags :: 0xDay", f'<p class="cmd">grep -r "#" ~/posts</p><h1>~/tags</h1><p class="tagcloud">{cloud}</p>{sections}')

# ---------- changelog ----------
def fake_sha(e): return hashlib.sha1((e["date"] + e["msg"]).encode()).hexdigest()
HEAD = ' <span class="head">(HEAD -&gt; main)</span>'
cl = "".join(f'<li class="commit"><div><span class="sha">commit {fake_sha(e)}</span>{HEAD if i == 0 else ""}</div>'
             f'<div class="muted">Date:   {esc(e["date"])}</div><div class="msg"><span class="ctype">{esc(e["type"])}:</span> {esc(e["msg"])}</div></li>'
             for i, e in enumerate(CHANGELOG))
page("changelog.html", "changelog :: 0xDay", f'<p class="cmd">git log</p><h1>~/changelog</h1><ul class="commits">{cl}</ul>')

# ---------- sync ----------
page("sync.html", "sync :: 0xDay", """<p class="cmd">./sync --status</p><h1>~/sync</h1>
<p>Your progress (quizzes, checklists, flashcards, labs, settings) is saved in this browser. Link it once and it also saves itself to a <strong>secret GitHub Gist you own</strong>, then loads on every other device you link. Nothing goes to any server of mine, and nothing is stored in the site's repo.</p>
<div id="sy-root">
<p>Status: <span id="sy-status" class="muted">checking</span></p>
<div id="sy-setup">
<h2>Link this device (about a minute)</h2>
<ol>
<li>Open <a href="https://github.com/settings/tokens/new?scopes=gist&amp;description=0xday%20sync" rel="noopener">github.com/settings/tokens/new</a> (classic token, the <code>gist</code> box is already ticked). Set expiration to "No expiration", click Generate, copy the token.</li>
<li>Paste it here and press link:</li>
</ol>
<p><input id="sy-token" type="password" autocomplete="off" placeholder="ghp_..." size="44"> <button id="sy-link" type="button" class="btn">link</button></p>
<p><label><input id="sy-jobs" type="checkbox"> also sync the ~/jobs application tracker (off by default; company names would sit in the gist)</label></p>
<p class="muted">On your other device, do the same with the <strong>same token</strong>: it finds the gist by itself. If both devices already hold progress, the most recently changed copy of each item wins, so use the export below first if you want a backup.</p>
</div>
<div id="sy-linked" hidden>
<h2>Linked</h2>
<p>It saves a few seconds after each change and when you leave a page, and loads when you open the site.</p>
<p><button id="sy-now" type="button" class="btn">sync now</button> <button id="sy-unlink" type="button" class="btn">unlink this device</button></p>
<p><label><input id="sy-jobs2" type="checkbox"> also sync the ~/jobs application tracker</label></p>
</div>
<h2>Backup file</h2>
<p>Works with or without linking: download everything, or load a file made on another device.</p>
<p><button id="sy-export" type="button" class="btn">export file</button> <label class="btn">import file <input id="sy-import" type="file" accept="application/json,.json" hidden></label></p>
<p id="sy-msg" class="ok"></p>
</div>
<h2>How safe is it</h2>
<ul>
<li>The token is kept only in this browser's storage (not synced, not exported, not in the repo). It can do one thing: read and write your gists. Revoke it any time at github.com/settings/tokens.</li>
<li>A secret gist is not listed publicly but anyone with its link could read it. It holds only study progress. Do not put anything private in notes fields you sync.</li>
<li>Merging is per item, newest change wins. Two devices changing the same item between syncs keeps the later one.</li>
</ul>""", cur="learn")

# ---------- 404 (GitHub Pages serves this for any missing path, so asset paths are absolute) ----------
page("404.html", "kernel panic :: 0xDay", """<div class="panic">
<pre>[    0.000000] Kernel panic - not syncing: VFS: Unable to mount page on unknown-block(4,0,4)
[    0.000001] CPU: 0 PID: 404 Comm: you Not tainted 6.6.6-ghost
[    0.000002] Call Trace:
[    0.000003]  &lt;TASK&gt;
[    0.000004]  find_page+0x404/0x404
[    0.000005]  follow_broken_link+0x13/0x37
[    0.000006]  ? typo_in_url+0x0/0x1
[    0.000007]  &lt;/TASK&gt;
[    0.000008] ---[ end Kernel panic - not syncing: 404 Not Found ]---</pre>
<p>The page you were looking for doesn't exist (or never did).</p>
<p><a href="/0xday/hub.html">reboot</a> &nbsp; <button class="link ghost-open" type="button">ask ghost</button></p>
</div>""", root="/0xday/", head='\n<meta name="robots" content="noindex">')

# ---------- flag 3: robots.txt points at a "hidden" page ----------
open("robots.txt", "w").write("User-agent: *\nAllow: /\nDisallow: /0xday/s3cr3t/\n# not for crawlers.\n")
os.makedirs("s3cr3t", exist_ok=True)
page("s3cr3t/index.html", "s3cr3t :: 0xDay", f"""<p class="cmd">cat /s3cr3t/flag.txt</p><h1>you found it</h1>
<p>robots.txt lists the places people don't want crawled, which makes it a list of places worth looking.</p>
<pre><code>{FLAGS["robots"]}</code></pre>
<p>Submit it to ghost: <code>submit &lt;flag&gt;</code></p>""", depth=1, head='\n<meta name="robots" content="noindex">')

# ---------- RSS ----------
def rfc822(d): return datetime.datetime.fromisoformat(d).strftime("%a, %d %b %Y 12:00:00 +0000")
def item(p):
    cats = "".join(f"<category>{esc(t)}</category>" for t in p["tags"])
    u = f'{SITE}posts/{p["slug"]}.html'
    return (f'\n  <item><title>{esc(p["title"])}</title><link>{u}</link><guid>{u}</guid>'
            f'<pubDate>{rfc822(p["date"])}</pubDate>{cats}<description>{esc(p["body"])}</description></item>')
open("feed.xml", "w").write(f"""<?xml version="1.0" encoding="UTF-8"?>
<rss version="2.0" xmlns:atom="http://www.w3.org/2005/Atom"><channel>
  <title>0xDay</title><link>{SITE}</link><description>Notes on cybersecurity, computer science and tech by {NAME}.</description><language>en</language>
  <atom:link href="{SITE}feed.xml" rel="self" type="application/rss+xml"/>{"".join(item(p) for p in POSTS)}
</channel></rss>
""")


# ================= phase 2 =================
RESUME = json.load(open("content/resume.json"))
_ctf = json.load(open("content/ctf.json")); CTF = _ctf["rooms"]; CTFSTATS = _ctf.get("stats")
SHEETS = json.load(open("content/cheatsheets.json"))
build_learn.merge_sheets(SHEETS, GUIDES)
import build_code
CODE = build_code.build(page, SHEETS)
import build_cloud
CLOUD = build_cloud.build(page, SHEETS)
import build_adv
ADV = build_adv.build(page, SHEETS)
import build_langs
LANGS, REV = build_langs.build(page, SHEETS)
import build_sectracks
SECT = {S["dir"]: chs for S, chs in build_sectracks.build(page, SHEETS)}
import build_history
HISTORY, CASES = build_history.build(page, SHEETS)
import build_osdev
OSDEV = build_osdev.build(page, SHEETS)
import build_hardware
HARDWARE = build_hardware.build(page, SHEETS)
import build_math
MATH = build_math.build(page, SHEETS)
import build_webdev
WEBDEV = build_webdev.build(page, SHEETS)
import build_privacy
PRIVACY = build_privacy.build(page, SHEETS)

def empty(what, file, example):
    # public pages show a short placeholder; the entry format lives in README.md
    return f'<div class="empty"><p class="muted">// {what}. check back soon.</p></div>'

def href(u):
    if not u: return None
    return u if u.startswith("http") else (f"posts/{u}.html" if "/" not in u and not u.endswith(".html") else u)

# ---------- resume ----------
# One view per role (content/resume.json "roles"); buttons switch views, #it / #cyber / #dev deep-link.
r = RESUME
def rs_items(items, key="name", when=False):
    out = ""
    for e in items:
        w = f'<span class="muted">{esc(e["when"])}</span>' if when and e.get("when") else ""
        lis = "".join(f"<li>{esc(b)}</li>" for b in e["bullets"])
        out += f'<div class="rs-item"><div class="rs-head"><strong>{esc(e[key])}</strong>{w}</div><ul>{lis}</ul></div>'
    return out
edu = "".join(f'<div class="rs-item"><div class="rs-head"><strong>{esc(e["school"])}</strong></div><div>{esc(e["degree"])}</div><div class="muted">{esc(e["detail"])}</div></div>' for e in r["education"])
base_prj = {p["name"]: p for p in r["projects"]}
def rs_view(role):
    prjs = [{"name": p["name"], "bullets": p.get("bullets") or base_prj[p["name"]]["bullets"]} for p in role["projects"]] if role.get("projects") else r["projects"]
    skills = role.get("skills") or r["skills"]
    secs = {"education": f"<h2>education</h2>{edu}",
            "experience": f"<h2>experience</h2>{rs_items(r['experience'], 'title', when=True)}",
            "projects": f"<h2>projects</h2>{rs_items(prjs)}",
            "skills": '<h2>skills</h2><div class="rs-skills">' + "".join(f'<div><span class="k">{esc(k)}</span> {esc(v)}</div>' for k, v in skills.items()) + "</div>"}
    order = role.get("order") or ["education", "experience", "projects", "skills"]
    hid = "" if role["key"] == "all" else " hidden"
    return (f'<section class="rs-view" id="rs-{role["key"]}" data-role="{role["key"]}"{hid}>'
            f'<p class="rs-headline">{esc(role.get("headline") or r["headline"])}</p>{"".join(secs[k] for k in order)}</section>')
roles = r["roles"]
rbtns = "".join(f'<a class="rs-role" href="#{x["key"]}" data-role="{x["key"]}" data-hint="{esc(x["hint"])}"'
                f'{" aria-current=\"true\"" if x["key"] == "all" else ""}>[ {esc(x["label"])} ]</a>' for x in roles)
page("resume.html", "resume :: 0xDay", f'''<p class="muted">// hiring? The clean resume and project list is on the <a href="index.html">recruiter site</a>. This site is my study notes and labs.</p><p class="cmd no-print">cat ~/resume.txt --role <span class="rs-cur">all</span></p>
<div class="rs-roles no-print" role="group" aria-label="Pick a role to tailor this resume">
<span class="muted">// recruiters: pick the role you're hiring for</span>
<div class="rs-role-btns">{rbtns}</div>
<p class="rs-hint muted" aria-live="polite">&gt; {esc(roles[0]["hint"])}</p>
</div>
<div class="resume">
<div class="rs-top"><h1>{FULL_NAME}</h1><button class="btn no-print" type="button" onclick="window.print()">[ print / save as PDF ]</button></div>
<p class="rs-links"><a href="{GH}">github.com/nrodrigue2004</a> · <a href="{LI}">linkedin</a> · <a href="{SITE}">{SITE.replace("https://", "")}</a></p>
{"".join(rs_view(x) for x in roles)}
</div>''', desc=f"Resume of {FULL_NAME}: IT, cybersecurity and software / data versions.", scripts=("resume.js",))

# ---------- standalone recruiter site (recruiter/) ----------
import build_recruiter
build_recruiter.build(page, RESUME, PROJECTS, POSTS)

# ---------- ctf log ----------
def wl(c):
    return f'<a href="{href(c["writeup"])}">writeup</a>' if c.get("writeup") else ""
if CTF:
    cats = {}
    for c in CTF: cats[c.get("category", "other")] = cats.get(c.get("category", "other"), 0) + 1
    top = max(cats.values())
    catbars = "".join(f'<li><span class="cat__name">{esc(k)}</span>{bar(round(v / top * 100), 16)}<span class="muted">{v}</span></li>'
                      for k, v in sorted(cats.items(), key=lambda kv: -kv[1]))
    rows = "".join(
        f'<li class="ctf"><span class="ls-date">{len(CTF) - i:02d}</span><a class="ctf__name" href="{esc(c["url"])}">{esc(c["name"])}</a>'
        f'<span class="diff diff--{esc(c.get("difficulty", "easy"))}">{esc(c.get("difficulty", ""))}</span>'
        f'<span class="muted">{esc(c.get("category", ""))}</span>'
        f'<span>{wl(c)}</span></li>' for i, c in enumerate(CTF))
    st = CTFSTATS or {}
    stats = "".join(f'<div class="stat"><span class="stat__v">{esc(str(v))}</span><span class="stat__k">{k}</span></div>'
                    for k, v in [("rooms", st.get("rooms", len(CTF))), ("rank", st.get("rank", "-")), ("level", st.get("level", "-")), ("points", st.get("points", "-")), ("badges", st.get("badges", "-"))])
    asof = f'<p class="muted small">stats as of {esc(st["as_of"])}.</p>' if st.get("as_of") else ""
    badge = ""
    ctf_body = (f'<div class="stats">{stats}</div>{asof}{badge}'
                f'<h2>by category</h2><ul class="cats">{catbars}</ul>'
                f'<h2>rooms</h2><ul class="ctfs">{rows}</ul>')
else:
    ctf_body = empty("no rooms logged yet", "", "")
thm_profile = (f'<p><a href="https://tryhackme.com/p/{esc(CERTS["thm_username"])}">tryhackme.com/p/{esc(CERTS["thm_username"])}</a></p>' if CERTS.get("thm_username") else "")
page("ctf.html", "ctf :: 0xDay", f'<p class="cmd">cat ~/ctf/scoreboard</p><h1>~/ctf</h1><p>TryHackMe rooms and challenges I\'ve solved.</p>{thm_profile}{ctf_body}')

# ---------- tools, detections, books (see build_ref.py) ----------
import build_ref
TOOLS, DETS, BOOKS = build_ref.build(page)
import build_sites
SITES = build_sites.build(page, head=build_ref._head())

# ---------- man pages ----------
os.makedirs("man", exist_ok=True)
def gid(t): return "g-" + re.sub(r"[^a-z0-9]+", "-", t.lower()).strip("-")
for sh in SHEETS:
    grp = "".join(f'<h2 id="{gid(g["title"])}">{esc(g["title"])}</h2><dl class="man">' + "".join(
        f'<dt><code>{esc(c)}</code></dt><dd>{esc(d)}</dd>' for c, d in g["rows"]) + "</dl>" for g in sh["groups"])
    toc = (f'<p class="man-toc"><span class="muted">SECTIONS</span> ' + " ".join(f'<a href="#{gid(g["title"])}">{esc(g["title"])}</a>' for g in sh["groups"]) + "</p>") if len(sh["groups"]) > 4 else ""
    title = f'{sh["name"].upper()}({sh["section"]})'
    page(f'man/{sh["slug"]}.html', f'man {sh["name"]} :: 0xDay', f'''<p class="cmd">man {esc(sh["name"])}</p>
<div class="manhead"><span>{esc(title)}</span><span>0xDay Field Manual</span><span>{esc(title)}</span></div>
<h1>{esc(sh["name"])} <span class="muted">- {esc(sh["summary"])}</span></h1>
{toc}{grp}
<p><a href="../man.html">cd ..</a></p>''', depth=1, desc=f'{sh["name"]} cheatsheet: {sh["summary"]}')
def manrow(s): return f'<li><a class="ls-row" href="man/{s["slug"]}.html"><span class="ls-perm">{esc(s["name"])}({s["section"]})</span><span class="ls-title">{esc(s["summary"])}</span></a></li>'
MANCATS = [("os", "operating systems", "apropos shell"), ("tools", "security tools", "apropos security"), ("skills", "skill references", "apropos learn")]
mi = "".join(f'<p class="cmd">{cmd}</p><h2>{label}</h2><ul class="ls manidx">{"".join(manrow(s) for s in SHEETS if s.get("category", "tools") == k)}</ul>' for k, label, cmd in MANCATS)
page("man.html", "man :: 0xDay", f'<p class="cmd">apropos .</p><h1>~/man</h1><p>Command references for Windows, Linux and macOS, plus the security tools I use most, written as man pages.</p>{mi}')

# ---------- dojo (coding katas, see build_dojo.py) ----------
import build_dojo
DOJO = build_dojo.build(page, esc)
import build_bigo
BIGO = build_bigo.build(page, esc)

# ---------- lab hub ----------
def n(x, unit): return f'{len(x)} {unit}{"" if len(x) == 1 else "s"}' if x else "coming soon"
HUB = [("ctf", "ctf.html", "TryHackMe scoreboard", n(CTF, "room")),
       ("man", "man.html", "cheatsheets as man pages", n(SHEETS, "page")),
       ("tools", "tools.html", "toolbox: install steps + everyday commands", n(TOOLS, "tool")),
       ("detections", "detections.html", "SOC rules by ATT&CK: Sigma, Splunk, KQL", n(DETS, "rule")),
       ("books", "books.html", "reading list by track", n(BOOKS, "book")),
       ("sites", "sites.html", "useful websites: tech, money, health, travel, learning", n([s for c in SITES for s in c["sites"]], "site")),
       ("resume", "resume.html", "printable resume", "1 page"),
       ("learn", "learn.html", "skill guides + sandbox labs", f'{len(GUIDES)} guides'),
       ("code", "code.html", "programming path: Python, Bash, PowerShell, SQL, git", f'{len(CODE)} chapters'),
       ("basics", "basics.html", "OSI, binary and hex, ports, OSINT, crypto, OS, web, APIs, databases", f'{len(BASICS)} chapters'),
       ("cs", "cs.html", "CS201 DSA depth + CS240 software engineering, algorithm visualizer", f'{len(CS)} chapters'),
       ("ai", "ai.html", "AI + AI in security, with labs", f'{len(AI)} chapters'),
       ("dist", "dist.html", "distributed systems: replication, consensus, queues + cluster sim", f'{len(DIST)} chapters'),
       ("cloud", "cloud.html", "AWS + Azure basics, cloud security, labs", f'{len(CLOUD)} chapters'),
       ("detect", "detect.html", "Sigma, YARA, ATT&CK, threat hunting (BLU310)", f'{len(ADV["detect"])} chapters'),
       ("crypto", "crypto.html", "modes, RSA/ECC, TLS and PKI, crypto attacks (CRY300)", f'{len(ADV["crypto"])} chapters'),
       ("langs", "langs.html", "languages, compilers, theory of computation (CS340, CS310, CS301)", f'{len(LANGS)} chapters'),
       ("rev", "rev.html", "dynamic analysis, unpacking, format strings, mitigations, ROP (MAL300, EXP400)", f'{len(REV)} chapters'),
       ("sdl", "sdl.html", "threat modeling, SAST/DAST, dependency scanning (SDL300)", f'{len(ADV["sdl"])} chapters'),
       ("mobile", "mobile.html", "Android and iOS security, mobile crypto", f'{len(ADV["mobile"])} chapters'),
       ("web", "web.html", "OWASP Top 10, Burp, auth, access control, APIs", f'{len(SECT["web"])} chapters'),
       ("pentest", "pentest.html", "methodology, enumeration, privesc, AD, pivoting, reports", f'{len(SECT["pentest"])} chapters'),
       ("grc", "grc.html", "frameworks, risk, policy, audits, privacy, ethics (GRC200)", f'{len(SECT["grc"])} chapters + worksheet'),
       ("qa", "qa.html", "test design, pytest, Playwright, API testing, CI and load tests (QA300)", f'{len(SECT["qa"])} chapters'),
       ("devops", "devops.html", "CI/CD, Docker, Kubernetes, Terraform, observability, incidents, deployments (DVO300)", f'{len(SECT["devops"])} chapters'),
       ("appdev", "appdev.html", "Android, iOS, React Native and Flutter, architecture, store release (MOB200)", f'{len(SECT["appdev"])} chapters'),
       ("product", "product.html", "requirements, prioritization, translation, solutions consulting, metrics (PM200)", f'{len(SECT["product"])} chapters'),
       ("history", "history.html", "Ada Lovelace to quantum computers, hacking timeline", f'{len(HISTORY)} chapters'),
       ("cases", "cases.html", "real exploits and malware: code, patches, labs", f'{len(CASES)} cases'),
       ("hardware", "hardware.html", "local LLM server, knowledge base, Raspberry Pi, voice assistant, home SIEM, honeypot, phishing sim, badges and radio, solar power", f'{len(HARDWARE)} chapters'),
       ("webdev", "webdev.html", "HTML, CSS, JavaScript, Node, React, shipping a site", f'{len(WEBDEV)} chapters'),
       ("privacy", "privacy.html", "anonymity and privacy: attacker and defender views, VPN, Tor, MAC, metadata, authorized use", f'{len(PRIVACY)} chapters'),
       ("math", "math.html", "logic, counting, graphs, probability, statistics, entropy", f'{len(MATH)} chapters'),
       ("osdev", "osdev.html", "build your own OS in stages: boot, kernel, memory, processes", f'{len(OSDEV)} chapters'),
       ("roles", "roles.html", "15 CS-degree jobs mapped to the site: route, tools, labs, portfolio", f'{len(json.load(open("content/roles.json"))["roles"])} jobs'),
       ("careers", "careers.html", "paths, skills, projects, interview Q&A", f'{len(CAREERS["paths"])} paths'),
       ("interview", "interview.html", "pitches + questions for each resume project", f'{INTERVIEW["questions"]} questions'),
       ("log", "log.html", "weekly study log + streak", "saved in browser"),
       ("secplus", "secplus.html", "Security+ study system", f'{len(SP["objectives"])} objectives'),
       ("comptia", "comptia.html", "CySA+, Network+, A+, Linux+, PenTest+, Data+ (after Security+)", f'{len(COMPTIA)} certs'),
       ("certs", "certs.html", "cert roadmap", f'{len(CERTS["certs"])} tracked'),
       ("skills", "skills.html", "skills matrix", f'{sum(len(g["skills"]) for g in SKILLS["groups"])} skills')]
HUB = [x for x in HUB if x[3] != "coming soon"]
HUB.insert(0, ("dojo", "dojo.html", "daily coding drills, 9 languages", f"{DOJO} katas"))
import build_drills, build_glossary
DRILLS = build_drills.build(page)
GLOSS = build_glossary.build(page)
HUB.insert(1, ("drills", "drills.html", "packets, permissions, regex, log labs", f"{len(DRILLS)} drills"))
HUB.insert(2, ("glossary", "glossary.html", "terms linked to guides", f"{len(GLOSS)} terms"))
import build_hlops
HUB += build_hlops.build(page, esc)
import build_arcade
HUB.insert(1, ("arcade", "arcade.html", "terminal games: iptables, crack, ports, subnet, bits", f"{build_arcade.build(page, esc)} games"))
HUB.insert(1, ("bigo", "bigo.html", "Big-O: visualizer + drill", f"{BIGO} questions"))
import build_sims
build_sims.build(page, esc)
HUB.insert(2, ("ossim", "ossim.html", "scheduler, paging and Banker's simulators", "3 tools"))
HUB.insert(3, ("dbsim", "dbsim.html", "normal forms, index vs scan, serializability", "3 tools"))
HUB += [("homelab", "homelab.html", "interactive network map", "7 nodes"), ("attack-chain", "attack-chain.html", "recon to detection", "6 stages"),
        ("htop", "htop.html", "homelab as htop", "7 VMs"), ("tty", "tty.html", "the whole site as a shell", "tty1"), ("desktop", "desktop.html", "i3 tiling desktop", "startx")]  # hide sections until they have content
HUB.insert(0, ("start", "start.html", "ordered roadmap with progress", "start here"))
_nc = sum(len(t["courses"]) for t in json.load(open("content/courses.json"))["tracks"])
HUB.insert(1, ("courses", "courses.html", "courses with module quizzes and placement exams", f"{_nc} courses"))
HUB.insert(2, ("transcript", "transcript.html", "course progress rollup + backup", "browser-only"))
HUB.insert(3, ("capstones", "capstones.html", "breach investigation, lab attack, publish a tool", "3 capstones"))
HUB.insert(1, ("ibm", "ibm.html", "39-week plan for the IBM cyber role", "9 months"))
HUB += [("jobs", "jobs.html", "application tracker, follow-ups", "browser-only"), ("bullets", "bullets.html", "resume bullets + posting matcher", "from resume.json")]
# ---------- ~/study (learn) and ~/lab (do): both grouped by the goals in build_map.GOALS ----------
import build_map
_tile = lambda t: f'<a class="tile" href="{t[1]}"><span class="tile__k">./{t[0]}</span><span class="tile__v">{esc(t[2])}</span><span class="tile__n">{esc(t[3])}</span></a>'
_by = {t[0]: t for t in HUB}
_goal = {g[0]: g for g in build_map.GOALS}
def _groups(ids, first=True):
    out, seen = "", set()
    for gid in ids:
        _, gname, blurb, keys = _goal[gid]
        ts = [_by[k] for k in keys if k in _by]; seen.update(k for k in keys if k in _by)
        if ts: out += (f'<details class="fold"{" open" if first else ""} id="{gid}"><summary><h2>{esc(gname)}</h2><span class="fold__meta">{len(ts)} pages</span></summary>'
                       f'<p class="muted small">{esc(blurb)}</p><div class="hub">{"".join(_tile(t) for t in ts)}</div></details>')
        first = False
    return out, seen
LAB_GOALS = ["practice", "workbench", "lab"]
STUDY_GOALS = [g[0] for g in build_map.GOALS if g[0] not in LAB_GOALS + ["site"]]
_lab, _lab_seen = _groups(LAB_GOALS)
_study, _study_seen = _groups(STUDY_GOALS)
_loose = [t for t in HUB if t[0] not in _lab_seen | _study_seen]
if _loose: raise SystemExit("hub tiles in no goal (add them to build_map.GOALS): " + ", ".join(t[0] for t in _loose))
_split = ('<details class="fold"><summary><h2>how the hubs split</h2></summary>'
          '<p><a href="study.html">~/study</a> is for learning a topic. <a href="lab.html">~/lab</a> is for doing it. '
          f'<a href="map.html">~/map</a> lists every page, and <kbd>Ctrl</kbd>+<kbd>P</kbd> searches them from anywhere.</p></details>')
page("lab.html", "lab :: 0xDay", f'<p class="cmd">ls ~/lab</p><h1>~/lab</h1><p>Practice that checks your answers. Reading first? <a href="study.html">./study</a>.</p>{_lab}{_split}', cur="lab",
     desc="0xDay hands-on hub: drills, games, simulators, detection rules, tools, cheatsheets and the homelab.")
page("study.html", "study :: 0xDay", f'<p class="cmd">ls ~/study</p><h1>~/study</h1><p>Pick one thing. Five minutes is enough: <a href="start.html">./start</a> tells you what is next. Ready to practice? <a href="lab.html">./lab</a>.</p>{_study}'
     f'<details class="fold"><summary><h2>everything else</h2></summary><div class="hub"><a class="tile" href="lab.html"><span class="tile__k">./lab</span><span class="tile__v">drills, tools, detections, homelab</span><span class="tile__n">hands-on</span></a><a class="tile" href="now.html"><span class="tile__k">./now</span><span class="tile__v">what I am on this month</span></a><a class="tile" href="roadmap.html"><span class="tile__k">./roadmap</span><span class="tile__v">future project ideas</span></a></div></details>{_split}', cur="study")

# ---------- for recruiters ----------
_best = [x for x in PROJECTS if x["slug"] in ("homelab", "it-lab", "wg2", "slammer", "hitek")] or PROJECTS[:5]
page("recruiters.html", "recruiters :: 0xDay", f'''<p class="cmd">cat ~/recruiters.txt</p><h1>~/recruiters</h1><p class="muted">// hiring? The clean resume and project list is on the <a href="index.html">recruiter site</a>. This site is my study notes and labs.</p>
<p>Short version: I'm {NAME}. I'm a computer science grad with a cybersecurity concentration, and I'm looking for IT support, SOC analyst or software roles. I'm aiming to take Security+ in Q1 2027.</p>
<h2>resume</h2>
<p>It's one resume with three views: IT support, cyber / SOC, and software / data. You can print any of them to PDF from your browser. If you want a file with contact details, message me on <a href="{LI}">LinkedIn</a>.</p>
<p><a class="tile" href="resume.html#it"><span class="tile__k">./resume</span><span class="tile__v">open the resume</span></a></p>
<h2>best work</h2>
<div class="cards">{"".join(card(x) for x in _best)}</div>
<p><a href="projects.html">all projects</a> &middot; <a href="deep-dives.html">deep-dives</a> &middot; <a href="homelab.html">homelab map</a> &middot; <a href="interview.html">project pitches</a></p>
<h2>proof</h2>
<ul class="ls"><li><a class="ls-row" href="certs.html"><span class="ls-title">certs</span><span class="ls-tags">Security+ progress</span></a></li><li><a class="ls-row" href="skills.html"><span class="ls-title">skills matrix</span><span class="ls-tags">levels with links to proof</span></a></li><li><a class="ls-row" href="ctf.html"><span class="ls-title">TryHackMe</span><span class="ls-tags">rooms completed</span></a></li><li><a class="ls-row" href="posts.html"><span class="ls-title">writeups</span><span class="ls-tags">malware, forensics, AD</span></a></li><li><a class="ls-row" href="{GH}"><span class="ls-title">github</span></a></li><li><a class="ls-row" href="{LI}"><span class="ls-title">linkedin</span></a></li></ul>
<p class="muted">Everything else here is my study notes: <a href="study.html">./study</a>.</p>''', cur="recruiters")

# ---------- phase 3: homelab map, attack chain, deep-dives ----------
import build_homelab
build_homelab.build(page, esc)

# ================= round 4 pages =================
page("tty.html", "tty1 :: 0xDay", '<div id="tty" class="tty" aria-label="0xDay shell"></div><noscript><p>TTY mode needs JavaScript. <a href="index.html">Back to the normal site</a>.</p></noscript>',
     htmlcls="tty-page", scripts=("tty.js",), desc="0xDay as a real shell.")
page("htop.html", "htop :: 0xDay", '<p class="cmd">htop --homelab</p><h1 class="sr-only">Homelab htop</h1><div id="htop" class="htop"></div>'
     '<p class="muted small">// simulated view of my Proxmox homelab. The VMs and what they do are real. The IPs, live numbers and packets are made up.</p>',
     scripts=("htop.js",), desc="htop-style dashboard of Nathan's homelab.")
page("desktop.html", "i3 :: 0xDay", '<div id="i3" class="i3" aria-label="tiling desktop"></div><noscript><p>The desktop needs JavaScript. <a href="index.html">Back</a>.</p></noscript>',
     htmlcls="i3-page", scripts=("desktop.js",), desc="0xDay as an i3 tiling desktop.")

import build_courses
COURSES = build_courses.build(page, esc)  # before ~/start: a start step links to courses.html
import build_roles
ROLES = build_roles.build(page)  # after courses: its routes link to course pages
import build_capstones
CAPSTONES = build_capstones.build(page, esc)  # after build_courses: reads its tier meta
import build_start
START = build_start.build(page, esc)  # last: its "if" hooks look for pages the other builders wrote
import build_ibm
IBM = build_ibm.build(page, esc)  # after everything it links to

# ---------- ~/map + finder index (reads the finished pages) ----------
MAP_N = build_map.build(page, esc, HUB)
print("map:", MAP_N, "pages indexed")

# ---------- search index for ~/ai/chat (reads the finished pages, so it runs last) ----------
CHAT_N, CHAT_BYTES = build_chat.index()
print("chat index:", CHAT_N, "chunks,", CHAT_BYTES // 1024, "KB")

# ---------- data for the ghost assistant ----------
data = {"name": NAME, "gh": GH, "li": LI,
        "posts": [{k: p[k] for k in ("slug", "title", "date", "tags")} for p in POSTS],
        "projects": PROJECTS,
        "skills": {k: v for k, v in facts if k in ("security", "infra", "langs")},
        "matrix": SKILLS["groups"], "certs": CERTS["certs"], "secplus": {"overall": overall, "domains": sp["domains"]},
        "now": NOW, "changelog": CHANGELOG[:5], "tags": {t: len(v) for t, v in TAGS.items()},
        "flags": {k: hashlib.sha256(v.encode()).hexdigest() for k, v in FLAGS.items()},
        "consoleFlag": FLAGS["console"].encode().hex(),
        "man": [{"slug": x["slug"], "name": x["name"], "summary": x["summary"], "groups": x["groups"]} for x in SHEETS],
        "ctf": CTF, "ctfstats": CTFSTATS, "thm": CERTS.get("thm_username"), "tools": [t["name"] for t in TOOLS], "detections": [d["name"] for d in DETS], "books": [{k: b[k] for k in ("title", "author", "status")} for b in BOOKS],
        "guides": [{"slug": k, "name": v[0]["name"]} for k, v in GUIDES.items()],
        "ai": [{"slug": c[0], "name": c[1]} for c in AI],
        "dist": [{"slug": c[0], "name": c[1]} for c in DIST],
        "drills": [{"slug": c[0], "name": c[1]} for c in DRILLS],
        "glossary": [{"t": t["t"], "d": t["d"]} for t in GLOSS],

        "careers": CAREERS["paths"],
        "interview": INTERVIEW["projects"],
        "basics": [{"slug": c[0], "name": c[1]} for c in BASICS],
        "code": [{"slug": c[0], "name": c[1]} for c in CODE],
        "cs": [{"slug": c[0], "name": c[1]} for c in CS],
        "cloud": [{"slug": c[0], "name": c[1]} for c in CLOUD],
        "langs": [{"slug": c[0], "name": c[1]} for c in LANGS],
        "rev": [{"slug": c[0], "name": c[1]} for c in REV],
        "adv": {k: [{"slug": c[0], "name": c[1]} for c in v] for k, v in ADV.items()},
        "sect": {k: [{"slug": c[0], "name": c[1]} for c in v] for k, v in SECT.items()},
        "history": [{"slug": c[0], "name": c[1]} for c in HISTORY],
        "cases": [{"slug": c[0], "name": c[1]} for c in CASES],
        "osdev": [{"slug": c[0], "name": c[1]} for c in OSDEV],
        "hardware": [{"slug": c[0], "name": c[1]} for c in HARDWARE],
        "math": [{"slug": c[0], "name": c[1]} for c in MATH],
        "webdev": [{"slug": c[0], "name": c[1]} for c in WEBDEV],
        "privacy": [{"slug": c[0], "name": c[1]} for c in PRIVACY],
        "secplus_objs": [{"id": o["id"], "title": o["title"]} for o in SP["objectives"]]}
open("data.js", "w").write("window.OXDAY=" + json.dumps(data) + ";\n")
print("built", len(POSTS), "posts,", len(PROJECTS), "projects,", len(TAGS), "tags,", len(GUIDES), "guides,", len(SP["objectives"]), "objectives,", NCARDS, "cards")
