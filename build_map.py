"""~/map: the whole site, grouped by goal, with a live filter; plus siteindex.js for the Ctrl+P finder.
Runs near the end of build.py, after every other page exists: it reads the finished HTML, so a new
chapter shows up here without any edit. To place a new section, add its hub key to a goal in GOALS below
(a hub key that is in no goal lands in 'everything else', so nothing can be orphaned from the map)."""
import os, re, json, html, hashlib

# (id, title, blurb, [keys]). A key is a ~/lab hub tile key or one of EXTRA below.
GOALS = [
    ("start", "start here", "Not sure where to begin? Take the roadmap, then pick a course.", ["study", "lab", "start", "courses", "transcript", "capstones", "log", "books", "sites"]),
    ("certs", "pass the certs", "Security+ first, then the optional certs. Notes, flashcards, practice and the cert plan.", ["secplus", "comptia", "certs", "glossary"]),
    ("jobs", "get hired", "Resume, role maps, interview prep, application tools and the portfolio.", ["recruiters", "resume", "projects", "roles", "careers", "interview", "jobs", "bullets", "skills"]),
    ("foundations", "learn the foundations", "Computing from the ground up: guides, networking basics, programming, CS theory, systems.", ["learn", "basics", "code", "cs", "langs", "bigo", "dist", "cloud", "history"]),
    ("offense", "learn security: offense and analysis", "Pentesting, web, reverse engineering and real exploit and malware case studies.", ["pentest", "web", "rev", "cases", "mobile", "sdl"]),
<<<<<<< HEAD
    ("defense", "learn security: defense and governance", "Detection engineering, crypto and GRC. The rules and checklists themselves are in the workbench below.", ["detect", "crypto", "grc"]),
    ("build", "build software", "Testing, DevOps, app development and product work.", ["qa", "devops", "appdev", "product", "webdev"]),
=======
    ("defense", "learn security: defense and governance", "Detection engineering, crypto and GRC. The rules and checklists themselves are in the workbench below.", ["detect", "crypto", "grc", "privacy"]),
    ("build", "build software", "Testing, DevOps, app development and product work.", ["qa", "devops", "appdev", "product"]),
>>>>>>> origin/main
    ("ai-sys", "AI, operating systems and hardware", "The long projects: AI and ML, a from-scratch OS, and hands-on hardware builds.", ["ai", "osdev", "hardware"]),
    ("practice", "practice and hands-on", "Drills, games, simulators and CTF rooms. Learn by doing; most of these check your answers.", ["dojo", "arcade", "drills", "ossim", "dbsim", "ctf", "weekly"]),
    ("workbench", "SOC and analyst workbench", "What you keep open on shift: detection rules, the toolbox, man-page cheatsheets, a hardening checklist and the incident report generator.", ["detections", "tools", "man", "harden", "report"]),
    ("lab", "homelab and the site as a machine", "The seven-VM homelab, how it is attacked and detected, and the shell and desktop views of this site.", ["homelab", "attack-chain", "htop", "tty", "desktop"]),
    ("site", "about 0xDay", "Writeups, deep-dives, tags, what I am on now, and site housekeeping.", ["blog", "deep-dives", "tags", "now", "roadmap", "resources", "changelog", "about", "sync"]),
]
# keys that are not ~/lab tiles: key -> (href, blurb, directory holding its pages or None)
EXTRA = {
    "study": ("study.html", "learning hub: guides, courses, certs, careers, reading", None),
    "lab": ("lab.html", "hands-on hub: drills, detections, tools, homelab", None),
    "recruiters": ("recruiters.html", "the 60-second version", None),
    "projects": ("projects.html", "builds, labs and challenges", None),
    "blog": ("posts.html", "writeups", "posts"),
    "deep-dives": ("deep-dives.html", "the two labs in full", None),
    "tags": ("tags.html", "posts and pages by tag", None),
    "now": ("now.html", "what I am on this month", None),
    "roadmap": ("roadmap.html", "future project ideas", None),
    "resources": ("resources.html", "outside links", None),
    "changelog": ("changelog.html", "what changed and when", None),
    "about": ("about.html", "who runs this", None),
    "sync": ("sync.html", "back up or move your browser progress", None),
}
SKIP = {"404.html", "map.html"}

