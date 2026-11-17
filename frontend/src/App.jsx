import { useRef, useState } from "react";
import { invoke } from "@tauri-apps/api/core";
import { IconUser } from '@tabler/icons-react';
import { useEffect } from "react";
import { enableClickThrough } from "./utils/clickThrough";
import { enableVirtualPointer } from "./utils/virtualPointer";
import { Sidebar, Switcher, Tab } from "./Components.jsx"
import { externalTabs, executorTabs, globalTabs, withoutDividers } from "./utils/tabs";
import "./App.css";

const selectableGlobalTabs = withoutDividers(globalTabs);
const allTabs = [...withoutDividers(externalTabs), ...withoutDividers(executorTabs), ...selectableGlobalTabs];

function App() {
  const [mode, setMode] = useState("external");
  const [activeTab, setActiveTab] = useState(null);
  const [selectedByMode, setSelectedByMode] = useState({ external: null, executor: null });
  const registry = useRef(new Map());
  const activeCategory = selectableGlobalTabs.some((tab) => tab.id === activeTab?.id) ? "global" : mode;
  const selectTab = (id) => {
    if (id == null) {
      if (activeTab && !selectableGlobalTabs.some((tab) => tab.id === activeTab.id)) {
        setSelectedByMode((saved) => ({ ...saved, [mode]: null }));
      }
      setActiveTab(null);
      return;
    }

    const selected = allTabs.find((tab) => tab.id === id) ?? null;
    setActiveTab(selected);
    if (selected && !selectableGlobalTabs.some((tab) => tab.id === selected.id)) {
      setSelectedByMode((saved) => ({ ...saved, [mode]: selected.id }));
    }
  };
  const changeMode = (nextMode) => {
    setMode(nextMode);
    if (selectableGlobalTabs.some((tab) => tab.id === activeTab?.id)) return;

    const rememberedId = selectedByMode[nextMode];
    if (rememberedId) {
      setActiveTab(allTabs.find((tab) => tab.id === rememberedId) ?? null);
      return;
    }

    const leavingModeHasSelection =
      activeTab && !selectableGlobalTabs.some((tab) => tab.id === activeTab.id);
    if (!leavingModeHasSelection) {
      setActiveTab(null);
      return;
    }

    const nextTabs = nextMode === "executor" ? executorTabs : externalTabs;
    const defaultId = withoutDividers(nextTabs)[0]?.id ?? null;
    setActiveTab(allTabs.find((tab) => tab.id === defaultId) ?? null);
    if (defaultId) setSelectedByMode((saved) => ({ ...saved, [nextMode]: defaultId }));
  };

  useEffect(() => {
    const stopRects = enableClickThrough();
    const stopPointer = enableVirtualPointer();
    return () => {
      stopRects();
      stopPointer();
    };
  }, []);

  return (
    <main className="flex flex-col w-dvw h-dvh">
      <div className="flex flex-1 min-h-0 items-center pl-4">
        <Sidebar
          registry={registry.current}
          value={activeTab?.id ?? null}
          onChange={selectTab}
          tabs={mode === "executor" ? executorTabs : externalTabs}
        />
      </div>
      <div className="flex justify-center w-full h-fit py-4">
        <Switcher registry={registry.current} value={mode} onChange={changeMode} />
      </div>
      <Tab
        registry={registry.current}
        open={Boolean(activeTab)}
        category={activeCategory}
        title={activeTab?.tooltip?.toLowerCase()}
        onClose={() => selectTab(null)}
      />
    </main>
  );
}

export default App;
