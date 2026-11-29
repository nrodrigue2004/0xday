"""~/detections, ~/tools and ~/books: the reference shelf.

Content:
  content/detections/*.txt   detection rules (format below)
  content/tools/*.txt        the toolbox (format below)
  content/books.json         the reading list

Detection rule format (one rule per "=== " block, files read in name order):
  === Rule name
  attack: T1059.001, T1027          ATT&CK technique IDs, first one is the main one
  tactic: execution                 one of TACTICS below
  platform: windows, linux          windows | linux | network | cloud
  source: which logs and event IDs feed it
  level: low | medium | high | critical
  tested: 2026-12-01 homelab        optional; leave out until you have fired it yourself
  why: / fp: / test:                one line each
  triage: one step                  repeat the line for each step
  --- sigma                         then the rule text, shown verbatim; {id} {id2} ... become stable UUIDs
  --- spl                           Splunk
  --- kql                           Microsoft Sentinel / Defender XDR
A block whose text is only # comments is shown as a note ("no Sigma version").

Tool format (content/tools/*.txt):
  @@ key | Section title | one-line blurb
  === tool name
  what: one line            url: official site      install: how to get it
  site: learn/x.html man/y.html     (pages on this site; the build fails if one is missing)
  $ command  # what it does         (repeat; the comment is split on the last "  # ")
"""
import os, re, json, glob, uuid, html

TACTICS = [("initial-access", "initial access"), ("execution", "execution"), ("persistence", "persistence"),
           ("privilege-escalation", "privilege escalation"), ("defense-evasion", "defense evasion"),
           ("credential-access", "credential access"), ("discovery", "discovery"), ("lateral-movement", "lateral movement"),
           ("collection", "collection"), ("command-and-control", "command and control"), ("exfiltration", "exfiltration"),
           ("impact", "impact")]
TNAME = dict(TACTICS)
LANGS = [("sigma", "sigma"), ("spl", "splunk"), ("kql", "kql")]
NS = uuid.UUID("6f1c2b7e-0000-4000-8000-0000000d0da7")

def _head():
    import hashlib
    v = hashlib.sha1((open("ref.css").read() + open("ref.js").read()).encode()).hexdigest()[:8]
    return f'\n<link rel="stylesheet" href="ref.css?v={v}">\n<script src="ref.js?v={v}" defer></script>'

def esc(s): return html.escape(str(s), quote=True)
def slug(s): return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")

def _check(links, where):
    for l in links:
        if not os.path.exists(l.split("#")[0]):
            raise SystemExit(f"build_ref: {where} links to missing page {l}")

# ---------------- detections ----------------
def load_rules():
    rules = []
    for f in sorted(glob.glob("content/detections/*.txt")):
        cur = None; lang = None
        for line in open(f).read().split("\n"):
            if line.startswith("=== "):
                cur = {"name": line[4:].strip(), "triage": [], "code": {}, "file": f}; lang = None; rules.append(cur); continue
            if cur is None: continue
            if line.startswith("--- "):
                lang = line[4:].strip(); cur["code"][lang] = []; continue
            if lang:
                cur["code"][lang].append(line); continue
            m = re.match(r"^([a-z]+):\s?(.*)$", line)
            if m:
                k, v = m.groups()
                if k == "triage": cur["triage"].append(v)
                else: cur[k] = v
    for r in rules:
        r["slug"] = slug(r["name"])
        r["attack"] = [a.strip() for a in r.get("attack", "").split(",") if a.strip()]
        r["platform"] = [p.strip() for p in r.get("platform", "").split(",") if p.strip()]
        n = [0]
        for k, v in list(r["code"].items()):
            txt = "\n".join(v).strip("\n")
            def _id(m):
                return str(uuid.uuid5(NS, r["slug"] + (m.group(1) or "")))
            r["code"][k] = re.sub(r"\{id(\d*)\}", _id, txt)
        for need in ("tactic", "level", "source", "why"):
            if not r.get(need): raise SystemExit(f"build_ref: rule {r['name']!r} in {r['file']} has no {need}:")
        if r["tactic"] not in TNAME: raise SystemExit(f"build_ref: rule {r['name']!r} has unknown tactic {r['tactic']}")
        for k, _ in LANGS:
            if k not in r["code"]: raise SystemExit(f"build_ref: rule {r['name']!r} has no --- {k} block")
    seen = set()
    for r in rules:
        if r["slug"] in seen: raise SystemExit(f"build_ref: duplicate rule name {r['name']!r}")
        seen.add(r["slug"])
    return rules

