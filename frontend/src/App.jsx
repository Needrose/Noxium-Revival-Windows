// @limnixz

import { useCallback, useEffect, useMemo, useReducer, useRef, useState } from "react";
import { invoke } from "@tauri-apps/api/core";
import { listen } from "@tauri-apps/api/event";
import { openPath } from "@tauri-apps/plugin-opener";
import { enableClickThrough } from "./utils/clickThrough";
import { enableVirtualPointer } from "./utils/virtualPointer";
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
    if (id === "requestPermissions") {
      try {
        const status = await invoke("request_permissions");
        const missing = [
          !status.accessibility && "Accessibility",
          !status.inputMonitoring && "Input Monitoring",
          !status.eventControl && "event control",
        ].filter(Boolean);
        notify({
          title: missing.length ? "permissions still needed" : "permissions ready",
          message: missing.length
            ? `Allow ${missing.join(", ")} in System Settings, then reopen Noxium.`
            : "Noxium has the permissions it needs.",
        });
      } catch (error) {
        notify({
          title: "could not request permissions",
          message: error instanceof Error ? error.message : String(error),
        });
      }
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
    const stopPointer = enableVirtualPointer();
    return () => {
      stopRects();
      stopPointer();
    };
  }, []);

  useEffect(() => {
    let previousPress = 0;
    let stopped = false;
    let unlisten;
    let unlistenOutside;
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
      else unlisten = stop;
    });
    listen("noxium-outside-click", () => dispatch({ type: "closeSearch" })).then((stop) => {
      if (stopped) stop();
      else unlistenOutside = stop;
    });
    return () => {
      stopped = true;
      unlisten?.();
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
