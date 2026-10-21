import { useState } from "react";
import reactLogo from "./assets/react.svg";
import { invoke } from "@tauri-apps/api/core";
import logo from "./assets/noxium-logo.svg";
import { NavButton } from "./Components.jsx";
import "./App.css";

const navItems = [
  { id: "player", text: "PLAYER" },
  { id: "server", text: "SERVER" },
  { id: "visual", text: "VISUAL" },
  { id: "aimbot", text: "AIMBOT" },
  { id: "explorer", text: "EXPLORER" },
  { id: "settings", text: "SETTINGS" }
];

function App() {
  return (
    <main className="flex flex-col">
      <div id="bg" className="h-dvh w-dvw">
        <div className="flex flex-row w-full p-2.5 items-center gap-1">
          <img src={logo} className="aspect-square size-16.5"/>
          <div className="flex flex-row h-full px-2.5">
            {navItems.map((item) => (
              <div className="flex"><NavButton
                key={item.id}
                id={item.id}
                text={item.text}
                onClick={() => console.log(`clicked ${item.text} big bro`)}
              /></div>
            ))}
          </div>
        </div>
      </div>
    </main>
  );
}

export default App;
