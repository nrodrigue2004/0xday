"""~/roles: the 15 common CS-degree jobs mapped to the site: what listings ask, the ordered route through the site,
the free toolbox, hands-on practice, a portfolio idea and what the site cannot give you. Called from build.py.
Data: content/roles.json (hrefs are checked against built pages, so call this after every section is built)."""
import json, os, html

esc = html.escape
FAM = {"build": "build software", "it": "IT, infrastructure and operations", "data": "data and AI", "cyber": "security", "business": "business-facing technical roles"}


def build(page):
    roles = json.load(open("content/roles.json"))["roles"]
    for r in roles:
        for t, h in r["route"] + r["lab"]:
            assert os.path.exists(h.split("#")[0]), f"roles: {r['slug']} links to missing {h}"
    li = lambda items: "".join(f"<li>{esc(x)}</li>" for x in items)
    links = lambda items: "".join(f'<li><a href="{h}">{esc(t)}</a></li>' for t, h in items)
    toc = "".join(f'<li class="guiderow"><a class="ls-row" href="#{r["slug"]}"><span class="ls-perm">[{i + 1:02d}]</span><span class="ls-title">{esc(r["title"])} <span class="muted small">{esc(r["summary"])}</span></span><span class="ls-tags">{r["family"]}</span></a></li>' for i, r in enumerate(roles))
    secs = ""
    for i, r in enumerate(roles):
        secs += f'''<section id="{r["slug"]}"><h2># {i + 1:02d} {esc(r["title"])}</h2>
<p>{esc(r["summary"])}</p>
<h3>what listings usually ask</h3><ul>{li(r["asks"])}</ul>
<h3>route through the site, in order</h3><ol>{links(r["route"])}</ol>
<h3>toolbox (free)</h3><ul>{"".join(f"<li><strong>{esc(n)}</strong>: {esc(w)}</li>" for n, w in r["tools"])}</ul>
<h3>hands-on here</h3><ul>{links(r["lab"])}</ul>
<p><strong>proof for your resume:</strong> {esc(r["proof"])}</p>
<p><strong>certs:</strong> {esc(r["certs"])}</p>
<p class="callout"><strong>what the site cannot give you:</strong> {esc(r["gap"])}</p>
</section>'''
    page("roles.html", "roles :: 0xDay", f'''<p class="cmd">ls ~/roles</p><h1>~/roles</h1>
<p>Fifteen common jobs a CS degree leads to, each mapped to this site: what a listing usually wants, the order to read things in, the free tools to install, the labs to run, and one portfolio piece that proves it. Pick a job, follow its route, keep a repo.</p>
<p class="callout">This site gets you the knowledge and the proof. It cannot give you production experience, so each role lists what to substitute. Use <a href="jobs.html">~/jobs</a> and <a href="bullets.html">~/bullets</a> when you start applying.</p>
<ul class="ls guides">{toc}</ul>
{secs}''', cur="learn", desc="Fifteen CS-degree jobs mapped to the site: skills, route, tools, labs and portfolio ideas.")
    return roles
