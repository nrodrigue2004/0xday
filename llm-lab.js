/* ~/ai/llm-lab: toy BPE tokenizer, count-based next-word model with temperature/top-k/top-p, and scaled dot-product attention. */
(function () {
  "use strict";
  const $ = s => document.querySelector(s);
  if (!$("#lm-tok")) return;

  const CORPUS = ("the model reads text and predicts the next token . the model does not look things up . " +
    "the model predicts the next word from the words before it . the next token is chosen from a list of likely tokens . " +
    "a token is a piece of text . a token can be a word or part of a word . the tokenizer cuts text into tokens . " +
    "the model turns each token into numbers . the model uses attention to decide which tokens matter . " +
    "attention lets each token look at the tokens before it . the model gives a probability to every token . " +
    "a high temperature makes the model more random . a low temperature makes the model more steady . " +
    "the model is trained on a lot of text . training changes the weights of the model . " +
    "the weights are fixed when the model is used . the model has no memory of past chats . " +
    "the context window is the text the model can see . the model can be wrong and sound sure . " +
    "a good prompt gives the model the text it needs . the model follows the text it is given .");

  /* ---------- 1. BPE ---------- */
  const words = CORPUS.split(/\s+/).filter(Boolean);
  const wfreq = {}; words.forEach(w => { const k = "_" + w; wfreq[k] = (wfreq[k] || 0) + 1; });
  let seqs = Object.keys(wfreq).map(w => ({ t: Array.from(w), n: wfreq[w] }));
  const merges = [];
  for (let m = 0; m < 120; m++) {
    const pc = {};
    seqs.forEach(s => { for (let i = 0; i < s.t.length - 1; i++) { const k = s.t[i] + "\u0001" + s.t[i + 1]; pc[k] = (pc[k] || 0) + s.n; } });
    let best = null, bn = 1;
    Object.keys(pc).sort().forEach(k => { if (pc[k] > bn) { bn = pc[k]; best = k; } });
    if (!best) break;
    const [a, b] = best.split("\u0001"); merges.push([a, b, bn]);
    seqs.forEach(s => { const o = []; for (let i = 0; i < s.t.length; i++) { if (i < s.t.length - 1 && s.t[i] === a && s.t[i + 1] === b) { o.push(a + b); i++; } else o.push(s.t[i]); } s.t = o; });
  }
  function tokenize(text, nm) {
    const out = [];
    text.split(/(\s+)/).forEach(part => {
      if (!part || /^\s+$/.test(part)) return;
      let t = Array.from("_" + part);
      for (let k = 0; k < nm && k < merges.length; k++) {
        const [a, b] = merges[k], o = [];
        for (let i = 0; i < t.length; i++) { if (i < t.length - 1 && t[i] === a && t[i + 1] === b) { o.push(a + b); i++; } else o.push(t[i]); }
        t = o;
      }
      out.push(...t);
    });
    return out;
  }
  const idOf = {}; (function () { const base = new Set(); Array.from(CORPUS + "abcdefghijklmnopqrstuvwxyz0123456789_").forEach(c => { if (c !== " ") base.add(c); }); let n = 0; base.forEach(c => idOf[c] = n++); merges.forEach(m => { const t = m[0] + m[1]; if (!(t in idOf)) idOf[t] = n++; }); })();
  function drawTok() {
    const nm = +$("#tok-n").value; $("#tok-no").textContent = nm;
    const text = $("#tok-in").value, toks = tokenize(text, nm), box = $("#tok-out"); box.textContent = "";
    toks.forEach((t, i) => {
      const s = document.createElement("span"); s.className = "lm__chip c" + (i % 3);
      s.textContent = t.replace(/^_/, "·") ; const sm = document.createElement("small"); sm.textContent = idOf[t] !== undefined ? idOf[t] : "?"; s.appendChild(sm); box.appendChild(s);
    });
    const chars = text.replace(/\s/g, "").length;
    $("#tok-stats").textContent = `${text.length} characters -> ${toks.length} tokens` + (toks.length ? `  (${(text.replace(/\s+/g, " ").trim().length / toks.length).toFixed(1)} chars per token)` : "") + `\nvocabulary: ${Object.keys(idOf).length} tokens  (real models: 50,000 to 200,000)`;
    $("#tok-merges").textContent = merges.slice(0, 20).map((m, i) => `${String(i + 1).padStart(2)}. ${m[0]} + ${m[1]} -> ${m[0]}${m[1]}   (seen ${m[2]}x)`).join("\n");
  }
  $("#tok-in").addEventListener("input", drawTok); $("#tok-n").addEventListener("input", drawTok); drawTok();

  /* ---------- 2. next word ---------- */
  const uni = {}, bi = {}, tri = {};
  words.forEach((w, i) => {
    uni[w] = (uni[w] || 0) + 1;
    if (i > 0) { const c = words[i - 1]; (bi[c] = bi[c] || {})[w] = (bi[c][w] || 0) + 1; }
    if (i > 1) { const c = words[i - 2] + " " + words[i - 1]; (tri[c] = tri[c] || {})[w] = (tri[c][w] || 0) + 1; }
  });
  let lastPick = null;
  function dist() {
    const toks = $("#gen-in").value.toLowerCase().split(/\s+/).filter(Boolean), n = +$("#gen-ctx").value;
    let counts = null, src = "";
    if (n === 2 && toks.length >= 2) { const c = toks.slice(-2).join(" "); if (tri[c]) { counts = tri[c]; src = `seen after "${c}"`; } }
    if (!counts && toks.length) { const c = toks[toks.length - 1]; if (bi[c]) { counts = bi[c]; src = `seen after "${c}"`; } }
    if (!counts) { counts = uni; src = "prompt not in the text: overall word frequencies"; }
    const T = +$("#gen-t").value, k = +$("#gen-k").value, p = +$("#gen-p").value;
    let items = Object.keys(counts).map(w => ({ w, c: counts[w] })).sort((a, b) => b.c - a.c || (a.w < b.w ? -1 : 1));
    const raw = items.length;
    const lg = items.map(i => Math.log(i.c) / T), mx = Math.max(...lg), ex = lg.map(x => Math.exp(x - mx)), sm = ex.reduce((a, b) => a + b, 0);
    items.forEach((it, i) => it.p = ex[i] / sm);
    items.sort((a, b) => b.p - a.p);
    items = items.slice(0, 20);
    let cum = 0;
    items.forEach((it, i) => { it.keep = i < k && (i === 0 || cum < p - 1e-9); cum += it.p; });
    const ks = items.filter(i => i.keep), tot = ks.reduce((a, b) => a + b.p, 0); items.forEach(it => it.q = it.keep ? it.p / tot : 0);
    return { items, src, raw, kept: ks.length };
  }
  function drawGen(pick) {
    const d = dist(), box = $("#gen-bars"); box.textContent = "";
    $("#gen-to").textContent = (+$("#gen-t").value).toFixed(1); $("#gen-ko").textContent = $("#gen-k").value; $("#gen-po").textContent = (+$("#gen-p").value).toFixed(2);
    d.items.slice(0, 12).forEach(it => {
      const r = document.createElement("div"); r.className = "lm__bar" + (it.keep ? "" : " off") + (pick === it.w ? " pick" : "");
      const a = document.createElement("span"); a.textContent = it.w; const b = document.createElement("i"); b.style.width = Math.max(1, (it.keep ? it.q : it.p) * 100) + "%";
      const c = document.createElement("span"); c.textContent = ((it.keep ? it.q : it.p) * 100).toFixed(1) + "%"; r.append(a, b, c); box.appendChild(r);
    });
    $("#gen-stats").textContent = `${d.src}\n${d.raw} candidate words, ${d.kept} kept after top-k / top-p` + (d.items.length > 12 ? " (showing 12)" : "");
    return d;
  }
  function sample() {
    const d = dist(); let r = Math.random(), w = d.items[0].w;
    for (const it of d.items) { if (!it.keep) continue; if (r < it.q) { w = it.w; break; } r -= it.q; w = it.w; }
    return w;
  }
  ["#gen-in", "#gen-ctx", "#gen-t", "#gen-k", "#gen-p"].forEach(s => $(s).addEventListener("input", () => drawGen()));
  $("#gen-one").addEventListener("click", () => { const d = drawGen(); const w = sample(); drawGen(w); $("#gen-in").value = ($("#gen-in").value.trim() + " " + w); });
  $("#gen-many").addEventListener("click", () => { let w = ""; for (let i = 0; i < 15; i++) { w = sample(); $("#gen-in").value = ($("#gen-in").value.trim() + " " + w); } drawGen(w); });
  $("#gen-reset").addEventListener("click", () => { $("#gen-in").value = "the model"; drawGen(); });
  drawGen();

  /* ---------- 3. attention ---------- */
  const TOK = ["the", "dog", "chased", "the", "ball", "because", "it", "was", "hungry"];
  // dims: animate noun, object noun, function word
  const K = [[0, 0, 1], [3, 0, 0], [0, 0, 1.5], [0, 0, 1], [0, 2, 0], [0, 0, 1.2], [1, 1, .5], [0, 0, 1], [.5, 0, 1]];
  const Q0 = [[0, 0, 1], [1, 0, .5], [1.5, .5, 0], [0, 0, 1], [.5, 0, 1], [0, 0, 1.2], null, [.5, 0, 1], [1, 0, 1]];
  let selRow = 6;
  function drawAtt() {
    const s = +$("#att-s").value / 100; $("#att-so").textContent = s < .34 ? "animate" : s > .66 ? "object" : "either";
    const Q = Q0.map((q, i) => i === 6 ? [3 * (1 - s) + .2, 3 * s + .2, 0] : q);
    const A = [], S = [];
    for (let i = 0; i < 9; i++) {
      const sc = []; for (let j = 0; j < 9; j++) sc.push(j > i ? -Infinity : (Q[i][0] * K[j][0] + Q[i][1] * K[j][1] + Q[i][2] * K[j][2]) / Math.sqrt(3));
      const mx = Math.max(...sc), e = sc.map(x => x === -Infinity ? 0 : Math.exp(x - mx)), sm = e.reduce((a, b) => a + b, 0);
      S.push(sc); A.push(e.map(x => x / sm));
    }
    let h = '<table><thead><tr><th>query \\ attends to</th>' + TOK.map((t, j) => `<th>${j}:${t}</th>`).join("") + '</tr></thead><tbody>';
    for (let i = 0; i < 9; i++) {
      h += `<tr class="${i === selRow ? "sel" : ""}"><th data-r="${i}">${i}:${TOK[i]}</th>`;
      for (let j = 0; j < 9; j++) { const a = A[i][j]; h += j > i ? '<td class="m">-</td>' : `<td style="background:rgba(0,255,102,${(a * .85).toFixed(2)})">${a.toFixed(2)}</td>`; }
      h += "</tr>";
    }
    $("#att-grid").innerHTML = h + "</tbody></table>";
    document.querySelectorAll("#att-grid tbody th").forEach(th => th.addEventListener("click", () => { selRow = +th.dataset.r; drawAtt(); }));
    const q = Q[selRow]; let t = `query for "${TOK[selRow]}" = [${q.map(x => x.toFixed(1)).join(", ")}]\n`;
    for (let j = 0; j <= selRow; j++) t += `  vs ${TOK[j].padEnd(8)} key [${K[j].join(", ")}]  score ${S[selRow][j].toFixed(2)}  weight ${A[selRow][j].toFixed(2)}\n`;
    $("#att-stats").textContent = t + `weights sum to ${A[selRow].reduce((a, b) => a + b, 0).toFixed(2)}; the output is the weighted sum of the value vectors`;
  }
  $("#att-s").addEventListener("input", drawAtt); drawAtt();
})();
