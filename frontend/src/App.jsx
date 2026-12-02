// @limnixz

import { useCallback, useEffect, useMemo, useReducer, useRef, useState } from "react";
import { invoke } from "@tauri-apps/api/core";
import { listen } from "@tauri-apps/api/event";
import { openPath } from "@tauri-apps/plugin-opener";
import { enableClickThrough } from "./utils/clickThrough";
import { Sidebar, Switcher, Tab, Search, Explorer, Notifications } from "./Components";
import { externalTabs, executorTabs } from "./utils/tabs";
import { allTabs, initialTabState, isOpenInGroup, tabReducer, visibleOpenIds } from "./utils/tabState";
import { searchIndex } from "./utils/searchIndex";
import { bindings, importConfig, readAll, resetAll, send, subscribe } from "./utils/backend";
import { notify } from "./utils/notifications";
import "./App.css";

const same = (a, b) =>
  a === b || (Array.isArray(a) && Array.isArray(b) && a.length === b.length && a.every((item, index) => item === b[index]));

function App() {
  const [state, dispatch] = useReducer(tabReducer, initialTabState);
  const [values, setValues] = useState({});
  const [explorerOpen, setExplorerOpen] = useState(false);
  const [focusRequest, setFocusRequest] = useState(null);
  const configPicker = useRef(null);
  useEffect(() => {
    if (!focusRequest) return;
    const timer = setTimeout(() => setFocusRequest(null), 2500);
    return () => clearTimeout(timer);
  }, [focusRequest]);
  const touched = useRef({});
  const setValue = useCallback((key, value) => {
    const binding = bindings[key];
    if (binding) {
      touched.current[key] = Date.now();
      send(binding.feature, binding.field, binding.invert ? !value : value);
    }
    setValues((current) => ({ ...current, [key]: value }));
  }, []);

  const applySnapshot = useCallback((data, force = false) => {
    const now = Date.now();
    setValues((current) => {
      let next = current;
      for (const [key, { feature, field, invert }] of Object.entries(bindings)) {
        const stored = data[feature]?.[field];
        const value = invert && typeof stored === "boolean" ? !stored : stored;
        if (value === undefined || same(value, current[key])) continue;
        if (!force && now - (touched.current[key] ?? 0) < 1000) continue;
        if (next === current) next = { ...current };
        next[key] = value;
      }
      return next;
    });
  }, []);

  useEffect(() => subscribe(applySnapshot), [applySnapshot]);

  const handleConfigFile = async (event) => {
    const file = event.currentTarget.files?.[0];
    event.currentTarget.value = "";
    if (!file) return;
    if (!/\.(json|jsonc)$/i.test(file.name)) {
      notify({ title: "config import failed", message: "Choose a .json or .jsonc file." });
      return;
    }

    try {
      await importConfig(await file.text());
      notify({ title: "config imported", message: `${file.name} is now the active config.` });
    } catch (error) {
      notify({
        title: "config import failed",
        message: error instanceof Error ? error.message : String(error),
      });
    }
  };

  const handleAction = useCallback(async (id) => {
    if (id === "testNotification") {
      notify({ title: "test notification", message: "this is what a notification looks like" });
      return;
    }
    if (id === "showConfig") {
      try {
        await openPath(await invoke("external_config_directory"));
      } catch (error) {
        notify({
          title: "could not open config folder",
          message: error instanceof Error ? error.message : String(error),
        });
      }
      return;
    }
    if (id === "importConfig") {
      configPicker.current?.click();
      return;
    }
    if (id !== "resetSettings") return;
    touched.current = {};
    setValues({});
    try {
      await resetAll();
      applySnapshot(await readAll(), true);
    } catch {}
  }, [applySnapshot]);
  const registry = useRef(new Map());
  const panelCloseRequest = useRef(null);
  const registerPanelCloseRequest = useCallback((handler) => {
    panelCloseRequest.current = handler;
  }, []);

  const activeTab = allTabs.find((tab) => tab.id === state.activeId) ?? null;
  const activeCategory = activeTab ? activeTab.category : state.mode;
  const searchOpen = state.activeId === "nav-search";
  const searchItems = useMemo(
    () => searchIndex.filter((entry) => entry.category === state.mode || entry.category === "global"),
    [state.mode],
  );

  const selectTab = (id) => {
    if (id === "nav-explorer") {
      setExplorerOpen((open) => !open);
      dispatch({ type: "closeSearch" });
      return;
    }
    dispatch({ type: id === "nav-search" ? "toggleSearch" : "select", id });
  };
  const goToSearchEntry = (entry) => {
    if (entry.featureId) {
      setFocusRequest({ tabId: entry.tabId, featureId: entry.featureId, parentId: entry.parentId, nonce: Date.now() });
    }
    selectTab(entry.tabId);
  };
  const selectOnlyTab = (id) => dispatch({ type: "selectOnly", id });
  const activatePanelTab = (id) => dispatch({ type: "activate", id });
  const closePanelTab = (id) => dispatch({ type: "close", id });
  const closeAllTabs = () => dispatch({ type: "closeAll" });
  const changeMode = (mode) => dispatch({ type: "changeMode", mode });
  const toggleMultiTab = (id) => {
    if (panelCloseRequest.current && isOpenInGroup(state, id)) {
      panelCloseRequest.current(id);
      return;
    }
    dispatch({ type: "toggleMulti", id });
  };

  const openedTabIds = visibleOpenIds(state);
  const activeTabIsVisible = activeTab && (activeTab.category === state.mode || activeTab.category === "global");
  const displayedTabIds = openedTabIds.includes(activeTab?.id)
    ? openedTabIds
    : activeTabIsVisible ? [...openedTabIds, activeTab.id] : openedTabIds;
  const displayedTabs = displayedTabIds
    .map((id) => allTabs.find((tab) => tab.id === id))
    .filter((tab) => tab && tab.id !== "nav-search");

  useEffect(() => {
    const stopRects = enableClickThrough();
    let cursor = "default";
    let hovered = null;
    let stopHover = null;
    let stopped = false;
    const setHovered = (next, x, y) => {
      if (next === hovered) return;
      const old = [];
      const current = [];
      for (let node = hovered; node; node = node.parentElement) old.push(node);
      for (let node = next; node; node = node.parentElement) current.push(node);
      old.filter((node) => !current.includes(node)).forEach((node) => node.removeAttribute("data-hover"));
      current.filter((node) => !old.includes(node)).forEach((node) => node.setAttribute("data-hover", ""));
      hovered?.dispatchEvent(new MouseEvent("mouseout", { bubbles: true, relatedTarget: next, clientX: x, clientY: y }));
      next?.dispatchEvent(new MouseEvent("mouseover", { bubbles: true, relatedTarget: hovered, clientX: x, clientY: y }));
      hovered = next;
    };
    listen("noxium-hover", ({ payload: [x, y] }) => {
      const found = x < 0 ? null : document.elementFromPoint(x, y);
      setHovered(found?.closest("[data-solid]") ? found : null, x, y);
    }).then((stop) => {
      if (stopped) stop();
      else stopHover = stop;
    });
    const syncCursor = (event) => {
      const target = event.target instanceof Element ? event.target : null;
      const style = target?.closest("[data-solid]") ? getComputedStyle(target).cursor : "default";
      const next = style.includes("resize") ? "resize" : style;
      if (next === cursor) return;
      cursor = next;
      invoke("set_pointer", { cursor: next });
    };
    const resetCursor = () => {
      cursor = "default";
      invoke("set_pointer", { cursor });
    };
    const textField = (element) =>
      element instanceof HTMLTextAreaElement ||
      (element instanceof HTMLInputElement && !["button", "checkbox", "file", "image", "radio", "range", "reset", "submit"].includes(element.type));
    let timer;
    const syncTextInput = () => {
      clearTimeout(timer);
      timer = setTimeout(() => invoke("set_text_input", { active: textField(document.activeElement) }), 0);
    };
    const captureMouse = () => invoke("set_mouse_capture", { active: true });
    const releaseMouse = () => invoke("set_mouse_capture", { active: false });
    const loseFocus = () => {
      releaseMouse();
      dispatch({ type: "closeSearch" });
    };
    document.addEventListener("focusin", syncTextInput);
    document.addEventListener("focusout", syncTextInput);
    document.addEventListener("pointermove", syncCursor, true);
    document.addEventListener("pointerover", syncCursor, true);
    document.addEventListener("pointerdown", captureMouse, true);
    document.addEventListener("pointerup", releaseMouse, true);
    window.addEventListener("blur", loseFocus);
    return () => {
      stopped = true;
      stopHover?.();
      setHovered(null, -1, -1);
      stopRects();
      clearTimeout(timer);
      document.removeEventListener("focusin", syncTextInput);
      document.removeEventListener("focusout", syncTextInput);
      document.removeEventListener("pointermove", syncCursor, true);
      document.removeEventListener("pointerover", syncCursor, true);
      document.removeEventListener("pointerdown", captureMouse, true);
      document.removeEventListener("pointerup", releaseMouse, true);
      window.removeEventListener("blur", loseFocus);
      invoke("set_text_input", { active: false });
      resetCursor();
      releaseMouse();
    };
  }, []);

  useEffect(() => {
    let stopped = false;
    let unlistenAlt;
    let unlistenOutside;
    let previousPress = 0;
    listen("noxium-left-alt", () => {
      const now = performance.now();
      if (now - previousPress <= 400) {
        previousPress = 0;
        dispatch({ type: "toggleSearch" });
      } else {
        previousPress = now;
      }
    }).then((stop) => {
      if (stopped) stop();
      else unlistenAlt = stop;
    });
    listen("noxium-outside-ui", () => {
      invoke("set_pointer", { cursor: "default" });
      dispatch({ type: "closeSearch" });
      previousPress = 0;
    }).then((stop) => {
      if (stopped) stop();
      else unlistenOutside = stop;
    });
    return () => {
      stopped = true;
      unlistenAlt?.();
      unlistenOutside?.();
    };
  }, []);

  return (
    <main className="flex flex-col w-dvw h-dvh">
      <div className="flex flex-1 min-h-0 items-center pl-4">
        <Sidebar
          registry={registry.current}
          value={state.activeId}
          onChange={selectTab}
          onContextTab={toggleMultiTab}
          onCommandTab={selectOnlyTab}
          selectedIds={explorerOpen ? [...openedTabIds, "nav-explorer"] : openedTabIds}
          disabledOptions={["nav-explorer"]}
          tabs={state.mode === "executor" ? executorTabs : externalTabs}
        />
      </div>
      <div className="flex justify-center w-full h-fit py-4">
        <Switcher registry={registry.current} value={state.mode} onChange={changeMode} disabledOptions={["executor"]} />
      </div>
      <Tab
        registry={registry.current}
        onRegisterCloseTab={registerPanelCloseRequest}
        onCloseTabStart={closePanelTab}
        mode={state.mode}
        open={Boolean(activeTab) && !searchOpen}
        category={activeCategory}
        title={activeTab?.tooltip?.toLowerCase()}
        onClose={closeAllTabs}
        tabs={displayedTabs}
        activeId={activeTab?.id}
        onSelectTab={activatePanelTab}
        values={values}
        onValueChange={setValue}
        onAction={handleAction}
        focus={focusRequest}
      />
      <Explorer registry={registry.current} open={explorerOpen} />
      <input
        ref={configPicker}
        type="file"
        accept=".json,.jsonc,application/json"
        hidden
        onChange={handleConfigFile}
      />
      <Search
        open={searchOpen}
        items={searchItems}
        onSelect={goToSearchEntry}
        onDismiss={() => dispatch({ type: "closeSearch" })}
      />
      <Notifications />
    </main>
  );
}

export default App;
