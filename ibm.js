/* 0xDay ~/ibm: progress for the 39-week IBM plan. localStorage only (key oxday-ibm): {done:{id:date}, start:"YYYY-MM-DD", skip:{week:1}}. */
(function () {
  const KEY = "oxday-ibm";
  const root = document.getElementById("ib");
  if (!root) return;
  const $ = id => document.getElementById(id);
  const N = +root.dataset.weeks, DEF = root.dataset.start;
  const steps = [].slice.call(root.querySelectorAll(".ib__step"));
  const weeks = [].slice.call(root.querySelectorAll(".ib__week"));
  const ids = new Set(steps.map(s => s.dataset.id));
  const esc = s => String(s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
  const pad = n => String(n).padStart(2, "0");
  const iso = d => d.getFullYear() + "-" + pad(d.getMonth() + 1) + "-" + pad(d.getDate());
  const parse = s => { const m = /^(\d{4})-(\d\d)-(\d\d)$/.exec(s || ""); return m ? new Date(+m[1], +m[2] - 1, +m[3]) : null; };
  const load = () => { try { const v = JSON.parse(localStorage.getItem(KEY)); return v && typeof v === "object" && !Array.isArray(v) ? v : {}; } catch (e) { return {}; } };
  let S = load(); S.done = S.done && typeof S.done === "object" ? S.done : {}; S.skip = S.skip && typeof S.skip === "object" ? S.skip : {};
  if (!parse(S.start)) S.start = DEF;
  const save = () => { try { localStorage.setItem(KEY, JSON.stringify(S)); } catch (e) { $("ib-msg").textContent = "could not save (storage blocked?)"; } };
  let hide = false; try { hide = localStorage.getItem(KEY + "-hide") === "1"; } catch (e) {}
  const mon = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
  const dayDiff = (a, b) => Math.round((a - b) / 864e5);

  function curWeek() {
    const t = new Date(); t.setHours(0, 0, 0, 0);
    const d = dayDiff(t, parse(S.start));
    return d < 0 ? 0 : Math.min(N, Math.floor(d / 7) + 1);
  }
  function streak() {
    const days = new Set(Object.keys(S.done).map(k => S.done[k]));
    const d = new Date(); d.setHours(0, 0, 0, 0);
    if (!days.has(iso(d))) d.setDate(d.getDate() - 1);
    let n = 0; while (days.has(iso(d))) { n++; d.setDate(d.getDate() - 1); }
    return n;
  }
  const wkOf = s => +s.dataset.id.slice(1, s.dataset.id.indexOf("s"));

  function render() {
    const cw = curWeek(), cwc = Math.max(cw, 1);
    let n = 0, next = null, behind = 0;
    steps.forEach(s => {
      const on = !!S.done[s.dataset.id];
      s.classList.toggle("done", on); s.classList.remove("next");
      s.querySelector("input").checked = on;
      if (on) n++;
      else if (!S.skip[wkOf(s)]) { if (!next) next = s; if (wkOf(s) < cwc) behind++; }
    });
    if (next) next.classList.add("next");
    weeks.forEach(w => {
      const k = +w.dataset.w, ss = [].slice.call(w.querySelectorAll(".ib__step")), d = ss.filter(s => S.done[s.dataset.id]).length;
      const all = d === ss.length;
      w.classList.toggle("done", all); w.classList.toggle("now", k === cw); w.classList.toggle("skipped", !!S.skip[k]);
      w.querySelector(".ib__cnt").textContent = d + "/" + ss.length + (S.skip[k] ? " skipped" : "");
      w.querySelector(".ib__skip").textContent = S.skip[k] ? "[ un-skip this week ]" : "[ skip this week ]";
      w.hidden = hide && (all || !!S.skip[k]);
      const dt = parse(S.start); dt.setDate(dt.getDate() + 7 * (k - 1));
      w.querySelector(".ib__date").textContent = mon[dt.getMonth()] + " " + dt.getDate();
    });
    root.querySelectorAll(".ib__month").forEach(m => {
      const ss = [].slice.call(m.querySelectorAll(".ib__step")), d = ss.filter(s => S.done[s.dataset.id]).length;
      m.querySelector(".ib__bar i").style.width = (ss.length ? d / ss.length * 100 : 0) + "%";
      m.hidden = hide && [].every.call(m.querySelectorAll(".ib__week"), w => w.hidden);
    });
    root.querySelectorAll("[data-show]").forEach(li => li.classList.toggle("on", !!S.done[li.dataset.show]));
    const shows = steps.filter(s => s.dataset.k === "show");
    $("ib-week").textContent = cw ? "wk " + cw : "wk 0";
    $("ib-weekn").textContent = cw ? "" : "starts " + S.start;
    $("ib-pct").textContent = Math.round(n / steps.length * 100) + "%";
    $("ib-keep").textContent = shows.filter(s => S.done[s.dataset.id]).length + "/" + shows.length + " things kept";
    $("ib-streak").textContent = streak();
    $("ib-track").textContent = behind ? behind + " steps behind (that is fine)" : "on track";
    $("ib-hide").setAttribute("aria-pressed", hide ? "true" : "false");
    $("ib-hide").textContent = hide ? "[ show done weeks ]" : "[ hide done weeks ]";
    $("ib-jump").setAttribute("href", "#w" + cwc);
    $("ib-start").value = S.start;
    const box = $("ib-next");
    if (next) {
      const t = next.querySelector(".ib__t"), href = t.getAttribute("href"), w = wkOf(next);
      const first = steps.filter(s => !S.done[s.dataset.id]).length === steps.length;
      box.innerHTML = `<span class="k">// next up · week ${w}${w > cwc ? " (ahead of the calendar)" : ""}</span><h2>${href ? `<a href="${esc(href)}"${/^https?:/.test(href) ? ' target="_blank" rel="noopener noreferrer"' : ""}>${esc(t.textContent)}</a>` : esc(t.textContent)}</h2>` +
        `<p class="muted">${next.querySelector(".ib__k").textContent} · about ${next.dataset.m} min. Just this one.${first ? " Start here." : ""}</p><button class="btn" type="button" id="ib-done">[ mark done ]</button> <a class="btn" href="#w${w}">[ show week ${w} ]</a>`;
      $("ib-done").onclick = () => { S.done[next.dataset.id] = iso(new Date()); save(); render(); };
    } else {
      box.innerHTML = '<span class="k">// done</span><h2>every step checked</h2><p>Re-rate yourself against the job map, then rest. You did the work.</p>';
    }
    if (!render.opened) { render.opened = 1; const cur = weeks.find(w => +w.dataset.w === (next ? wkOf(next) : cwc)); if (cur) cur.open = true; }
  }

  root.addEventListener("change", ev => {
    const s = ev.target.closest(".ib__step"); if (!s) return;
    if (ev.target.checked) S.done[s.dataset.id] = iso(new Date()); else delete S.done[s.dataset.id];
    save(); render();
  });
  root.addEventListener("click", ev => {
    const b = ev.target.closest(".ib__skip"); if (!b) return;
    const k = b.dataset.w; if (S.skip[k]) delete S.skip[k]; else S.skip[k] = 1; save(); render();
  });
  $("ib-hide").onclick = () => { hide = !hide; try { localStorage.setItem(KEY + "-hide", hide ? "1" : "0"); } catch (e) {} render(); };
  $("ib-start").onchange = () => { if (parse($("ib-start").value)) { S.start = $("ib-start").value; save(); render(); } };
  $("ib-shift").onclick = () => { const d = parse(S.start); d.setDate(d.getDate() + 7); S.start = iso(d); save(); render(); $("ib-msg").textContent = "calendar moved a week."; };
  let armed = 0;
  $("ib-reset").onclick = () => {
    if (!armed) { armed = 1; $("ib-reset").textContent = "[ really reset? ]"; setTimeout(() => { armed = 0; $("ib-reset").textContent = "[ reset ]"; }, 4000); return; }
    armed = 0; $("ib-reset").textContent = "[ reset ]"; S = { done: {}, skip: {}, start: DEF }; save(); render();
  };
  $("ib-export").onclick = () => {
    const a = document.createElement("a");
    a.href = URL.createObjectURL(new Blob([JSON.stringify(S, null, 1)], { type: "application/json" }));
    a.download = "0xday-ibm-progress-" + iso(new Date()) + ".json"; a.click(); URL.revokeObjectURL(a.href);
  };
  $("ib-import").onclick = () => $("ib-file").click();
  $("ib-file").onchange = () => {
    const f = $("ib-file").files[0]; if (!f) return;
    f.text().then(t => {
      const v = JSON.parse(t); let k = 0;
      Object.keys(v.done || {}).forEach(id => { if (ids.has(id)) { S.done[id] = String(v.done[id]).slice(0, 10); k++; } });
      if (v.skip && typeof v.skip === "object") Object.keys(v.skip).forEach(w => { if (+w >= 1 && +w <= N) S.skip[w] = 1; });
      if (parse(v.start)) S.start = v.start;
      save(); $("ib-msg").textContent = "imported " + k + " steps."; render();
    }).catch(() => { $("ib-msg").textContent = "that file is not a valid progress export."; });
  };
  render();
})();
