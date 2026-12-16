"""~/ibm: 39-week plan for the IBM Associate Cybersecurity Specialist role. Called from build.py after ~/start. Standard library only.

Source: content/ibm/plan.txt (format in its header comment). Every local href must exist or the build stops, and every
@req (what the job posting asks for) must be covered by at least one week, so nothing can be silently missing.
Progress, start date and skipped weeks live in the browser only (localStorage key oxday-ibm); sync.js picks it up with the other oxday- keys.
"""
import os, re, hashlib, datetime
import build_learn as L

START = datetime.date(2026, 12, 16)
KIND = {"start": ("5-min start", "start"), "learn": ("learn", "learn"), "do": ("do", "do"), "show": ("keep", "show"), "say": ("say it", "say")}


def parse(text):
    reqs, months, week, mon, step = [], [], None, None, None
    for raw in text.split("\n"):
        if not raw.strip() or raw.startswith("#"):
            continue
        if raw.startswith("    ") and step is not None:
            step["d"].append(raw[4:])
            continue
        if raw.startswith("@req "):
            i, lbl = [x.strip() for x in raw[5:].split("|", 1)]
            reqs.append({"id": i, "label": lbl})
        elif raw.startswith("@month "):
            n, t, b = [x.strip() for x in raw[7:].split("|", 2)]
            mon = {"n": int(n), "title": t, "blurb": b, "weeks": []}
            months.append(mon)
        elif raw.startswith("@week "):
            parts = [x.strip() for x in raw[6:].split("|")]
            week = {"n": int(parts[0]), "title": parts[1], "can": "", "show": "", "covers": [], "light": False, "steps": []}
            for x in parts[2:]:
                if x.startswith("can:"): week["can"] = x[4:].strip()
                elif x.startswith("show:"): week["show"] = x[5:].strip()
                elif x.startswith("covers:"): week["covers"] = [c.strip() for c in x[7:].split(",") if c.strip()]
                elif x == "light": week["light"] = True
            mon["weeks"].append(week)
        elif raw.startswith("* "):
            kind_min, title, href = [x.strip() for x in raw[2:].split("|")]
            k, m = kind_min.split()
            if k not in KIND: raise SystemExit(f"ibm plan: bad kind {k!r}")
            step = {"id": f"w{week['n']}s{len(week['steps']) + 1}", "k": k, "m": int(m), "t": title, "h": href, "d": []}
            week["steps"].append(step)
        else:
            raise SystemExit(f"ibm plan: cannot parse line: {raw[:80]}")
    return reqs, months


