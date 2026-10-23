import React from "react";

export function NavButton({id, text, onClick, className}) {
  return (
    <button id={id} className={`nav-button flex flex-col items-center justify-center text-white text-xl pt-3.5 gap-3.5 transition-colors duration-200 ${className}`} onClick={onClick}>
      <p className="px-4 flex flex-row justify-center items-center">{text}</p>
      <div className="underline nox-border h-px w-0" />
    </button>
  );
}

export function Toggle({id, onClick, text}) {
  return (
    <div className="flex flex-row cursor-pointer" onClick={onClick} id={id}>
      <p>{text}</p>
      <div className="h-7 w-7 border-3 border-transparent nox-border"/>
    </div>
  );
}