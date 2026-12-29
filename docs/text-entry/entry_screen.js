// Runtime snapshot of packages/browser-platform/src/input/entry_screen.ts, 2026-12-22
function same_box(a, b) {
  return a.x === b.x && a.y === b.y && a.w === b.w && a.h === b.h;
}
function same_keyboard(a, b) {
  return a.mode === b.mode && a.level === b.level && a.title === b.title && a.hint === b.hint && Boolean(a.counter) === Boolean(b.counter) && same_box(a.title_box, b.title_box) && same_box(a.draft_box, b.draft_box) && same_box(a.counter_box, b.counter_box) && same_box(a.hint_box, b.hint_box) && a.cells.length === b.cells.length && a.cells.every((cell, index) => {
    const next = b.cells[index];
    return cell.label === next.label && cell.kind === next.kind && cell.selected === next.selected && same_box(cell.box, next.box);
  });
}
class EntryOverlay {
  host;
  controller;
  frame;
  root;
  painted;
  constructor(host, controller, frame) {
    this.host = host;
    this.controller = controller;
    this.frame = frame;
    const document = host.ownerDocument;
    this.root = document.createElement("div");
    this.root.className = "entry-screen";
    this.root.hidden = !0;
    Object.assign(this.root.style, { position: "absolute", left: "0", top: "0", zIndex: "20", overflow: "hidden", boxSizing: "border-box", fontFamily: "inherit", background: "var(--surface, #12151c)", color: "var(--foreground, #e6e9f0)" });
    this.root.setAttribute("role", "dialog");
    this.root.setAttribute("aria-modal", "true");
    host.append(this.root);
  }
  dispose() {
    this.painted = void 0;
    this.root.remove();
  }
  render() {
    const view = this.controller.view(), frame = this.frame();
    if (!view || !frame) {
      this.painted = void 0;
      this.root.hidden = !0;
      this.root.replaceChildren();
      return;
    }
    const document = this.host.ownerDocument, { width, height, shape } = frame.viewport, viewport = `${width}:${height}:${shape}`, label = this.controller.title || view.title, description = this.controller.description;
    if (this.root.getAttribute("aria-label") !== label)
      this.root.setAttribute("aria-label", label);
    if (this.root.getAttribute("aria-description") !== (description || null))
      if (description)
        this.root.setAttribute("aria-description", description);
      else
        this.root.removeAttribute("aria-description");
    const previous = this.painted;
    if (previous && previous.viewport === viewport && same_keyboard(previous.view, view)) {
      if (previous.view.draft !== view.draft)
        previous.draft.textContent = view.draft;
      if (previous.counter && previous.view.counter !== view.counter)
        previous.counter.textContent = view.counter;
      previous.view = view;
      return;
    }
    this.root.hidden = !1;
    this.root.dataset.mode = view.mode;
    Object.assign(this.root.style, { width: `${width}px`, height: `${height}px`, borderRadius: shape === "round" ? "50%" : "0" });
    const place = (el, box) => {
      Object.assign(el.style, { position: "absolute", left: `${box.x}px`, top: `${box.y}px`, width: `${box.w}px`, height: `${box.h}px`, boxSizing: "border-box", overflow: "hidden", whiteSpace: "nowrap", textOverflow: "ellipsis", textAlign: "center", display: "block" });
    }, text_box = (cls, text, box, extra = {}) => {
      const el = document.createElement("div");
      el.className = cls;
      el.textContent = text;
      place(el, box);
      el.style.lineHeight = `${Math.max(1, box.h)}px`;
      Object.assign(el.style, extra);
      return el;
    }, children = [
      text_box("entry-title", view.title, view.title_box, { fontWeight: "600", fontSize: shape === "round" && Math.min(width, height) >= 160 && Math.min(width, height) < 230 ? "12px" : "13px" }),
      text_box("entry-draft", view.draft, view.draft_box, { border: "1px solid var(--border, #39404f)", borderRadius: "6px", fontFamily: "monospace", fontSize: view.draft_box.h <= 16 ? "12px" : "14px", lineHeight: `${Math.max(1, view.draft_box.h - 2)}px`, background: "var(--field, #0d1016)" })
    ];
    if (view.counter)
      children.push(text_box("entry-counter", view.counter, view.counter_box, { fontSize: "11px", opacity: "0.7" }));
    children.push(text_box("entry-hint", view.hint, view.hint_box, { fontSize: "11px", opacity: "0.7" }));
    view.cells.forEach((cell, index) => {
      const key = document.createElement("button");
      key.type = "button";
      key.className = "entry-key";
      key.tabIndex = -1;
      key.textContent = cell.label;
      key.dataset.kind = cell.kind;
      key.dataset.selected = String(cell.selected);
      key.setAttribute("aria-label", cell.label);
      place(key, cell.box);
      Object.assign(key.style, {
        padding: "0",
        fontSize: "13px",
        cursor: "pointer",
        borderRadius: "5px",
        border: "1px solid var(--border, #39404f)",
        background: cell.selected ? "var(--accent, #6ea8fe)" : "var(--raised, #1c212b)",
        color: cell.selected ? "var(--on-accent, #0b0e14)" : "inherit"
      });
      key.addEventListener("click", (event) => {
        event.preventDefault();
        event.stopPropagation();
        this.controller.pick(index);
      });
      children.push(key);
    });
    this.root.replaceChildren(...children);
    this.painted = { view, viewport, draft: children[1], counter: view.counter ? children[2] : void 0 };
  }
}