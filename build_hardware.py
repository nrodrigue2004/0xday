"""~/hardware: hands-on hardware projects (local LLM server, knowledge base, Raspberry Pi, voice assistant, solar power). Called from build.py. Standard library only.

Chapters live in content/hardware/<slug>.txt, same format as the ~/learn guides (see build_learn.py).
A chapter's :: ref is published as a cheatsheet: set "sheet: <slug>" (and optionally "sheet_name", "sheet_summary") in the header;
chapters that share a slug are merged into one man page. Order and blurbs are in CHAPTERS below.
Labs are simulated: no real device, account or key is involved. The guides cover real hardware, with safety and privacy notes.
"""
import os, html
import build_learn as L

esc = html.escape
CHAPTERS = [
    ("hw-local-llm", "local LLM server", "Ollama on a Linux box: sizing by memory, the API, and keeping it off the internet. Lab: which model fits the GPU"),
    ("hw-knowledge-base", "knowledge base", "A self-hosted second brain: Markdown, sync, backups you have restored, local search. Lab: find the backup that quietly failed"),
    ("hw-pi-server", "Raspberry Pi server", "A Pi with a touchscreen as a hardened always-on mini server. Lab: find the brute-forcing address in an SSH log"),
    ("hw-voice-assistant", "voice assistant", "Wake word, speech to text, a model, text to speech, and a privacy threat model. Lab: find the setting that leaks audio"),
    ("hw-home-siem", "home SIEM", "Wazuh on your own homelab: agents, custom detection rules and testing them. Lab: find the agent whose authorized_keys changed"),
    ("hw-honeypot", "honeypot", "Cowrie or T-Pot in an isolated network: observe real scanning safely and feed the SIEM. Lab: find the accepted login"),
    ("hw-phish-sim", "phishing simulation", "GoPhish against test accounts you own, then the report-and-triage workflow. Lab: find who clicked, submitted and never reported"),
    ("hw-rf-badges", "badges and radio", "Flipper Zero and RTL-SDR on your own gear: badge types, rolling codes, legal limits. Lab: find the card that cannot be cloned"),
    ("hw-solar-power", "solar power basics", "Watts, watt-hours, battery and panel sizing, with safety first. Lab: total a homelab's daily energy use"),
]
SHEET_DEFAULTS = {"ollama": ("ollama", "Ollama and GPU commands for running local models on a Linux server"),
                  "selfhost": ("selfhost", "Self-hosting commands: Docker, Syncthing, restic backups and notes search"),
                  "pi": ("pi", "Raspberry Pi setup, SSH hardening, audio checks and service commands"),
                  "wazuh": ("wazuh", "Wazuh home SIEM: install, agents, custom rules, logtest and alert searching"),
                  "honeypot": ("honeypot", "Cowrie and T-Pot honeypot setup, isolation checks and log analysis"),
                  "gophish": ("gophish", "GoPhish setup, safe mail catching, campaign workflow and metrics"),
                  "rf": ("rf", "Flipper Zero and RTL-SDR basics: badge types, sub-GHz and rtl_433 commands"),
                  "power": ("power", "Power maths for homelabs and solar: watts, watt-hours and sizing")}
HOWMAP = {"shell": ("sandbox shell", "Solve it in the sandbox. Type <code>hint</code> when stuck and <code>submit &lt;answer&gt;</code> when you have it. Everything is simulated."),
          "ticket": ("ticket queue", "Open the attachments, investigate in the console, then resolve the ticket with your answer. Everything is simulated.")}