def tlink(t):
    p = t.split(".")
    u = f"https://attack.mitre.org/techniques/{p[0]}/" + (f"{p[1]}/" if len(p) > 1 else "")
    return f'<a href="{u}">{esc(t)}</a>'

def rule_html(r):
    tabs = "".join(f'<button class="btn btn--sm det__tab" type="button" data-lang="{k}" aria-pressed="{"true" if i == 0 else "false"}">{lbl}</button>'
                   for i, (k, lbl) in enumerate(LANGS))
    blocks = ""
    for i, (k, lbl) in enumerate(LANGS):
        code = r["code"][k]
        only_comments = all(l.strip().startswith(("#", "//")) or not l.strip() for l in code.split("\n"))
        cls = " det__note" if only_comments else ""
        blocks += (f'<div class="det__code{cls}" data-lang="{k}"><p class="det__lbl muted small">// {lbl}</p>'
                   f'<pre><code>{esc(code)}</code></pre></div>')
    tested = (f'<span class="det__tested det__tested--yes">[tested {esc(r["tested"])}]</span>' if r.get("tested")
              else '<span class="det__tested">[untested]</span>')
    tri = "".join(f"<li>{esc(t)}</li>" for t in r["triage"])
    plat = " ".join(f'<span class="det__plat">{esc(p)}</span>' for p in r["platform"])
    words = " ".join([r["name"], r["tactic"], " ".join(r["attack"]), " ".join(r["platform"]), r.get("source", ""), r.get("why", "")]).lower()
    return f'''<article class="det" id="{r["slug"]}" data-tactic="{r["tactic"]}" data-platform="{" ".join(r["platform"])}" data-text="{esc(words)}">
<header class="det__head"><span class="det__lvl det__lvl--{esc(r["level"])}">{esc(r["level"])}</span><h3 class="det__name"><a class="noline" href="#{r["slug"]}">{esc(r["name"])}</a></h3>{tested}</header>
<p class="det__meta small"><span class="muted">attack</span> {" ".join(tlink(t) for t in r["attack"])} <span class="muted">· tactic</span> {esc(TNAME[r["tactic"]])} <span class="muted">· on</span> {plat}</p>
<p class="det__src small"><span class="muted">logs:</span> {esc(r["source"])}</p>
<p>{esc(r["why"])}</p>
<div class="det__tabs" role="group" aria-label="query language">{tabs}<button class="btn btn--sm det__copy" type="button">copy</button></div>
{blocks}
<details class="det__more"><summary>false positives, triage, test it</summary>
<p><span class="muted">false positives:</span> {esc(r.get("fp", ""))}</p>
<p class="muted">triage:</p><ol>{tri}</ol>
<p><span class="muted">test it in the lab:</span> {esc(r.get("test", ""))}</p>
</details>
</article>'''

