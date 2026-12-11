"""Builds the standalone recruiter site into ./recruiter/ (self-contained: html + style.css + resume.js).

Source of truth: content/resume.json and content/projects.json (same as the learning site).
To host it as its own site, copy the contents of recruiter/ to the root of a new repo and rebuild with
  RECRUITER_URL=https://<new-url>/ python3 build.py
"""
import json, os, html, hashlib

LEARN = "https://nrodrigue2004.github.io/0xday/"
RECRUIT = os.environ.get("RECRUITER_URL", LEARN + "recruiter/")
if not RECRUIT.endswith("/"): RECRUIT += "/"
GH = "https://github.com/nrodrigue2004"
LI = "https://www.linkedin.com/in/nathan-rodrigue-669795249/"
THM = "https://tryhackme.com/p/nrodr34"
FULL = "Nathan Rodrigue"
OUT = "recruiter"
esc = lambda s: html.escape(str(s), quote=True)

CSS = """:root{--bg:#fff;--fg:#1c1f24;--mut:#5d6570;--line:#d9dde3;--acc:#0a5c36;--card:#f5f7f9}
@media(prefers-color-scheme:dark){:root{--bg:#111418;--fg:#e8eaed;--mut:#9aa3ad;--line:#2a3038;--acc:#5fd39a;--card:#181c22}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:17px/1.6 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:46rem;margin:0 auto;padding:1.2rem 1.2rem 4rem}
a{color:var(--acc)}h1{font-size:2rem;margin:.2rem 0}h2{font-size:1.1rem;margin:2.2rem 0 .6rem;text-transform:uppercase;letter-spacing:.06em;color:var(--mut)}
nav{display:flex;gap:1.2rem;align-items:center;flex-wrap:wrap;padding:.4rem 0 1rem;border-bottom:1px solid var(--line);margin-bottom:1.5rem}
nav .brand{font-weight:700;margin-right:auto;text-decoration:none;color:var(--fg)}nav a[aria-current]{font-weight:700}
.lead{font-size:1.2rem}.muted{color:var(--mut)}
.btns{display:flex;gap:.6rem;flex-wrap:wrap;margin:1rem 0}
.btn,.rs-role{display:inline-block;padding:.5rem 1rem;border:1.5px solid var(--acc);border-radius:8px;text-decoration:none;font-weight:600;background:none;color:var(--acc);font:inherit;font-weight:600;cursor:pointer}
.btn:hover,.rs-role:hover,.rs-role[aria-current]{background:var(--acc);color:var(--bg)}
.cards{display:grid;gap:.8rem}.card{border:1px solid var(--line);background:var(--card);border-radius:10px;padding:.8rem 1rem}
.card h3{margin:0 0 .2rem;font-size:1.05rem}.card p{margin:.2rem 0}.tags{font-size:.85rem;color:var(--mut)}
.facts{display:grid;grid-template-columns:repeat(auto-fit,minmax(11rem,1fr));gap:.8rem;margin:1rem 0}
.facts div{border-left:3px solid var(--acc);padding-left:.8rem}.facts b{display:block}
.rs-item{margin:.6rem 0 1.1rem}.rs-head{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap}
.rs-skills div{margin:.25rem 0}.rs-skills .k{font-weight:700;margin-right:.4rem}
.rs-headline{font-size:1.1rem}details{margin:.8rem 0}summary{cursor:pointer;font-weight:600}
footer{margin-top:3rem;padding-top:1rem;border-top:1px solid var(--line);color:var(--mut);font-size:.9rem}
.learn{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:.8rem 1rem;margin-top:2rem}
@media print{nav,.no-print,footer,.learn{display:none}.wrap{padding:0}body{font-size:11pt;background:#fff;color:#000}h2{margin:1rem 0 .3rem}.rs-view[hidden]{display:none}}
"""

def build(RESUME, PROJECTS, now=None):
    _build(RESUME, PROJECTS, "", OUT)
    _build(RESUME, PROJECTS, "recruiter/", ".", only=("index.html",))

def _build(RESUME, PROJECTS, pre, outdir, only=None):
    os.makedirs(OUT, exist_ok=True)
    r = RESUME
    def page(fn, title, body, cur, desc):
        if only and fn not in only: return
        nav = "".join(f'<a href="{h}"{" aria-current=\"page\"" if k == cur else ""}>{k}</a>'
                      for k, h in (("home", "index.html" if not pre else "index.html"), ("resume", pre + "resume.html"), ("projects", pre + "projects.html")))
        scripts = f'<script src="{pre}resume.js" defer></script>' if cur == "resume" else ""
        out = f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{esc(title)}</title><meta name="description" content="{esc(desc)}">
