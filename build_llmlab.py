"""~/ai/llm-lab: tokenizer, next-token probabilities and attention in the browser. Called from build.py as build_llmlab.build(page, esc).
Behaviour in llm-lab.js, styles in llm-lab.css. No libraries, no network."""
import hashlib


def build(page, esc):
    v = hashlib.sha1((open("llm-lab.js").read() + open("llm-lab.css").read()).encode()).hexdigest()[:8]
    body = '''<p class="cmd">python -m llm_lab --in-browser</p><h1>~/ai/llm-lab <span class="muted">tokens, next-word odds, attention</span></h1>
<p>Three small machines that run in your browser, one for each early step of a language model: <strong>cut text into tokens</strong>, <strong>turn context into next-token probabilities and sample one</strong>, and <strong>let tokens look at each other with attention</strong>. They are real versions of the mechanisms in <a href="llm-inside.html">inside an LLM</a>, shrunk until you can see all the parts. The honest limits are listed under each one.</p>
<noscript><p class="callout">The lab needs JavaScript.</p></noscript>

<h2># 1. tokenizer <span class="muted small">byte-pair encoding, trained live</span></h2>
<p class="muted small">When the page loads it trains a tiny BPE tokenizer on the practice text below: start from single characters, then repeatedly merge the most frequent adjacent pair into a new token. A leading <code>_</code> marks the start of a word. Type anything to see how it gets cut.</p>
<div class="lm" id="lm-tok">
  <label class="lm__wide">text <input id="tok-in" type="text" value="the model predicts the next token" spellcheck="false"></label>
  <label>merges learned <input id="tok-n" type="range" min="0" max="120" step="1" value="60"><output id="tok-no"></output></label>
  <div class="lm__chips" id="tok-out" aria-live="polite"></div>
  <pre class="lm__stats" id="tok-stats"></pre>
  <details><summary class="muted small">first merges learned</summary><pre class="lm__stats" id="tok-merges"></pre></details>
</div>
<p class="muted small">Try: <code>unbelievably</code>, <code>tokenization</code>, <code>zxqv</code>, and a long number like <code>8675309</code>. Words in the practice text become single tokens; words that are not break into pieces, down to single characters. With 0 merges every character is a token. Real tokenizers do the same thing at the byte level with 100,000+ merges, which is why English is cheap and rare words, other languages, and numbers cost more tokens.</p>

<h2># 2. next-token odds <span class="muted small">a count-based mini language model</span></h2>
<p class="muted small">This model just counts which word followed which in the practice text, then turns the counts into probabilities. A transformer gets to the same kind of output (one probability per possible next token) in a far smarter way, and the sampling controls work identically.</p>
<div class="lm" id="lm-gen">
  <label class="lm__wide">prompt <input id="gen-in" type="text" value="the model" spellcheck="false"></label>
  <div class="lm__ctl">
    <label>context <select id="gen-ctx"><option value="1">last 1 word</option><option value="2">last 2 words</option></select></label>
    <label>temperature <input id="gen-t" type="range" min="0.1" max="3" step="0.1" value="1"><output id="gen-to"></output></label>
    <label>top-k <input id="gen-k" type="range" min="1" max="20" step="1" value="20"><output id="gen-ko"></output></label>
    <label>top-p <input id="gen-p" type="range" min="0.1" max="1" step="0.05" value="1"><output id="gen-po"></output></label>
  </div>
  <div id="gen-bars" class="lm__bars" aria-live="polite"></div>
  <p><button class="btn" id="gen-one" type="button">[ sample one word ]</button> <button class="btn" id="gen-many" type="button">[ generate 15 words ]</button> <button class="btn" id="gen-reset" type="button">[ reset prompt ]</button></p>
  <pre class="lm__stats" id="gen-stats"></pre>
</div>
<p class="muted small">Dimmed bars are removed by top-k or top-p before sampling; the rest are renormalized so they add up to 100 percent. If the prompt ends in a word the practice text never saw, the model falls back to the overall word frequencies, the equivalent of a model with no idea.</p>

<h2># 3. attention <span class="muted small">scaled dot-product, by hand-set vectors</span></h2>
<p class="muted small">Each word has a <strong>query</strong> (what I am looking for) and a <strong>key</strong> (what I offer), as 3 numbers: animate noun, object noun, function word. Attention is real: scores = query dot key, divided by <code>sqrt(3)</code>, future positions masked, then softmax. The vectors are set by hand for this sentence, not learned, so this shows the mechanism, not what a trained model does. Click a row to see its numbers.</p>
<div class="lm" id="lm-att">
  <label>what <code>it</code> is looking for <input id="att-s" type="range" min="0" max="100" step="1" value="10"><output id="att-so"></output></label>
  <div id="att-grid" class="lm__att"></div>
  <pre class="lm__stats" id="att-stats"></pre>
</div>
<p class="muted small">Slide towards <code>object</code> and the weight on <code>ball</code> overtakes <code>dog</code>: the same mechanism, a different query, a different answer. Real models learn their query and key matrices from data, so "it was hungry" and "it was heavy" resolve differently because the learned vectors encode meaning. Each real layer runs many heads like this in parallel.</p>

<h2># things to try</h2>
<ol>
<li><strong>Cost of a word.</strong> Compare <code>the model</code> and <code>zxqvbn</code> at 60 merges. The made-up word costs about one token per letter.</li>
<li><strong>Temperature 0.1.</strong> Click sample 10 times from the prompt <code>the model</code>. It nearly always picks the top bar, so output is repeatable and dull.</li>
<li><strong>Temperature 3.</strong> The bars flatten and unlikely words get picked. This is what "creative" and "unhinged" both look like from the inside.</li>
<li><strong>Top-p at 0.5.</strong> Watch how many bars survive. The number kept changes from prompt to prompt: that is why top-p adapts better than a fixed top-k.</li>
<li><strong>Break the context.</strong> Type a prompt ending in a word the text never used, such as <code>quantum</code>.</li>
<li><strong>Change the answer.</strong> In the attention panel, move the slider until <code>it</code> attends mostly to <code>ball</code>.</li>
</ol>
<p class="muted small">Honest limits: a toy vocabulary from one 300-word text, a counting model with no understanding, and hand-set attention vectors. Chapters: <a href="nn-basics.html">neural nets</a> &middot; <a href="llm-inside.html">inside an LLM</a> &middot; <a href="gen-images.html">images and multimodal</a>. For the NumPy version of attention, see the complex tier of <a href="llm-inside.html">inside an LLM</a>.</p>
<p><a href="../ai.html">cd ~/ai</a></p>'''
    page("ai/llm-lab.html", "llm lab :: ~/ai :: 0xDay", body, depth=1, cur="ai",
         head=f'\n<link rel="stylesheet" href="../llm-lab.css?v={v}">\n<script src="../llm-lab.js?v={v}" defer></script>',
         desc="Browser lab: train a toy BPE tokenizer, sample from next-token probabilities with temperature, top-k and top-p, and see scaled dot-product attention.")