def build(page, esc):
    reqs, months = parse(open("content/ibm/plan.txt").read())
    weeks = [w for m in months for w in m["weeks"]]
    if [w["n"] for w in weeks] != list(range(1, len(weeks) + 1)):
        raise SystemExit("ibm plan: weeks must be numbered 1..N in order")
    rid = {r["id"] for r in reqs}
    cover = {r["id"]: [] for r in reqs}
    bad = []
    for w in weeks:
        for c in w["covers"]:
            if c not in rid: raise SystemExit(f"ibm plan: week {w['n']} covers unknown requirement {c}")
            cover[c].append(w["n"])
        for s in w["steps"]:
            h = s["h"]
            if h and not h.startswith("http") and not os.path.exists(h.split("#")[0]) and h.split("#")[0] != "ibm.html":
                bad.append(f"w{w['n']}: {h}")
    if bad: raise SystemExit("ibm plan: hrefs that do not exist: " + ", ".join(bad))
    miss = [r for r, ws in cover.items() if not ws]
    if miss: raise SystemExit("ibm plan: requirements with no week: " + ", ".join(miss))
    nsteps = sum(len(w["steps"]) for w in weeks)
    nshow = sum(1 for w in weeks for s in w["steps"] if s["k"] == "show")
    mins = sum(s["m"] for w in weeks for s in w["steps"])

    def wdate(n):
        d = START + datetime.timedelta(days=7 * (n - 1))
        return d.strftime("%b ") + str(d.day)

    def step_html(s):
        lbl, cls = KIND[s["k"]]
        h = s["h"]
        if not h: a = f'<span class="ib__t">{esc(s["t"])}</span>'
        elif h.startswith("http"): a = f'<a class="ib__t" href="{esc(h)}" target="_blank" rel="noopener noreferrer">{esc(s["t"])}</a> <span class="muted small">(outside link)</span>'
        else: a = f'<a class="ib__t" href="{esc(h)}">{esc(s["t"])}</a>'
        det = f'<details class="ib__d"><summary>how</summary>{L.md(chr(10).join(s["d"]))}</details>' if s["d"] else ""
        return (f'<li class="ib__step" data-id="{s["id"]}" data-m="{s["m"]}" data-k="{s["k"]}">'
                f'<label class="ib__chk"><input type="checkbox" aria-label="done: {esc(s["t"])}"><span class="ib__box" aria-hidden="true"></span></label>'
                f'<div><span class="ib__k ib__k--{cls}">{lbl}</span> {a} <span class="muted small">~{s["m"]} min</span>{det}</div></li>')

    def week_html(w):
        cov = ", ".join(next(r["label"] for r in reqs if r["id"] == c).split(":")[0] for c in w["covers"])
        return (f'<details class="ib__week" id="w{w["n"]}" data-w="{w["n"]}"><summary><span class="ib__wn">week {w["n"]}</span> <span class="ib__wt">{esc(w["title"])}</span>'
                f'{" <span class=muted>(light)</span>" if w["light"] else ""} <span class="muted small ib__date" data-w="{w["n"]}">{wdate(w["n"])}</span> <span class="ib__cnt muted small"></span></summary>'
                f'<p class="ib__can"><b>By the end you can:</b> {esc(w["can"])}</p><p class="muted small">Keep: {esc(w["show"])}</p>'
                f'<ol class="ib__list">{"".join(step_html(s) for s in w["steps"])}</ol>'
                f'<p class="muted small">Covers: {esc(cov)}. <button class="btn btn--sm ib__skip" type="button" data-w="{w["n"]}">[ skip this week ]</button></p></details>')

    mhtml = ""
    for m in months:
        a, b = m["weeks"][0]["n"], m["weeks"][-1]["n"]
        mhtml += (f'<section class="ib__month" data-m="{m["n"]}"><h2>month {m["n"]}: {esc(m["title"])} <span class="muted small">weeks {a} to {b}</span></h2>'
                  f'<p class="muted">{esc(m["blurb"])}</p><div class="ib__bar" aria-hidden="true"><i></i></div>{"".join(week_html(w) for w in m["weeks"])}</section>')
    maprows = "".join(
        f'<tr><td>{esc(r["label"])}</td><td>{" ".join(f"<a href=#w{n}>{n}</a>" for n in cover[r["id"]])}</td></tr>' for r in reqs)
    shows = "".join(
        f'<li data-show="{s["id"]}"><span class="ib__sbox" aria-hidden="true"></span> <span class="muted small">wk {w["n"]}</span> {esc(s["t"])}</li>'
        for w in weeks for s in w["steps"] if s["k"] == "show")
    css, js = open("ibm.css").read(), open("ibm.js").read()
    ver = hashlib.sha1((css + js).encode()).hexdigest()[:8]
    head = f'\n<link rel="stylesheet" href="ibm.css?v={ver}">\n<script src="ibm.js?v={ver}" defer></script>'
    body = f'''<p class="cmd">cat ~/ibm/PLAN</p><h1>~/ibm</h1>
<p>Nine months, 39 weeks, one small step at a time. By the first day you can <strong>do</strong> the work in the IBM Associate Cybersecurity Specialist posting, and show proof of each part.</p>
<noscript><p class="callout">Progress tracking needs JavaScript. The plan below still reads as a list.</p></noscript>
<div id="ib" class="ib" data-start="{START.isoformat()}" data-weeks="{len(weeks)}">
<div class="ib__next" id="ib-next" aria-live="polite"></div>
<div class="ib__stats">
<div class="tile"><span class="tile__k" id="ib-week">wk 1</span><span class="tile__v">of {len(weeks)}</span><span class="tile__n" id="ib-weekn"></span></div>
<div class="tile"><span class="tile__k" id="ib-pct">0%</span><span class="tile__v">of {nsteps} steps</span><span class="tile__n" id="ib-keep"></span></div>
<div class="tile"><span class="tile__k" id="ib-streak">0</span><span class="tile__v">day streak</span><span class="tile__n" id="ib-track"></span></div>
</div>
<details class="fold"><summary><h2>how this works</h2></summary>
<ul><li>Each week has about 5 steps: a 5-minute start, some reading, a hands-on lab, something to keep, and one thing to say out loud in plain words (that last part is the consulting skill).</li>
<li>About 4 to 8 hours a week. Weeks marked light are for holidays and exam recovery.</li>
<li>Study links go to pages already on this site: <a href="secplus.html">~/secplus</a> notes and flashcards, <a href="homelab.html">~/homelab</a>, <a href="detections.html">~/detections</a>, <a href="cloud.html">~/cloud</a>, <a href="grc.html">~/grc</a>. Labs use only your own lab or free accounts with guardrails.</li>
<li>Behind? Nothing breaks. Do the one step in the card above, or use [ move calendar +1 week ]. Security+ is the only date that matters before April.</li>
<li>Do not put real client data, real addresses or employer details in anything you keep. Use the fictional client.</li></ul>
<p class="ib__tools"><label>start date <input type="date" id="ib-start"></label> <button class="btn" id="ib-shift" type="button">[ move calendar +1 week ]</button> <button class="btn" id="ib-export" type="button">[ export ]</button> <button class="btn" id="ib-import" type="button">[ import ]</button> <button class="btn" id="ib-reset" type="button">[ reset ]</button> <input type="file" id="ib-file" accept="application/json" hidden> <span class="muted small" id="ib-msg" role="status"></span></p>
</details>
<p><button class="btn" id="ib-hide" type="button" aria-pressed="false">[ hide done weeks ]</button> <a class="btn" href="#w1" id="ib-jump">[ jump to this week ]</a></p>
{mhtml}
<h2 id="map">the job map</h2>
<p class="muted">What the posting asks for, and the weeks that cover it. Nothing on this list is left out.</p>
<table class="ib__map"><thead><tr><th>requirement</th><th>weeks</th></tr></thead><tbody>{maprows}</tbody></table>
<details class="fold"><summary><h2>what you will have to show ({nshow})</h2></summary><ul class="ib__shows">{shows}</ul></details>
</div>
<p class="muted small">Companions: <a href="start.html">~/start</a> · <a href="secplus.html">~/secplus</a> · <a href="interview.html">interview prep</a> · <a href="weekly.html">~/weekly</a> · <a href="log.html">~/log</a> · <a href="jobs.html">~/jobs</a></p>'''
    page("ibm.html", "ibm :: 0xDay", body, cur="start", head=head, desc="A 39-week, step-by-step plan to be ready for an entry-level IBM cybersecurity consulting role.")
    return {"weeks": len(weeks), "steps": nsteps, "minutes": mins}
