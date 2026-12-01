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

const nonTextInputTypes = ["button", "checkbox", "radio", "range", "submit", "reset", "file", "color", "image"];

const isTextField = (element) =>
  element instanceof HTMLTextAreaElement ||
  (element instanceof HTMLInputElement && !nonTextInputTypes.includes(element.type));

const caretIndexAt = (field, clientX) => {
  if (!(field instanceof HTMLInputElement)) return field.value.length;
  const style = getComputedStyle(field);
  const rect = field.getBoundingClientRect();
  const context = (caretIndexAt.canvas ??= document.createElement("canvas")).getContext("2d");
  context.font = `${style.fontWeight} ${style.fontSize} ${style.fontFamily}`;
  const x = clientX - rect.left - parseFloat(style.paddingLeft) - parseFloat(style.borderLeftWidth) + field.scrollLeft;
  let previousWidth = 0;
  for (let index = 1; index <= field.value.length; index++) {
    const width = context.measureText(field.value.slice(0, index)).width;
    if (x < (previousWidth + width) / 2) return index - 1;
    previousWidth = width;
  }
  return field.value.length;
};

const canScroll = (node, deltaX, deltaY) => {
  const style = getComputedStyle(node);
  const scrollsY = /(auto|scroll)/.test(style.overflowY) && node.scrollHeight > node.clientHeight;
  const scrollsX = /(auto|scroll)/.test(style.overflowX) && node.scrollWidth > node.clientWidth;
  const movesY =
    scrollsY &&
    deltaY !== 0 &&
    (deltaY < 0 ? node.scrollTop > 0 : node.scrollTop + node.clientHeight < node.scrollHeight - 1);
  const movesX =
    scrollsX &&
    deltaX !== 0 &&
    (deltaX < 0 ? node.scrollLeft > 0 : node.scrollLeft + node.clientWidth < node.scrollWidth - 1);
  return movesX || movesY;
};

const scrollsOn = (node, axis) => {
  const style = getComputedStyle(node);
  return axis === "y"
    ? /(auto|scroll)/.test(style.overflowY) && node.scrollHeight > node.clientHeight
    : /(auto|scroll)/.test(style.overflowX) && node.scrollWidth > node.clientWidth;
};

const scrollTargetFor = (element, deltaX, deltaY) => {
  for (let node = element; node && node !== document.documentElement; node = node.parentElement) {
    if (canScroll(node, deltaX, deltaY)) return node;
  }
  for (let node = element; node && node !== document.documentElement; node = node.parentElement) {
    if (scrollsOn(node, "y") || scrollsOn(node, "x")) return node;
  }
  return null;
};

const scrollerAt = (clientX, clientY, deltaX, deltaY) => {
  const area = (node) => {
    const { width, height } = node.getBoundingClientRect();
    return width * height;
  };
  const hits = [...document.querySelectorAll("[data-solid], [data-solid] *")]
    .filter((node) => {
      const rect = node.getBoundingClientRect();
      return (
        clientX >= rect.left && clientX <= rect.right && clientY >= rect.top && clientY <= rect.bottom &&
        (scrollsOn(node, "y") || scrollsOn(node, "x"))
      );
    })
    .sort((a, b) => area(a) - area(b));
  return hits.find((node) => canScroll(node, deltaX, deltaY)) ?? hits[0] ?? null;
};

