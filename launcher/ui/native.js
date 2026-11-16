/* Bridge to GoTVRLauncher.exe (WebView2). Every file, process and folder operation is done natively.
   Outside the launcher executable there is no service: calls fail with code "unavailable" - nothing is simulated. */
window.GoTVRNative = (() => {
  'use strict';
  const wv = window.chrome && window.chrome.webview;
  const pending = new Map();
  let seq = 0;
  if (wv) wv.addEventListener('message', e => {
    const m = e.data;
    if (m && m.event) { window.dispatchEvent(new CustomEvent('gotvr-' + m.event, {detail: m})); return; }
    const p = m && pending.get(m.id);
    if (!p) return;
    pending.delete(m.id);
    if (m.ok) p.resolve(m.result);
    else { const err = new Error((m.error && m.error.message) || 'The launcher could not complete this action.'); err.code = m.error && m.error.code; p.reject(err); }
  });
  function call(action, args = {}) {
    if (!wv) { const e = new Error('Open GoTVRLauncher.exe to use this. The page on its own cannot reach your game folder.'); e.code = 'unavailable'; return Promise.reject(e); }
    const id = ++seq;
    return new Promise((resolve, reject) => { pending.set(id, {resolve, reject}); wv.postMessage({id, action, args}); });
  }
  return {available: !!wv, call};
})();