EVENTS = [
    ("Security 4624 / 4625", "logon success / failure", "LogonType 2 local, 3 network, 10 RDP; SubStatus explains failures"),
    ("Security 4688", "process created", "turn on \"Include command line in process creation events\" or it is half useless"),
    ("Security 4697 / System 7045", "service installed", "PsExec, Impacket, many RATs"),
    ("Security 4698", "scheduled task created", "needs Audit Other Object Access Events"),
    ("Security 4720 / 4728 / 4732 / 4756", "account created / added to group", "the persistence pair"),
    ("Security 4768 / 4769 / 4771", "Kerberos TGT / service ticket / pre-auth failed", "AS-REP roasting, Kerberoasting, spraying; DCs only"),
    ("Security 4662", "directory object accessed", "DCSync; needs a SACL on the domain root"),
    ("Security 5145", "network share object checked", "ADMIN$ writes for lateral movement"),
    ("Security 1102 / System 104", "log cleared", "always alert"),
    ("PowerShell 4104", "script block logged", "the decoded script, even if it was obfuscated"),
    ("Sysmon 1", "process create (with hashes, parent, command line)", "most rules here"),
    ("Sysmon 3", "network connection", "which process talked to which IP"),
    ("Sysmon 10", "process access", "LSASS reads"),
    ("Sysmon 11", "file create", "dropped payloads, ransomware volume"),
    ("Sysmon 12 / 13", "registry create / value set", "Run keys, UAC bypass"),
    ("Sysmon 17 / 18", "pipe created / connected", "PsExec-style tools, C2 frameworks"),
    ("Sysmon 22", "DNS query", "which process resolved what"),
    ("Linux auditd", "execve, file watches", "-a always,exit -F arch=b64 -S execve, plus -w on .ssh and /etc/sudoers"),
    ("Zeek conn / dns / http", "network metadata", "scans, beacons, tunnels, uploads"),
    ("CloudTrail / SigninLogs", "cloud control plane and sign-ins", "who did what to the cloud account"),
]