def _title(s, fn):
    m = re.search(r"<title>(.*?)</title>", s, re.S)
    t = html.unescape(m.group(1)) if m else fn
    parts = [x.strip() for x in t.split("::") if x.strip() and x.strip() != "0xDay"]
    if len(parts) > 1 and parts[-1].startswith("~/"): parts = parts[:-1]
    t = " :: ".join(parts[:2]) if len(parts) > 1 else (parts[0] if parts else fn)
    h = re.search(r"<h1[^>]*>(.*?)</h1>", s, re.S)
    h = re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", "", h.group(1)))).strip() if h else ""
    if fn.startswith("wazuh") or t.startswith("man "):  # man pages: the h1 carries the summary
        t = h or t
    elif re.match(r"^(Security\+|CompTIA)", t) and h and not h.startswith(t): t = f"{t} {re.sub(r'^[0-9.]+ ', '', h)}"
    return (t[:110] + "...") if len(t) > 113 else (t or fn)

def scan():
    pages = {}
    for r, ds, fs in os.walk("."):
        ds[:] = sorted(x for x in ds if x not in (".git", "os-src", "content", "scripts", "s3cr3t", "node_modules"))
        for f in sorted(fs):
            if not f.endswith(".html"): continue
            p = os.path.relpath(os.path.join(r, f), ".")
            if p in SKIP: continue
            pages[p] = _title(open(p).read(), f)
    return pages

def build(page, esc, HUB):
    pages = scan()
    # siteindex.js for the finder: [path, title]
    idx = [[p, t] for p, t in pages.items()]
    js = "window.OXINDEX=" + json.dumps(idx, separators=(",", ":")) + ";\n"
    open("siteindex.js", "w").write(js)
    by = {t[0]: t for t in HUB}
    for k, (h, d, dr) in EXTRA.items():
        by.setdefault(k, (k, h, d, ""))
    assigned = set(k for g in GOALS for k in g[3])
    goals = list(GOALS)
    rest = [k for k in by if k not in assigned]
    if rest: goals.append(("rest", "everything else", "Pages that are not placed in a goal yet.", rest))
    used = set(); seen_keys = set(); out = ""; toc = ""
    for gid, gname, blurb, keys in goals:
        items = ""
        for k in keys:
            if k not in by or k in seen_keys: continue
            seen_keys.add(k)
            _, href, desc, cnt = by[k]
            dr = EXTRA[k][2] if k in EXTRA else k
            sub = []
            if dr:
                sub = [(p, t) for p, t in pages.items() if p.startswith(dr + "/")]
                used.update(p for p, _ in sub)
            used.add(href)
            if href.startswith("http") is False and href in pages: pass
            head = f'<a href="{href}">./{esc(k)}</a> <span class="muted">// {esc(desc)}</span>' + (f' <span class="tile__n">{esc(cnt)}</span>' if cnt else "")
            if sub:
                lis = "".join(f'<li><a href="{p}">{esc(t)}</a></li>' for p, t in sub)
                items += f'<details class="mp__sec" data-k="{esc(k)}"><summary>{head} <span class="muted small">[{len(sub)} pages]</span></summary><ul class="mp__list">{lis}</ul></details>'
            else:
                items += f'<div class="mp__sec mp__one" data-k="{esc(k)}">{head}</div>'
        if not items: continue
        toc += f'<a class="tagchip" href="#{gid}">{esc(gname)}</a> '
        out += f'<section class="mp__goal" id="{gid}"><h2># {esc(gname)}</h2><p class="muted">{esc(blurb)}</p>{items}</section>'
    # any page that no goal reaches (new top-level pages): list so nothing is orphaned
    left = [(p, t) for p, t in pages.items() if p not in used and "/" not in p]
    if left:
        out += '<section class="mp__goal" id="misc"><h2># other pages</h2>' + "".join(f'<div class="mp__sec mp__one"><a href="{p}">{esc(t)}</a> <span class="muted">// {p}</span></div>' for p, t in left) + "</section>"
    v = hashlib.sha1(open("map.js").read().encode()).hexdigest()[:8]
    body = (f'<p class="cmd">ls -R ~ | grep -i <span id="mp-q-echo"></span></p><h1>~/map</h1>'
            f'<p>Every page on the site ({len(pages)}), grouped by what you are trying to do. Type to filter; a match opens its section. '
            f'The fuzzy finder (<kbd>Ctrl</kbd>+<kbd>P</kbd> or <kbd>/</kbd>) searches the same list from any page.</p>'
            f'<form class="mp__bar" onsubmit="return false"><label for="mp-q">&gt;</label><input id="mp-q" type="search" placeholder="filter pages, e.g. sigma, subnet, kerberos" autocomplete="off" spellcheck="false"><button class="btn" type="button" id="mp-open">[ expand all ]</button></form>'
            f'<p class="mp__toc small">{toc}</p><p class="muted small" id="mp-count" aria-live="polite"></p><div id="mp-body">{out}</div>')
    page("map.html", "map :: 0xDay", body, cur="map", desc="Every page on 0xDay, grouped by goal, with a live filter.", scripts=("map.js",))
    return len(pages)
