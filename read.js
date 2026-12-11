/* 0xDay readability layer: folds long static pages into collapsed sections, adds a calm/focus toggle.
   Content is never removed, only moved behind <details>. Opt out of folding with data-nofold on <main>. */
(() => {
  "use strict";
  const html = document.documentElement, main = document.getElementById("main");
  if (!main || html.classList.contains("embed")) return;
  const ls = { get(k) { try { return localStorage.getItem(k); } catch (e) { return null; } }, set(k, v) { try { localStorage.setItem(k, v); } catch (e) {} } };
  const words = el => (el.textContent.trim().match(/\S+/g) || []).length;

  /* ---- calm mode: no scanlines, glow, blink or glitch; wider spacing ---- */
  const calmBtn = () => {
    const b = document.createElement("button");
    b.type = "button"; b.className = "calm-btn no-print";
    const sync = () => { const on = html.classList.contains("calm"); b.textContent = on ? "[calm: on]" : "[calm: off]"; b.setAttribute("aria-pressed", on); };
    b.addEventListener("click", () => { html.classList.toggle("calm"); ls.set("oxday-calm", html.classList.contains("calm") ? "1" : "0"); sync(); });
    sync(); return b;
  };
  if (ls.get("oxday-calm") === "1") html.classList.add("calm");
  const foot = document.querySelector(".footer");
  if (foot) foot.append(calmBtn());

  /* ---- folding ---- */
  const PLAIN = /(^|\/)(sync|data|site|fx|read|study|ref)\.js/;   // pages with any other script are interactive: leave them alone
  const scripts = [...document.scripts].map(s => s.getAttribute("src")).filter(Boolean);
  const mayFold = !(main.hasAttribute("data-nofold") || scripts.some(s => !PLAIN.test(s)) || main.querySelector("canvas,[data-nofold]")) && words(main) >= 450;

  const autoFold = () => {
    const h2s = [...main.querySelectorAll("h2")].filter(h => !h.closest("details"));
    if (h2s.length < 3) return;
    const sections = h2s.map(h => {
      const nodes = [];
      let n = h.nextSibling;
      while (n) {
        if (n.nodeType === 1 && (n.tagName === "H2" || n.querySelector("h2"))) break;
        nodes.push(n); n = n.nextSibling;
      }
      return { h, nodes };
    });
    sections.forEach((s, i) => {
      const w = s.nodes.reduce((a, n) => a + (n.textContent ? (n.textContent.trim().match(/\S+/g) || []).length : 0), 0);
      if (i === 0 || w < 60) return;                     // first section and short ones stay open
      const d = document.createElement("details"); d.className = "fold";
      const sm = document.createElement("summary");
      const meta = document.createElement("span"); meta.className = "fold__meta"; meta.textContent = `~${Math.max(1, Math.round(w / 180))} min`;
      s.h.before(d); sm.append(s.h, meta); d.append(sm, ...s.nodes);
    });
  };
  if (mayFold) autoFold();

  /* long callouts ("read this first" blocks) become one-line folds; the full text is one click away */
  if (!scripts.some(s => !PLAIN.test(s))) main.querySelectorAll(".callout").forEach(c => {
    if (c.closest("details") || words(c) < 45) return;
    const lead = c.querySelector(".muted"), label = (lead ? lead.textContent : "note").replace(/[.:]\s*$/, "").trim();
    if (lead) lead.remove();
    const d = document.createElement("details"); d.className = "fold";
    const sm = document.createElement("summary"); sm.innerHTML = '<h2></h2><span class="fold__meta"></span>';
    sm.firstChild.textContent = label; sm.lastChild.textContent = `~${Math.max(1, Math.round(words(c) / 180 * 60))} sec`;
    c.before(d); d.append(sm, c);
  });

  /* a page filter must see inside folded sections: open all while a query is typed, restore after */
  const q = main.querySelector('input[type="search"]');
  if (q) {
    let saved = null;
    q.addEventListener("input", () => {
      const all = [...main.querySelectorAll("details.fold")];
      if (q.value.trim()) { if (!saved) saved = all.map(d => d.open); all.forEach(d => { d.open = true; }); }
      else if (saved) { all.forEach((d, i) => { d.open = saved[i]; }); saved = null; }
    });
  }

  const folds = main.querySelectorAll("details.fold");
  if (folds.length < 3) return;
  const bar = document.createElement("div"); bar.className = "fold-bar no-print";
  bar.innerHTML = `<span class="muted">${folds.length} sections. Open one at a time.</span> <button type="button" data-a="open">[expand all]</button> <button type="button" data-a="close">[collapse all]</button>`;
  bar.addEventListener("click", e => {
    const a = e.target.dataset && e.target.dataset.a; if (!a) return;
    main.querySelectorAll("details.fold").forEach(d => { d.open = a === "open"; });
  });
  const first = folds[0]; first.before(bar);

  /* open the section that holds a link target */
  const reveal = () => {
    if (!location.hash) return;
    let t; try { t = document.getElementById(decodeURIComponent(location.hash.slice(1))); } catch (e) { return; }
    if (!t) return;
    let p = t.closest("details"), hit = false;
    while (p) { if (!p.open) { p.open = true; hit = true; } p = p.parentElement && p.parentElement.closest("details"); }
    if (hit) t.scrollIntoView();
  };
  addEventListener("hashchange", reveal); reveal();
  addEventListener("beforeprint", () => main.querySelectorAll("details.fold").forEach(d => { d.open = true; }));
})();