def build_detections(page):
    rules = load_rules()
    by_t = {k: [r for r in rules if r["tactic"] == k] for k, _ in TACTICS}
    techs = {t.split(".")[0] for r in rules for t in r["attack"]}
    plats = sorted({p for r in rules for p in r["platform"]})
    strip = "".join(f'<button class="det__tac{"" if by_t[k] else " det__tac--gap"}" type="button" data-tactic="{k}" aria-pressed="false">'
                    f'<span class="det__tac-n">{len(by_t[k]) or "gap"}</span><span class="det__tac-k">{esc(v)}</span></button>' for k, v in TACTICS)
    pchips = "".join(f'<button class="tagchip det__pchip" type="button" data-platform="{p}" aria-pressed="false">{esc(p)}</button>' for p in plats)
    secs = ""
    for k, v in TACTICS:
        if not by_t[k]: continue
        secs += f'<section class="det__sec" data-tactic="{k}"><h2 id="t-{k}">{esc(v)} <span class="muted small">({len(by_t[k])})</span></h2>{"".join(rule_html(r) for r in by_t[k])}</section>'
    toc = " ".join(f'<a href="#{r["slug"]}">{esc(r["name"])}</a>' for r in rules)
    ev = "".join(f'<tr><td><code>{esc(a)}</code></td><td>{esc(b)}</td><td class="muted">{esc(c)}</td></tr>' for a, b, c in EVENTS)
    related = ["detect.html", "detect/sigma-rules.html", "detect/attack-mapping.html", "detect/threat-hunting.html",
               "man/sigma.html", "man/splunk.html", "man/wazuh.html", "man/windows-ir.html", "learn/siem-security-onion.html",
               "learn/log-analysis.html", "drills/security-onion-intrusion-hunt.html", "comptia/cysa.html", "careers/soc-analyst.html",
               "attack-chain.html", "report.html"]
    _check(related, "detections")
    body = f'''<p class="cmd">grep -l "attack.t" ~/rules/*.yml | wc -l</p><h1>~/detections</h1>
<p>A working rule library for SOC work: {len(rules)} detections across {sum(1 for k in by_t if by_t[k])} ATT&amp;CK tactics and {len(techs)} techniques, each written three ways (Sigma, Splunk SPL and KQL for Sentinel / Defender), with what fires it by accident, how to triage a hit and how to make it fire in a lab. The course that explains how to write these is <a href="detect.html">~/detect</a>; this page is the rules themselves.</p>
<p class="callout small"><span class="muted">read this first.</span> Every rule starts <span class="det__tested">[untested]</span>. Thresholds (10 failures, 5 SPNs, 500 files) are starting points, not truths: run each query against a week of your own logs, count the false positives, then tune. Splunk examples assume indexes named <code>wineventlog</code> (XML Security/System logs), <code>sysmon</code>, <code>linux</code>, <code>zeek</code>, <code>proxy</code>, <code>aws</code> and <code>azure</code>; rename them to yours. KQL uses the Defender XDR tables (<code>DeviceProcessEvents</code> and friends) or Sentinel's (<code>SecurityEvent</code>, <code>SigninLogs</code>, <code>AWSCloudTrail</code>). Every "test it" step is for your own lab only.</p>
<h2>ATT&amp;CK coverage</h2>
<p class="muted small">Click a tactic to filter. A gap is a tactic with no rule yet: that is the backlog.</p>
<div class="det__strip">{strip}</div>
<form class="det__bar" onsubmit="return false"><label for="det-q">&gt;</label><input id="det-q" type="search" placeholder="filter: lsass, kerberos, T1059, cloudtrail" autocomplete="off" spellcheck="false">
<span class="det__pchips">{pchips}</span><button class="btn btn--sm" type="button" id="det-reset">[ reset ]</button></form>
<p class="muted small" id="det-count" aria-live="polite"></p>
<p class="det__lang small"><span class="muted">show queries as:</span> {"".join(f'<button class="btn btn--sm det__all" type="button" data-lang="{k}">{lbl}</button>' for k, lbl in LANGS)}</p>
<div id="det-list">{secs}</div>
<h2 id="logging">the logs these rules need</h2>
<p>No log, no detection. If a rule never fires, check the data first.</p>
<div class="tbl"><table class="det__ev"><thead><tr><th>event</th><th>what</th><th>why it matters</th></tr></thead><tbody>{ev}</tbody></table></div>
<h2 id="interview">explaining a rule in an interview</h2>
<p>"Walk me through a detection you wrote" is a standard SOC question. Answer in this order and pick any rule above:</p>
<ol>
<li><strong>Behavior.</strong> What the attacker is doing and why (the ATT&amp;CK technique, in plain words).</li>
<li><strong>Data.</strong> Which log shows it and what has to be turned on for that log to exist.</li>
<li><strong>Logic.</strong> What the rule keys on, and why that is hard for the attacker to change (behavior over file names or hashes).</li>
<li><strong>Noise.</strong> What else trips it and how you tuned it (the filter, the threshold, the allow-list).</li>
<li><strong>Response.</strong> The first three things you check when it fires, and when you escalate.</li>
<li><strong>Proof.</strong> How you tested it: the lab command that made it fire, and the bypass you know it misses.</li>
</ol>
<p class="muted">Example answer, short version (only claim the lab part once you have actually done it): "Kerberoasting. Any domain user can request service tickets and crack them offline, and the tools ask for RC4 because it cracks fastest. On the DCs I use 4769 and look for one account getting RC4 tickets for five or more SPNs in ten minutes. Inventory scanners trip it, so they are excluded by source IP. When it fires I check the requester and source host, then the password age of every targeted service account, and rotate the weak ones. I fired it in my lab with GetUserSPNs; it misses a patient attacker who asks for one ticket a day, so I also hunt for any RC4 ticket in a domain that should be AES-only."</p>
<h2>related</h2>
<p>{" · ".join(f'<a href="{x}">{esc(x.replace(".html", ""))}</a>' for x in related)}</p>
<details class="det__more"><summary>all {len(rules)} rules, A to Z</summary><p class="det__toc small">{toc}</p></details>'''
    page("detections.html", "detections :: 0xDay", body, head=_head(),
         desc=f"{len(rules)} SOC detection rules mapped to MITRE ATT&CK, each in Sigma, Splunk SPL and KQL, with tuning and triage notes.")
    return rules

