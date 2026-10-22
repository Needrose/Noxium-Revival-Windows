import { useState } from "react";
import reactLogo from "./assets/react.svg";
import { invoke } from "@tauri-apps/api/core";
import logo from "./assets/noxium-logo.svg";
import { NavButton } from "./Components.jsx";
import "./App.css";


const navItems = [
  { id: "player", text: "PLAYER", },
  { id: "server", text: "SERVER", },
  { id: "visual", text: "VISUAL", },
  { id: "aimbot", text: "AIMBOT", },
  { id: "explorer", text: "EXPLORER", },
  { id: "settings", text: "SETTINGS", }
];

let currentTab = "player";

function App() {
  const [activeTab, setActiveTab] = useState("player");

  return (
    <main className="flex flex-col h-dvh">
      <div id="bg" className="h-full w-full border-4 border-transparent flex flex-col gap-1">
        <div data-tauri-drag-region className="flex flex-row w-full p-2.5 items-center gap-1">
          <img src={logo} className="aspect-square size-16.5"/>
          <div className="flex flex-row px-.5 h-fit">
            {navItems.map((item) => (
              <div className="flex"><NavButton
                key={item.id}
                id={item.id}
                text={item.text}
                className={`btn ${activeTab === item.id ? 'active' : 'inactive'}`}
                onClick={() => {
                  setActiveTab(item.id);
                  currentTab = item.id;
                }}
              /></div>
            ))}
          </div>
        </div>
          <div className="h-1 w-full bg-[radial-gradient(50%_50%_at_50%_50%,#370065_0%,rgba(62,0,115,0.80)_30.12%,rgba(68,0,125,0)_110%)]"></div>
      </div>
    </main>
  );  
}

console.log(currentTab);
export default App;
