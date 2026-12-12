"""Recruiter site: the same terminal/TUI look as the rest of 0xDay, trimmed to hiring-relevant pages.

Root index.html is the recruiter home (resumes link there). Other pages live in recruiter/.
Pages: home, resume (role buttons), projects, write-ups, about. Contact = GitHub/LinkedIn/TryHackMe only.
Source of truth: content/resume.json, content/projects.json, content/posts.json. Uses build.page() for the shell.
"""
import os, html

LEARN = "https://nrodrigue2004.github.io/0xday/"
GH = "https://github.com/nrodrigue2004"
LI = "https://www.linkedin.com/in/nathan-rodrigue-669795249/"
THM = "https://tryhackme.com/p/nrodr34"
FULL = "Nathan Rodrigue"   # last name on the resume page only
esc = lambda s: html.escape(str(s), quote=True)
FEATURED = ("homelab", "it-lab", "wg2", "hitek", "roomr")
NOWRITE = {"hello-world"}


def build(page, RESUME, PROJECTS, POSTS):
    for old in ("style.css", "404.html", "robots.txt", "resume.js", "index.html", "projects.html", "resume.html"):
        f = f"recruiter/{old}"
        if os.path.exists(f): os.remove(f)
    os.makedirs("recruiter", exist_ok=True)
    r = RESUME
    built = [p for p in PROJECTS if p["status"] in ("active", "done")]

    def ctx(pre):
        # pre = "" for the root page, "../" for pages inside recruiter/
        into = "recruiter/" if pre == "" else ""
        menu = [("home", pre + "index.html"), ("resume", into + "resume.html"), ("projects", into + "projects.html"),
                ("write-ups", into + "writeups.html"), ("about", into + "about.html"), ("study-notes", pre + "hub.html")]
        foot = (f'<a href="{pre}index.html">home</a> <a href="{into}resume.html">resume</a> <a href="{into}projects.html">projects</a> '
                f'<a href="{into}writeups.html">write-ups</a> <a href="{GH}">github</a> <a href="{LI}">linkedin</a> <a href="{THM}">tryhackme</a> '
                f'<a href="{pre}hub.html">study notes</a>')
        return menu, foot, into

    def put(fn, title, body, cur, desc, scripts=()):
        pre = "" if "/" not in fn else "../"
        menu, foot, _ = ctx(pre)
        page(fn, title, body, root=pre, cur=cur, desc=desc, scripts=scripts, htmlcls="hire", menu=menu, foot=foot, logo=pre + "index.html")

    def link(u, pre):
        return u if u.startswith("http") else pre + u

    def card(p, pre):
        tags = " ".join("#" + t for t in p.get("tags", [])[:4])
        return (f'<article class="card"><div class="card__top"><span class="muted">./{esc(p["slug"])}</span>'
                f'<span class="status status--{p["status"]}">{p["status"]}</span></div>'
                f'<h3><a href="{esc(link(p["url"], pre))}">{esc(p["name"])}</a></h3><p>{esc(p["desc"])}</p><p class="card__tags">{esc(tags)}</p></article>')

    # ---------- home ----------
    pre, into = "", "recruiter/"
    featured = [p for p in built if p["slug"] in FEATURED]
    put("index.html", "Nathan · IT, SOC and software", f'''<section class="term" aria-label="Intro">
  <div class="term__bar"><span class="dot r"></span><span class="dot y"></span><span class="dot g"></span><span class="term__title">nathan@0xday: ~/hire</span></div>
  <div class="term__body">
    <p class="cmd">whoami</p>
    <h1>Nathan</h1>
    <p>Computer science student (cybersecurity concentration, LSU). Looking for IT support, SOC analyst or software roles.</p>
    <p class="cmd">cat resume.txt --role</p>
    <ul class="ls">
      <li><a class="ls-row" href="{into}resume.html#it"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">IT support</span><span class="ls-tags">help desk, AD, Windows, networking</span></a></li>
      <li><a class="ls-row" href="{into}resume.html#cyber"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">Cyber / SOC</span><span class="ls-tags">detection, forensics, malware</span></a></li>
      <li><a class="ls-row" href="{into}resume.html#dev"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">Software / Data</span><span class="ls-tags">apps, databases, tooling</span></a></li>
    </ul>
    <p class="cmd">cat facts.txt</p>
    <ul class="ls">
      <li class="ls-row"><span class="ls-perm">edu</span><span class="ls-title">B.S. Computer Science, LSU</span></li>
      <li class="ls-row"><span class="ls-perm">cert</span><span class="ls-title">Security+ (SY0-701)</span><span class="ls-tags">in progress, exam Q1 2027</span></li>
      <li class="ls-row"><span class="ls-perm">lab</span><span class="ls-title">Seven-VM homelab</span><span class="ls-tags">Proxmox, AD, SIEM, malware and forensics</span></li>
    </ul>
  </div>
</section>
<h2>best work</h2>
<div class="cards">{"".join(card(p, pre) for p in featured)}</div>
<p><a href="{into}projects.html">all projects</a> &middot; <a href="{into}writeups.html">write-ups</a></p>
<section class="quick">
  <a class="tile tile--go" href="{into}resume.html"><span class="tile__k">./resume</span><span class="tile__v">IT, cyber and software views</span></a>
  <a class="tile" href="{LI}"><span class="tile__k">./linkedin</span><span class="tile__v">message me for contact details</span></a>
  <a class="tile" href="{GH}"><span class="tile__k">./github</span><span class="tile__v">code for every project</span></a>
  <a class="tile" href="{THM}"><span class="tile__k">./tryhackme</span><span class="tile__v">lab rooms and rank</span></a>
  <a class="tile" href="hub.html"><span class="tile__k">./study-notes</span><span class="tile__v">how I learn: guides, drills, labs</span></a>
</section>''', "home", "Nathan: IT support, SOC analyst and software roles. Resume and projects.")

    # ---------- resume ----------
    pre, into = "../", ""
    base = {p["name"]: p for p in r["projects"]}
    def items(its, key, when=False):
        o = ""
        for e in its:
            w = f'<span class="muted">{esc(e["when"])}</span>' if when and e.get("when") else ""
            o += f'<div class="rs-item"><div class="rs-head"><strong>{esc(e[key])}</strong>{w}</div><ul>' + "".join(f"<li>{esc(b)}</li>" for b in e["bullets"]) + "</ul></div>"
        return o
    edu = "".join(f'<div class="rs-item"><div class="rs-head"><strong>{esc(e["school"])}</strong></div><div>{esc(e["degree"])}</div><div class="muted">{esc(e["detail"])}</div></div>' for e in r["education"])
    def view(role):
        prj = [{"name": p["name"], "bullets": p.get("bullets") or base[p["name"]]["bullets"]} for p in role["projects"]] if role.get("projects") else r["projects"]
        sk = role.get("skills") or r["skills"]
        secs = {"education": f"<h2>education</h2>{edu}", "experience": f"<h2>experience</h2>{items(r['experience'], 'title', True)}",
                "projects": f"<h2>projects</h2>{items(prj, 'name')}",
                "skills": '<h2>skills</h2><div class="rs-skills">' + "".join(f'<div><span class="k">{esc(k)}</span> {esc(v)}</div>' for k, v in sk.items()) + "</div>"}
        order = role.get("order") or ["education", "experience", "projects", "skills"]
        return (f'<section class="rs-view" data-role="{role["key"]}"{"" if role["key"] == "all" else " hidden"}>'
                f'<p class="rs-headline">{esc(role.get("headline") or r["headline"])}</p>{"".join(secs[k] for k in order)}</section>')
    roles = r["roles"]
    rb = "".join(f'<a class="rs-role" href="#{x["key"]}" data-role="{x["key"]}" data-hint="{esc(x["hint"])}"{" aria-current=\"true\"" if x["key"] == "all" else ""}>[ {"Software / Data" if x["key"] == "dev" else esc(x["label"])} ]</a>' for x in roles)
    put("recruiter/resume.html", f"resume :: {FULL}", f'''<p class="cmd no-print">cat ~/resume.txt --role <span class="rs-cur">all</span></p>
<div class="rs-roles no-print" role="group" aria-label="Pick a role">
<span class="muted">// pick the role you are hiring for</span>
<div class="rs-role-btns">{rb}</div>
<p class="rs-hint muted" aria-live="polite">&gt; {esc(roles[0]["hint"])}</p>
</div>
<div class="resume">
<div class="rs-top"><h1>{FULL}</h1><button class="btn no-print" type="button" onclick="window.print()">[ print / save as PDF ]</button></div>
<p class="rs-links"><a href="{GH}">github</a> · <a href="{LI}">linkedin</a> · message me on LinkedIn for contact details</p>
{"".join(view(x) for x in roles)}
</div>''', "resume", f"Resume of {FULL}: IT, cybersecurity and software / data views.", scripts=("resume.js",))

    # ---------- projects ----------
    names = {"cyber": "Cyber", "it": "IT", "software": "Software / Data"}
    sec = ""
    for k, label in names.items():
        ps = [p for p in built if p["category"] == k]
        if ps: sec += f'<h2>{label}</h2><div class="cards">{"".join(card(p, pre) for p in ps)}</div>'
    put("recruiter/projects.html", "projects :: Nathan",
        f'<p class="cmd">ls ~/projects</p><h1>~/projects</h1><p class="muted">// finished and active work. Each links to code or a write-up.</p>{sec}',
        "projects", "Projects by Nathan.")

    # ---------- write-ups ----------
    rows = "".join(
        f'<li><a class="ls-row" href="../posts/{p["slug"]}.html"><span class="ls-perm">-rw-r--r--</span><span class="ls-title">{esc(p["title"])}</span>'
        f'<span class="ls-tags">{" ".join("#" + t for t in p["tags"][:2])}</span></a></li>'
        for p in POSTS if p["slug"] not in NOWRITE)
    put("recruiter/writeups.html", "write-ups :: Nathan",
        f'<p class="cmd">ls ~/write-ups</p><h1>~/write-ups</h1><p class="muted">// malware teardowns, forensics, lab builds and app projects.</p><ul class="ls">{rows}</ul>',
        "write-ups", "Technical write-ups by Nathan.")

    # ---------- about ----------
    put("recruiter/about.html", "about :: Nathan", f'''<p class="cmd">cat about.txt</p><h1>~/about</h1>
<p>I'm Nathan. I'm finishing a B.S. in Computer Science at LSU with a cybersecurity concentration. I'm looking for entry-level IT support, SOC analyst or software roles.</p>
<h2>what I have done</h2>
<ul><li>Built and run a seven-VM homelab: pfSense, Active Directory, Security Onion, Kali and vulnerable targets.</li>
<li>Reverse engineered malware samples in Ghidra and wrote up the results.</li>
<li>Worked a digital forensics case from disk images and a PCAP.</li>
<li>Built apps in Flutter, Spring Boot and Java, plus a relational database design.</li></ul>
<h2>currently</h2>
<p>Studying for Security+ (SY0-701), exam target Q1 2027. I keep my study notes and labs on the <a href="../hub.html">study side of this site</a>.</p>
<h2>find me</h2>
<p><a href="{LI}">LinkedIn</a> · <a href="{GH}">GitHub</a> · <a href="{THM}">TryHackMe</a></p>''', "about", "About Nathan.")