<link rel="canonical" href="{(LEARN if pre else RECRUIT) + (fn if fn != 'index.html' else '')}">
<link rel="stylesheet" href="{pre}style.css?v={V}">{scripts}</head>
<body><div class="wrap">
<nav aria-label="Main"><a class="brand" href="index.html">{FULL}</a>{nav}</nav>
<main>{body}</main>
<footer>{FULL} · <a href="{GH}">GitHub</a> · <a href="{LI}">LinkedIn</a> · <a href="{THM}">TryHackMe</a><br>
Study notes and labs live on <a href="{LEARN}hub.html">0xDay</a>.</footer>
</div></body></html>'''
        open(f"{outdir}/{fn}", "w").write(out)

    def card(p):
        u = p["url"]; link = u if u.startswith("http") else LEARN + u
        t = " · ".join(p.get("tags", [])[:4])
        return (f'<div class="card"><h3><a href="{esc(link)}">{esc(p["name"])}</a></h3>'
                f'<p>{esc(p["desc"])}</p><p class="tags">{esc(t)}</p></div>')

    built = [p for p in PROJECTS if p["status"] in ("active", "done")]
    featured = [p for p in built if p["slug"] in ("homelab", "it-lab", "wg2", "hitek", "roomr")]

    # resume views
    base = {p["name"]: p for p in r["projects"]}
    def items(its, key, when=False):
        o = ""
        for e in its:
            w = f'<span class="muted">{esc(e["when"])}</span>' if when and e.get("when") else ""
            o += f'<div class="rs-item"><div class="rs-head"><strong>{esc(e[key])}</strong>{w}</div><ul>' + "".join(f"<li>{esc(b)}</li>" for b in e["bullets"]) + "</ul></div>"
        return o
    edu = "".join(f'<div class="rs-item"><strong>{esc(e["school"])}</strong><div>{esc(e["degree"])}</div><div class="muted">{esc(e["detail"])}</div></div>' for e in r["education"])
    def view(role):
        prj = [{"name": p["name"], "bullets": p.get("bullets") or base[p["name"]]["bullets"]} for p in role["projects"]] if role.get("projects") else r["projects"]
        sk = role.get("skills") or r["skills"]
        secs = {"education": f"<h2>education</h2>{edu}", "experience": f"<h2>experience</h2>{items(r['experience'], 'title', True)}",
                "projects": f"<h2>projects</h2>{items(prj, 'name')}",
                "skills": '<h2>skills</h2><div class="rs-skills">' + "".join(f'<div><span class="k">{esc(k)}</span>{esc(v)}</div>' for k, v in sk.items()) + "</div>"}
        order = role.get("order") or ["education", "experience", "projects", "skills"]
        return (f'<section class="rs-view" data-role="{role["key"]}"{"" if role["key"] == "all" else " hidden"}>'
                f'<p class="rs-headline">{esc(role.get("headline") or r["headline"])}</p>{"".join(secs[k] for k in order)}</section>')
    roles = r["roles"]
    rb = "".join(f'<a class="rs-role" href="#{x["key"]}" data-role="{x["key"]}" data-hint="{esc(x["hint"])}"{" aria-current=\"true\"" if x["key"] == "all" else ""}>{esc(x["label"]).replace("dev","Software / Data") if x["key"]=="dev" else esc(x["label"])}</a>' for x in roles)

    page("resume.html", f"Resume · {FULL}",
         f'''<h1>{FULL}</h1><p class="muted"><a href="{GH}">GitHub</a> · <a href="{LI}">LinkedIn</a> · message me on LinkedIn for contact details</p>
<div class="no-print"><p class="muted">Pick the role you are hiring for:</p><div class="btns" role="group" aria-label="Role">{rb}</div>
<p class="muted rs-hint" aria-live="polite">{esc(roles[0]["hint"])}</p>
<button class="btn" type="button" onclick="window.print()">Print / save as PDF</button></div>
{"".join(view(x) for x in roles)}''', "resume", f"Resume of {FULL}: IT, cybersecurity and software / data views.")

    byc = {"cyber": "Cybersecurity", "it": "IT", "software": "Software"}
    sections = ""
    for k, label in byc.items():
        ps = [p for p in built if p["category"] == k]
        if ps: sections += f'<h2>{label}</h2><div class="cards">{"".join(card(p) for p in ps)}</div>'
    page("projects.html", f"Projects · {FULL}", f'<h1>Projects</h1><p class="muted">Finished and active work. Each links to code or a write-up.</p>{sections}', "projects", f"Projects by {FULL}.")

    page("index.html", f"{FULL} · IT, SOC and software", f'''<h1>{FULL}</h1>
<p class="lead">CS student (cybersecurity concentration) looking for IT support, SOC analyst or software roles.</p>
<div class="btns"><a class="btn" href="{pre}resume.html#it">IT resume</a><a class="btn" href="{pre}resume.html#cyber">Cyber / SOC resume</a><a class="btn" href="{pre}resume.html#dev">Software / Data resume</a></div>
<div class="facts"><div><b>Education</b>B.S. Computer Science, LSU</div><div><b>Studying</b>Security+, target Q1 2027</div><div><b>Hands-on</b>7-VM homelab, malware and forensics labs</div></div>
<h2>Best work</h2><div class="cards">{"".join(card(p) for p in featured)}</div>
<p><a href="{pre}projects.html">All projects</a></p>
<h2>Find me</h2><p><a href="{LI}">LinkedIn</a> · <a href="{GH}">GitHub</a> · <a href="{THM}">TryHackMe</a></p>
<div class="learn"><b>Want to see how I study?</b><br>My notes, labs and courses are on <a href="{LEARN}hub.html">0xDay</a>.</div>''',
         "home", f"{FULL}: IT support, SOC analyst and software roles. Resume and projects.")

    if only: return
    js = open("resume.js").read().replace("'> ' + b.dataset.hint", "b.dataset.hint")
    open(f"{OUT}/resume.js", "w").write(js)
    open(f"{OUT}/style.css", "w").write(CSS)
    open(f"{OUT}/robots.txt", "w").write(f"User-agent: *\nAllow: /\n")
    open(f"{OUT}/404.html", "w").write(f'<!doctype html><meta charset="utf-8"><title>Not found</title><p>Not found. <a href="{RECRUIT}">Home</a></p>')

V = hashlib.sha1(CSS.encode()).hexdigest()[:8]
