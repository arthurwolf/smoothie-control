/* Fitted labels are opt in. Never resize the slot from its measured text. */
(() => {
'use strict';
const root = document.querySelector('#advanced-chapters');
if (!root) return;
let frame = 0;
function fit(slot, maximum, balanced) {
 if(slot.matches('.av-rich,.av-icon-action,.av-setting-main')||slot.querySelector('svg'))return;
 let label = slot.querySelector(':scope > .av-label');
 if (!label && slot.isConnected) { label = document.createElement('span'); label.className = 'av-label'; label.textContent = slot.textContent; slot.replaceChildren(label); }
 if (!label || !slot.isConnected) return;
 slot.style.overflow = 'hidden';
 const style = getComputedStyle(slot);
 const width = Math.floor(slot.clientWidth - parseFloat(style.paddingLeft) - parseFloat(style.paddingRight)) - 2;
 const height = Math.floor(slot.clientHeight - parseFloat(style.paddingTop) - parseFloat(style.paddingBottom)) - 2;
 if (width < 4 || height < 4) return;
 const minimum = 12;
 label.style.width = width + 'px';
 label.style.maxHeight = 'none';
 label.style.textWrap = balanced ? 'balance' : 'wrap';
 label.style.overflow = 'visible';
 slot.dataset.fitOverflow = 'false';
 const measure = size => { label.style.fontSize = size + 'px'; return label.scrollWidth <= width + 1 && label.scrollHeight <= height; };
 if (!measure(minimum)) {
  label.style.textWrap = 'wrap';
  if (!measure(minimum)) slot.dataset.fitOverflow = 'true';
  // The slot scrolls; the full label and accessible name remain present.
  slot.style.overflow = slot.dataset.fitOverflow === 'true' ? 'auto' : 'hidden';
  slot.style.alignItems = slot.dataset.fitOverflow === 'true' ? 'flex-start' : 'center';
  return;
 }
 let low = minimum, high = maximum, best = minimum;
 while (high - low >= 0.5) {
  const middle = Math.floor((high + low) / 2 * 2) / 2;
  if (measure(middle)) { best = middle; low = middle + 0.5; }
  else high = middle - 0.5;
 }
 label.style.fontSize = best + 'px'; slot.style.alignItems = 'center';
}
function refresh() {
 frame = 0;
 for (const device of root.querySelectorAll('.av-device')) {
  const fill = device.dataset.fill === 'true';
  const balanced = device.dataset.balance === 'true';
  for (const slot of device.querySelectorAll('.av-title,.av-output,.av-help')) { fit(slot, slot.classList.contains('av-output') ? 20 : slot.classList.contains('av-help') ? 12 : 16, balanced); }
  for (const button of device.querySelectorAll('button')) {
   const utility = button.parentElement.classList.contains('av-actions') || button.parentElement.classList.contains('av-nav') || button.parentElement.classList.contains('av-list');
   fit(button, fill ? (utility ? 18 : 54) : 16, balanced);
  }
 }
}
function schedule() { if (!frame) frame = requestAnimationFrame(refresh); }
const observer = new ResizeObserver(schedule);
for (const device of root.querySelectorAll('.av-device')) observer.observe(device);
root.addEventListener('av-render', schedule);
root.addEventListener('av-layout-ready', schedule);
document.addEventListener('toggle', schedule, true);
window.addEventListener('resize', schedule);
document.fonts?.addEventListener?.('loadingdone', schedule);
document.fonts?.ready.then(schedule).catch(() => {});
function reveal_fragment() {
 let id; try { id = decodeURIComponent(location.hash.slice(1)); } catch { return; }
 let node = document.getElementById(id);
 while (node) { if (node.tagName === 'DETAILS') node.open = true; node = node.parentElement; }
 schedule();
}
window.addEventListener('hashchange', reveal_fragment);
reveal_fragment();
window.AdvancedFit = {refresh: schedule};
schedule();
})();