# ---------------- tools ----------------
def load_tools():
    secs = []; cur = None
    for f in sorted(glob.glob("content/tools/*.txt")):
        for line in open(f).read().split("\n"):
            if not line.strip() or line.startswith("#"): continue
            if line.startswith("@@ "):
                k, t, b = [x.strip() for x in line[3:].split("|")]
                secs.append({"key": k, "title": t, "blurb": b, "tools": []}); continue
            if line.startswith("=== "):
                cur = {"name": line[4:].strip(), "cmds": [], "site": []}; secs[-1]["tools"].append(cur); continue
            if line.startswith("$ "):
                c = line[2:]
                if "  # " in c:
                    cmd, d = c.rsplit("  # ", 1)
                else:
                    cmd, d = c, ""
                cur["cmds"].append((cmd.rstrip(), d.strip())); continue
            m = re.match(r"^([a-z]+):\s?(.*)$", line)
            if m and cur is not None:
                k, v = m.groups()
                if k == "site": cur["site"] = v.split()
                else: cur[k] = v
    return secs

def build_tools(page):
    secs = load_tools()
    n = sum(len(s["tools"]) for s in secs); nc = sum(len(t["cmds"]) for s in secs for t in s["tools"])
    out = ""; toc = ""
    for s in secs:
        toc += f'<a class="tagchip" href="#{s["key"]}">{esc(s["title"])}</a> '
        items = ""
        for t in s["tools"]:
            _check(t["site"], f'tool {t["name"]}')
            cmds = "".join(f'<dt><code>{esc(c)}</code></dt><dd>{esc(d)}</dd>' for c, d in t["cmds"])
            site = (" · ".join(f'<a href="{x}">{esc(x.replace(".html", ""))}</a>' for x in t["site"]))
            words = " ".join([t["name"], t.get("what", ""), s["title"], " ".join(c + " " + d for c, d in t["cmds"])]).lower()
            items += f'''<article class="tl" id="tool-{slug(t["name"])}" data-text="{esc(words)}">
<header class="tl__head"><h3 class="tl__name">{esc(t["name"])}</h3>{f'<a class="small" href="{esc(t["url"])}">{esc(re.sub(r"^https?://", "", t["url"]).rstrip("/"))}</a>' if t.get("url") else ""}</header>
<p>{esc(t.get("what", ""))}</p>
{f'<p class="small"><span class="muted">get it:</span> <code>{esc(t["install"])}</code></p>' if t.get("install") else ""}
<dl class="man tl__cmds">{cmds}</dl>
{f'<p class="small"><span class="muted">on this site:</span> {site}</p>' if site else ""}
</article>'''
        out += f'<section class="tl__sec" id="{s["key"]}"><h2>{esc(s["title"])} <span class="muted small">({len(s["tools"])})</span></h2><p class="muted">{esc(s["blurb"])}</p>{items}</section>'
    body = f'''<p class="cmd">ls -l /usr/local/bin ~/tools</p><h1>~/tools</h1>
<p>The toolbox: {n} tools that show up in IT, SOC and pentest work, grouped by job, each with how to get it and the everyday commands ({nc} in all). Deeper references live on the <a href="man.html">man pages</a> and in the guides linked under each tool. My own builds are on <a href="projects.html">./projects</a>.</p>
<p class="callout small"><span class="muted">rules of the road.</span> Offensive tools (scanners, crackers, AD attack tools) are for your own lab, CTF platforms or systems you have written permission to test. Running them against anything else is illegal in most places, and it gets people fired from IT jobs on day one. Most of these come preinstalled on Kali; the rest are one package away.</p>
<form class="det__bar" onsubmit="return false"><label for="tl-q">&gt;</label><input id="tl-q" type="search" placeholder="filter tools and commands: hash, smb, pcap, kerberos" autocomplete="off" spellcheck="false"></form>
<p class="muted small" id="tl-count" aria-live="polite"></p>
<p class="mp__toc small">{toc}</p>
<div id="tl-list">{out}</div>'''
    page("tools.html", "tools :: 0xDay", body, head=_head(),
         desc=f"{n} IT, SOC and security tools with install steps and {nc} everyday commands.")
    return [t for s in secs for t in s["tools"]]