def build(page, SHEETS):
    os.makedirs("hardware", exist_ok=True)
    chs = [(s, n, b, L.parse_guide(open(f"content/hardware/{s}.txt").read())) for s, n, b in CHAPTERS]
    for s, n, b, g in chs:  # publish :: ref blocks as cheatsheets
        if not g.get("ref"): continue
        tgt = g["meta"].get("sheet", "ollama")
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
            g["meta"].setdefault("sheet", "ollama")
            nav += '<a href="#ref" class="tier tier--ref" data-tier="ref"><span class="tier__n">+</span>ref</a>'
            secs += L.ref_html(g, slug)
        pv = chs[i - 1] if i else None
        nx = chs[i + 1] if i + 1 < len(chs) else None
        pager = '<nav class="pager">' + (f'<a href="{pv[0]}.html">&lt; {esc(pv[1])}</a>' if pv else "<span></span>") + (f'<a href="{nx[0]}.html">{esc(nx[1])} &gt;</a>' if nx else "<span></span>") + "</nav>"
        body = f'''<p class="cmd">hardware --chapter {slug}</p>
<h1>~/hardware/{slug}</h1>
<p>{L.inline(g["meta"].get("tagline", ""))}</p>
<nav class="tiers" aria-label="levels">{nav}</nav>
<div class="learn" data-skill="{slug}">
<div class="learn__doc">{secs}{pager}<p><a href="../hardware.html">cd ~/hardware</a></p></div>
{'<aside class="learn__lab"><div id="sandbox" class="term sb"></div><noscript><p>The sandbox needs JavaScript.</p></noscript></aside>' if lab else ""}
</div>
{f'<script type="application/json" id="lab-data">{lab}</script>' if lab else ""}'''
        page(f"hardware/{slug}.html", f"{name} :: ~/hardware :: 0xDay", body, depth=1, cur="learn", htmlcls="wide" if lab else "",
             scripts=("sandbox.js", "learn.js") if lab else ("learn.js",), desc=f"Hardware projects, {name}: {blurb}.")
    rows = "".join(
        f'''<li class="guiderow" data-skill="{s}"><a class="ls-row" href="hardware/{s}.html"><span class="ls-perm gprog">[----]</span><span class="ls-title">{esc(n)} <span class="muted small">{esc(b)}</span></span><span class="ls-tags">{g["lab"].get("style", "shell") if g["lab"].get("brief") else "read"}</span></a></li>'''
        for s, n, b, g in chs)
    page("hardware.html", "hardware :: 0xDay", f'''<p class="cmd">ls ~/hardware</p><h1>~/hardware</h1>
<p>Hands-on hardware projects, easiest to hardest: a local AI server, a self-hosted knowledge base, a Raspberry Pi mini server, a voice assistant that runs on both, a home SIEM, an isolated honeypot, a phishing simulation and a Flipper/SDR badge audit (all aimed only at your own gear), and the power maths for running it all off solar. Each one builds on the one before, and each goes <strong>simple, mid, complex</strong> with a lab at the end.</p>
<p class="callout">This path builds on <a href="homelab.html">~/homelab</a> rather than repeating it: same habits (segmented network, remote access over a VPN, a weekly routine), new hardware. The labs are simulated. The guides cover real gear, so the safety notes on power and the privacy notes on microphones are part of the work. Commands are on the cheatsheets: <a href="man/ollama.html">man ollama</a>, <a href="man/selfhost.html">man selfhost</a>, <a href="man/pi.html">man pi</a>, <a href="man/power.html">man power</a>, <a href="man/wazuh.html">man wazuh</a>, <a href="man/honeypot.html">man honeypot</a>, <a href="man/gophish.html">man gophish</a>, <a href="man/rf.html">man rf</a>. The security chapters are authorized-use only: your own machines, accounts, badges and radios.</p>
<ul class="ls guides">{rows}</ul>
<p class="muted small">progress: <span class="bar__on">[####]</span> = all levels read (plus lab solved, if any). Saved in your browser. The finished builds are listed on <a href="projects.html">~/projects</a>.</p>''',
         cur="learn", scripts=("learn.js",), desc="Hands-on hardware projects: local LLM server, knowledge base, Raspberry Pi server, voice assistant and solar power basics, with simulated labs.")
    return chs
