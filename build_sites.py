"""~/sites: curated useful websites, collapsed by category.

Content: content/sites.json  {"categories": [{key, title, blurb, sites: [{name, url, why}]}]}
Add a site by adding one object; the count, filter and map entry update on build.
"""
import json, html


def esc(s):
    return html.escape(str(s), quote=True)


def build(page, head=""):
    cats = json.load(open("content/sites.json"))["categories"]
    out = ""
    total = 0
    for c in cats:
        lis = ""
        for s in c["sites"]:
            if not s["url"].startswith("https://"):
                raise SystemExit(f"build_sites: {s['name']} needs an https url")
            words = " ".join([s["name"], s["why"], c["title"]]).lower()
            lis += (f'<li class="site" data-text="{esc(words)}"><a href="{esc(s["url"])}" rel="noopener noreferrer" target="_blank"><strong>{esc(s["name"])}</strong></a>'
                    f'<span class="site__why">{esc(s["why"])}</span></li>')
        total += len(c["sites"])
        blurb = f'<p class="muted small">{esc(c["blurb"])}</p>' if c.get("blurb") else ""
        out += (f'<details class="site__sec" id="{esc(c["key"])}"><summary><span class="site__t">{esc(c["title"])}</span> '
                f'<span class="muted">{len(c["sites"])}</span></summary>{blurb}<ul class="sites">{lis}</ul></details>')
    body = f'''<p class="cmd">cat ~/bookmarks | less</p><h1>~/sites</h1>
<p>{total} useful websites that are easy to forget about. Pick a category, open one site, close it. No need to read it all.</p>
<form class="det__bar" onsubmit="return false"><label for="st-q">&gt;</label><input id="st-q" type="search" placeholder="filter: prices, files, recipe, free" autocomplete="off" spellcheck="false"></form>
<p class="muted small" id="st-count" aria-live="polite"></p>
<div id="st-list">{out}</div>
<p class="callout small"><span class="muted">note.</span> Links go to outside sites I do not run. I only list free, legal tools; for anything involving money or health, check the details yourself.</p>'''
    page("sites.html", "sites :: 0xDay", body, head=head,
         desc=f"{total} useful websites for tech, saving money, travel, learning and everyday problems, one line each.")
    return cats