export function enableVirtualPointer() {
  let hovered = null;
  let pressed = null;
  let rightPressed = null;
  let tabDragStart = null;
  let suppressTabClick = false;
  let cursorMode = "default";
  let stopped = false;
  let unlisten = null;
  let textInputActive = false;
  let scrollLock = null;
  const scrollRemainder = { x: 0, y: 0 };

  const applyScroll = (node, deltaX, deltaY) => {
    const ratio = window.devicePixelRatio || 1;
    scrollRemainder.x += scrollsOn(node, "x") ? deltaX : 0;
    scrollRemainder.y += scrollsOn(node, "y") ? deltaY : 0;
    const moveX = Math.round(scrollRemainder.x * ratio) / ratio;
    const moveY = Math.round(scrollRemainder.y * ratio) / ratio;
    scrollRemainder.x -= moveX;
    scrollRemainder.y -= moveY;
    if (moveX || moveY) node.scrollBy({ left: moveX, top: moveY, behavior: "instant" });
  };

  const syncTextInput = () => {
    const element = document.activeElement;
    const active = isTextField(element) && element.isConnected;
    if (active === textInputActive) return;
    textInputActive = active;
    invoke("set_text_input", { active });
  };
  const syncSoon = () => setTimeout(syncTextInput, 0);
  const onKeyDown = (event) => {
    if (event.key === "Escape" && isTextField(document.activeElement)) document.activeElement.blur();
  };
  document.addEventListener("focusin", syncSoon);
  document.addEventListener("focusout", syncSoon);
  document.addEventListener("keydown", onKeyDown);
  const syncInterval = setInterval(syncTextInput, 250);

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

  listen("noxium-pointer", ({ payload: [kind, clientX, clientY, metaKey, deltaX = 0, deltaY = 0] }) => {
    const found = document.elementFromPoint(clientX, clientY);
    const target = found?.closest("[data-solid]") ? found : null;
    setHovered(target, clientX, clientY);

    const targetCursor = target ? getComputedStyle(target).cursor : "default";
    const nextCursorMode = targetCursor === "pointer"
      ? "pointer"
      : targetCursor.includes("resize")
        ? "resize"
        : targetCursor === "not-allowed"
          ? "not-allowed"
          : "default";
    if (nextCursorMode !== cursorMode) {
      cursorMode = nextCursorMode;
      invoke("set_pointer", { cursor: cursorMode });
    }

    if (kind === 0) {
      if (tabDragStart && Math.hypot(clientX - tabDragStart.x, clientY - tabDragStart.y) >= 5) {
        suppressTabClick = true;
      }
      if (clientX > -1000) document.dispatchEvent(new PointerEvent("pointermove", pointerInit(clientX, clientY, metaKey)));
    } else if (kind === 1) {
      pressed = clickableOf(target);
      tabDragStart = target?.closest("[data-panel-drag]") && !target?.closest("[data-panel-no-drag]")
        ? { x: clientX, y: clientY }
        : null;
      suppressTabClick = false;
      target?.dispatchEvent(new PointerEvent("pointerdown", pointerInit(clientX, clientY, metaKey)));
      target?.dispatchEvent(new MouseEvent("mousedown", { bubbles: true, clientX, clientY }));

      const field = target?.closest("input, textarea");
      if (isTextField(field)) {
        field.focus();
        if (field.hasAttribute("data-select-all")) {
          field.select();
        } else {
          const caret = caretIndexAt(field, clientX);
          field.setSelectionRange(caret, caret);
        }
      } else if (isTextField(document.activeElement)) {
        document.activeElement.blur();
      }
      syncSoon();
    } else if (kind === 2) {
      target?.dispatchEvent(new MouseEvent("mouseup", { bubbles: true, clientX, clientY }));
      document.dispatchEvent(new PointerEvent("pointerup", pointerInit(clientX, clientY, metaKey)));
      const released = clickableOf(target);
      if (released && released === pressed && !suppressTabClick) {
        released.dispatchEvent(new MouseEvent("click", {
          bubbles: true,
          cancelable: true,
          view: window,
          clientX,
          clientY,
          button: 0,
          buttons: 0,
          detail: 1,
          metaKey,
        }));
      } else if (!target) {
        document.dispatchEvent(new CustomEvent("noxium-outside-click"));
      }
      pressed = null;
      tabDragStart = null;
      suppressTabClick = false;
    } else if (kind === 3) {
      rightPressed = clickableOf(target);
    } else if (kind === 4) {
      const released = clickableOf(target);
      if (released && released === rightPressed) {
        released.dispatchEvent(new MouseEvent("contextmenu", {
          bubbles: true,
          cancelable: true,
          clientX,
          clientY,
          button: 2,
          buttons: 0,
          metaKey,
        }));
      }
      rightPressed = null;
    } else if (kind === 6) {
      const wheel = new WheelEvent("wheel", { bubbles: true, cancelable: true, clientX, clientY, deltaX, deltaY, deltaMode: 0 });
      target?.dispatchEvent(wheel);
      if (wheel.defaultPrevented) return;

      let node = scrollLock?.node?.isConnected ? scrollLock.node : null;
      if (!node) {
        node = scrollTargetFor(target, deltaX, deltaY) ?? scrollerAt(clientX, clientY, deltaX, deltaY);
        scrollRemainder.x = 0;
        scrollRemainder.y = 0;
      }
      if (!node) return;

      clearTimeout(scrollLock?.timer);
      scrollLock = { node, timer: setTimeout(() => { scrollLock = null; }, 150) };
      applyScroll(node, deltaX, deltaY);
    }
  }).then((stop) => {
    if (stopped) stop();
    else unlisten = stop;
  });

  return () => {
    stopped = true;
    unlisten?.();
    clearInterval(syncInterval);
    clearTimeout(scrollLock?.timer);
    document.removeEventListener("focusin", syncSoon);
    document.removeEventListener("focusout", syncSoon);
    document.removeEventListener("keydown", onKeyDown);
    if (textInputActive) invoke("set_text_input", { active: false });
    setHovered(null, 0, 0);
  };
}
