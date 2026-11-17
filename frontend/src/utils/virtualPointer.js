import { listen } from "@tauri-apps/api/event";
import { invoke } from "@tauri-apps/api/core";

const clickableOf = (element) => element?.closest("button, a, [role='button']") ?? element;

const pointerInit = (clientX, clientY, metaKey = false) => ({
  bubbles: true,
  clientX,
  clientY,
  metaKey,
  button: 0,
  pointerId: 1,
  pointerType: "mouse",
  isPrimary: true,
});

const ancestorsOf = (element) => {
  const chain = [];
  for (let node = element; node; node = node.parentElement) chain.push(node);
  return chain;
};

export function enableVirtualPointer() {
  let hovered = null;
  let pressed = null;
  let cursorMode = "default";
  let stopped = false;
  let unlisten = null;

  const setHovered = (next, clientX, clientY) => {
    if (next === hovered) return;
    const previousChain = ancestorsOf(hovered);
    const nextChain = ancestorsOf(next);
    previousChain.filter((node) => !nextChain.includes(node)).forEach((node) => node.removeAttribute("data-hover"));
    nextChain.filter((node) => !previousChain.includes(node)).forEach((node) => node.setAttribute("data-hover", ""));
    hovered?.dispatchEvent(new MouseEvent("mouseout", { bubbles: true, relatedTarget: next, clientX, clientY }));
    next?.dispatchEvent(new MouseEvent("mouseover", { bubbles: true, relatedTarget: hovered, clientX, clientY }));
    hovered = next;
  };

  listen("noxium-pointer", ({ payload: [kind, clientX, clientY, metaKey] }) => {
    const found = document.elementFromPoint(clientX, clientY);
    const target = found?.closest("[data-solid]") ? found : null;
    setHovered(target, clientX, clientY);

    const targetCursor = target ? getComputedStyle(target).cursor : "default";
    const nextCursorMode = targetCursor === "pointer" ? "pointer" : targetCursor.includes("resize") ? "resize" : "default";
    if (nextCursorMode !== cursorMode) {
      cursorMode = nextCursorMode;
      invoke("set_pointer", { cursor: cursorMode });
    }

    if (kind === 0) {
      if (clientX > -1000) document.dispatchEvent(new PointerEvent("pointermove", pointerInit(clientX, clientY, metaKey)));
    } else if (kind === 1) {
      pressed = clickableOf(target);
      target?.dispatchEvent(new PointerEvent("pointerdown", pointerInit(clientX, clientY, metaKey)));
      target?.dispatchEvent(new MouseEvent("mousedown", { bubbles: true, clientX, clientY }));
    } else if (kind === 2) {
      target?.dispatchEvent(new MouseEvent("mouseup", { bubbles: true, clientX, clientY }));
      document.dispatchEvent(new PointerEvent("pointerup", pointerInit(clientX, clientY, metaKey)));
      const released = clickableOf(target);
      if (released && released === pressed) released.click();
      pressed = null;
    }
  }).then((stop) => {
    if (stopped) stop();
    else unlisten = stop;
  });

  return () => {
    stopped = true;
    unlisten?.();
    setHovered(null, 0, 0);
  };
}
