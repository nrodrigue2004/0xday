"""~/privacy: anonymity and privacy, attacker and defender sides, for authorized use. Called from build.py. Standard library only.

Chapters live in content/privacy/<slug>.txt, same format as the ~/learn guides (see build_learn.py).
A chapter's :: ref is published as a cheatsheet (header: sheet: <slug>). Order and blurbs are in CHAPTERS below.
Labs are simulated and use fictional data.
"""
import os, html
import build_learn as L

esc = html.escape
CHAPTERS = [
 [
  "priv-threat-model",
  "threat modeling",
  "Who you hide from and what a tool really buys you. Lab: rank a newsroom's assets by risk"
 ],
 [
  "priv-vpn-dns",
  "VPN and DNS",
  "What a VPN moves, not removes, and the leaks that undo it. Lab: count DNS leaks"
 ],
 [
  "priv-tor",
  "Tor",
  "How onion routing works, where it fails, and how defenders see it. Lab: spot a correlating relay operator"
 ],
 [
  "priv-identifiers",
  "MAC and fingerprints",
  "MAC randomisation and spoofing, browser fingerprints, account linking. Lab: find a spoofed MAC"
 ],
 [
  "priv-metadata",
  "metadata",
  "EXIF, documents, style and timing, and how to strip them. Lab: count location tags in a photo"
 ],
 [
  "priv-opsec-failures",
  "how people get identified",
  "Public case patterns: human error beats broken crypto. Lab: find the one direct login"
 ],
 [
  "priv-defend-detect",
  "defend and detect",
  "Cut your own tracking, flag anonymised access fairly. Lab: count Tor logins"
 ],
 [
  "priv-ethics-careers",
  "law, ethics, careers",
  "Scope, authorisation and the jobs that use this. Lab: find out-of-scope targets"
 ]
]
SHEET_DEFAULTS = {
 "privacy": [
  "privacy",
  "Privacy and anonymity checks: DNS leaks, Tor, MAC and metadata inspection on your own devices"
 ]
}
HOWMAP = {"shell": ("sandbox shell", "Solve it in the sandbox. Type <code>hint</code> when stuck and <code>submit &lt;answer&gt;</code> when you have it. Everything is simulated."),
          "ticket": ("ticket queue", "Open the attachments, investigate in the console, then resolve the ticket with your answer. Everything is simulated.")}


def build(page, SHEETS):
    os.makedirs("privacy", exist_ok=True)
    chs = [(s, n, b, L.parse_guide(open(f"content/privacy/{s}.txt").read())) for s, n, b in CHAPTERS]
    for s, n, b, g in chs:  # publish :: ref blocks as cheatsheets
        if not g.get("ref"): continue
        tgt = g["meta"].get("sheet", "privacy")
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
            g["meta"].setdefault("sheet", "privacy")
            nav += '<a href="#ref" class="tier tier--ref" data-tier="ref"><span class="tier__n">+</span>ref</a>'
            secs += L.ref_html(g, slug)
        pv = chs[i - 1] if i else None
        nx = chs[i + 1] if i + 1 < len(chs) else None
        pager = '<nav class="pager">' + (f'<a href="{pv[0]}.html">&lt; {esc(pv[1])}</a>' if pv else "<span></span>") + (f'<a href="{nx[0]}.html">{esc(nx[1])} &gt;</a>' if nx else "<span></span>") + "</nav>"
        body = f'''<p class="cmd">privacy --chapter {slug}</p>
<h1>~/privacy/{slug}</h1>
<p>{L.inline(g["meta"].get("tagline", ""))}</p>
<nav class="tiers" aria-label="levels">{nav}</nav>
<div class="learn" data-skill="{slug}">
<div class="learn__doc">{secs}{pager}<p><a href="../privacy.html">cd ~/privacy</a></p></div>
{'<aside class="learn__lab"><div id="sandbox" class="term sb"></div><noscript><p>The sandbox needs JavaScript.</p></noscript></aside>' if lab else ""}
</div>
{f'<script type="application/json" id="lab-data">{lab}</script>' if lab else ""}'''
        page(f"privacy/{slug}.html", f"{name} :: ~/privacy :: 0xDay", body, depth=1, cur="learn", htmlcls="wide" if lab else "",
             scripts=("sandbox.js", "learn.js") if lab else ("learn.js",), desc=f"Hardware projects, {name}: {blurb}.")
    rows = "".join(
        f'''<li class="guiderow" data-skill="{s}"><a class="ls-row" href="privacy/{s}.html"><span class="ls-perm gprog">[----]</span><span class="ls-title">{esc(n)} <span class="muted small">{esc(b)}</span></span><span class="ls-tags">{g["lab"].get("style", "shell") if g["lab"].get("brief") else "read"}</span></a></li>'''
        for s, n, b, g in chs)
    page("privacy.html", "privacy and anonymity :: 0xDay", f'''<p class="cmd">ls ~/privacy</p><h1>~/privacy</h1>
<p>How anonymity really works, from both sides: <strong>what an attacker or investigator can see</strong> and <strong>how a defender or ordinary person protects against it</strong>. Eight chapters, each <strong>simple, mid, complex</strong> with a lab: threat modeling, VPN and DNS, Tor, MAC addresses and fingerprints, metadata, how people actually get identified, defending and detecting, and the law and careers.</p>
<p class="callout">This is for protecting your own privacy, journalism and research safety, building defences and understanding investigations. It is <strong>authorized-use only</strong>: your own devices, accounts and lab. It does not teach evading law enforcement while committing crimes. Labs are simulated. Commands are on <a href="man/privacy.html">man privacy</a>.</p>
<ul class="ls guides">{rows}</ul>
<p class="muted small">progress: <span class="bar__on">[####]</span> = all levels read (plus lab solved, if any). Saved in your browser.</p>''',
         cur="learn", scripts=("learn.js",), desc="Privacy and anonymity from the attacker and defender side: threat models, VPN and DNS leaks, Tor, MAC and fingerprints, metadata, case patterns, detection and ethics, with labs.")
    return chs
