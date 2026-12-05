// ~/detections, ~/tools, ~/books: filter, query-language tabs, copy
(function () {
  var $ = function (s, r) { return (r || document).querySelector(s); };
  var $$ = function (s, r) { return [].slice.call((r || document).querySelectorAll(s)); };
  var LS = "oxday-det-lang";
  function store(k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; } }

  // ---- query-language tabs (detections) ----
  function showLang(card, lang) {
    $$(".det__tab", card).forEach(function (b) { b.setAttribute("aria-pressed", String(b.dataset.lang === lang)); });
    $$(".det__code", card).forEach(function (c) { c.hidden = c.dataset.lang !== lang; });
    card.dataset.lang = lang;
  }
  var cards = $$(".det");
  if (cards.length) {
    var pref = store(LS) || "sigma";
    cards.forEach(function (c) {
      showLang(c, pref);
      $$(".det__tab", c).forEach(function (b) { b.addEventListener("click", function () { showLang(c, b.dataset.lang); }); });
      var cp = $(".det__copy", c);
      if (cp) cp.addEventListener("click", function () {
        var code = $('.det__code[data-lang="' + c.dataset.lang + '"] code', c);
        if (!code || !navigator.clipboard) return;
        navigator.clipboard.writeText(code.textContent).then(function () {
          cp.textContent = "copied"; setTimeout(function () { cp.textContent = "copy"; }, 1200);
        });
      });
    });
    $$(".det__all").forEach(function (b) {
      b.addEventListener("click", function () { store(LS, b.dataset.lang); cards.forEach(function (c) { showLang(c, b.dataset.lang); }); });
    });
  }

  // ---- text filter, shared by all three pages ----
  function setup(opts) {
    var q = $(opts.input); if (!q) return;
    var items = $$(opts.item), out = $(opts.count);
    var state = { tactic: null, platform: null };
    function run() {
      var words = q.value.toLowerCase().split(/\s+/).filter(Boolean), n = 0;
      items.forEach(function (it) {
        var t = it.dataset.text || "";
        var ok = words.every(function (w) { return t.indexOf(w) !== -1; });
        if (ok && state.tactic) ok = it.dataset.tactic === state.tactic;
        if (ok && state.platform) ok = (" " + it.dataset.platform + " ").indexOf(" " + state.platform + " ") !== -1;
        it.hidden = !ok; if (ok) n++;
      });
      $$(opts.section).forEach(function (s) { s.hidden = !$(opts.item + ":not([hidden])", s); });
      if (out) out.textContent = (words.length || state.tactic || state.platform) ? n + " of " + items.length + " shown" : "";
    }
    q.addEventListener("input", run);
    $$(".det__tac").forEach(function (b) {
      b.addEventListener("click", function () {
        state.tactic = state.tactic === b.dataset.tactic ? null : b.dataset.tactic;
        $$(".det__tac").forEach(function (x) { x.setAttribute("aria-pressed", String(x.dataset.tactic === state.tactic)); });
        run();
        if (state.tactic) { var l = $("#det-list"); if (l) l.scrollIntoView({ behavior: "smooth", block: "start" }); }
      });
    });
    $$(".det__pchip").forEach(function (b) {
      b.addEventListener("click", function () {
        state.platform = state.platform === b.dataset.platform ? null : b.dataset.platform;
        $$(".det__pchip").forEach(function (x) { x.setAttribute("aria-pressed", String(x.dataset.platform === state.platform)); });
        run();
      });
    });
    var reset = $("#det-reset");
    if (reset) reset.addEventListener("click", function () {
      q.value = ""; state.tactic = state.platform = null;
      $$(".det__tac,.det__pchip").forEach(function (x) { x.setAttribute("aria-pressed", "false"); });
      run();
    });
    var m = location.search.match(/[?&]q=([^&]+)/);
    if (m) { q.value = decodeURIComponent(m[1].replace(/\+/g, " ")); run(); }
  }
  setup({ input: "#det-q", item: ".det", section: ".det__sec", count: "#det-count" });
  setup({ input: "#tl-q", item: ".tl", section: ".tl__sec", count: "#tl-count" });
  setup({ input: "#bk-q", item: ".book", section: ".bk__sec", count: "#bk-count" });

  // ---- ~/sites: filter that opens matching categories ----
  var sq = $("#st-q");
  if (sq) {
    var sc = $("#st-count");
    sq.addEventListener("input", function () {
      var t = sq.value.trim().toLowerCase(), n = 0;
      $$(".site__sec").forEach(function (sec) {
        var hit = 0;
        $$(".site", sec).forEach(function (li) { var ok = !t || li.dataset.text.indexOf(t) > -1; li.hidden = !ok; if (ok) hit++; });
        sec.hidden = !hit; if (t) sec.open = !!hit; n += hit;
      });
      sc.textContent = t ? n + " match" + (n === 1 ? "" : "es") : "";
    });
    var hm = location.hash.slice(1), tgt = hm && document.getElementById(hm);
    if (tgt && tgt.tagName === "DETAILS") tgt.open = true;
  }
})();