# ---------------- books ----------------
def build_books(page):
    data = json.load(open("content/books.json"))
    books = data["books"]; tracks = data["tracks"]
    for b in books:
        if b["track"] not in {t["key"] for t in tracks}: raise SystemExit(f"build_ref: book {b['title']!r} has unknown track {b['track']}")
        _check(b.get("pairs", []), f'book {b["title"]}')
    st = {"read": "installed", "reading": "downloading", "queued": "queued"}
    out = ""; toc = ""
    for t in tracks:
        bs = [b for b in books if b["track"] == t["key"]]
        if not bs: continue
        toc += f'<a class="tagchip" href="#{t["key"]}">{esc(t["title"])}</a> '
        lis = ""
        for b in bs:
            pairs = " · ".join(f'<a href="{x}">{esc(x.replace(".html", ""))}</a>' for x in b.get("pairs", []))
            free = f' <a class="bk__free" href="{esc(b["free"])}">[free online]</a>' if b.get("free") else ""
            words = " ".join([b["title"], b.get("author", ""), t["title"], b.get("take", ""), b.get("level", ""), b["status"], "free" if b.get("free") else ""]).lower()
            lis += (f'<li class="book" data-text="{esc(words)}"><span class="pkg__st pkg__st--{st[b["status"]]}">[{esc(b["status"])}]</span>'
                    f'<span><strong>{esc(b["title"])}</strong> <span class="muted">{esc(b.get("author", ""))}</span>'
                    f' <span class="bk__lvl">{esc(b.get("level", ""))}</span>{free}'
                    f'<br><span>{esc(b.get("take", ""))}</span>'
                    f'{f"<br><span class=\"small\"><span class=\"muted\">pairs with:</span> {pairs}</span>" if pairs else ""}</span></li>')
        out += f'<section class="bk__sec" id="{t["key"]}"><h2>{esc(t["title"])}</h2><p class="muted">{esc(t["blurb"])}</p><ul class="books">{lis}</ul></section>'
    n_read = sum(1 for b in books if b["status"] == "read")
    body = f'''<p class="cmd">ls ~/bookshelf | sort -k status</p><h1>~/books</h1>
<p>A reading list for getting hired in IT, SOC or software and then getting good: {len(books)} books in {len(tracks)} tracks, each with the one reason to read it and the part of this site it pairs with. Start with the first track and the cert you are working on; the rest is for when a topic grabs you.</p>
<p class="callout small"><span class="muted">status.</span> <span class="pkg__st pkg__st--installed">[read]</span> <span class="pkg__st pkg__st--downloading">[reading]</span> <span class="pkg__st pkg__st--queued">[queued]</span>. Everything starts queued and moves when I actually finish it ({n_read} read so far). Books marked <span class="bk__free">[free online]</span> are legally free from the author or publisher; for the rest, check your library and its O'Reilly or Libby access before buying.</p>
<form class="det__bar" onsubmit="return false"><label for="bk-q">&gt;</label><input id="bk-q" type="search" placeholder="filter: malware, linux, interview, free" autocomplete="off" spellcheck="false"></form>
<p class="muted small" id="bk-count" aria-live="polite"></p>
<p class="mp__toc small">{toc}</p>
<div id="bk-list">{out}</div>'''
    page("books.html", "books :: 0xDay", body, head=_head(),
         desc=f"{len(books)} books for IT, SOC, security and software careers, by track, with what each one is good for.")
    return books

def build(page):
    return build_tools(page), build_detections(page), build_books(page)
