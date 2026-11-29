/* ~/map filter: shows only matching pages, opens their sections. No network, no tracking. */
(function () {
  var q = document.getElementById("mp-q"); if (!q) return;
  var body = document.getElementById("mp-body"), count = document.getElementById("mp-count"), echo = document.getElementById("mp-q-echo"), openBtn = document.getElementById("mp-open");
  var secs = [].slice.call(body.querySelectorAll(".mp__sec")), goals = [].slice.call(body.querySelectorAll(".mp__goal"));
  var allOpen = false;
  function run() {
    var t = q.value.trim().toLowerCase(), words = t.split(/\s+/).filter(Boolean), n = 0;
    echo.textContent = t ? "'" + t + "'" : "''";
    secs.forEach(function (s) {
      var head = (s.querySelector("summary") || s).textContent.toLowerCase(), lis = [].slice.call(s.querySelectorAll("li")), hit = 0;
      var headHit = words.every(function (w) { return head.indexOf(w) >= 0; });
      lis.forEach(function (li) {
        var m = !words.length || headHit || words.every(function (w) { return li.textContent.toLowerCase().indexOf(w) >= 0; });
        li.hidden = !m; if (m) hit++;
      });
      var show = !words.length || headHit || hit > 0;
      s.hidden = !show; if (show) n += lis.length ? hit : 1;
      if (s.tagName === "DETAILS") s.open = allOpen || (words.length > 0 && show);
    });
    goals.forEach(function (g) { g.hidden = !g.querySelector(".mp__sec:not([hidden])"); });
    count.textContent = words.length ? n + " match" + (n === 1 ? "" : "es") : "";
  }
  q.addEventListener("input", run);
  openBtn.addEventListener("click", function () { allOpen = !allOpen; openBtn.textContent = allOpen ? "[ collapse all ]" : "[ expand all ]"; run(); });
  if (location.hash.indexOf("#q=") === 0) { q.value = decodeURIComponent(location.hash.slice(3)); }
  run();
})();
