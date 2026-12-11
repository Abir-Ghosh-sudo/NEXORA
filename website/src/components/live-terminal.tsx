"use client";
import { FormEvent, useEffect, useState } from "react";
const responses: Record<string, string[]> = {
  help: ["Available demo commands:", "  help       show this guide", "  status     inspect demo workspace", "  init       preview workspace setup", "  clear      clear terminal output"],
  status: ["Workspace: nexora-demo", "Core modules: discovered", "Environment: interactive preview", "Execution: simulated — no system commands run"],
  init: ["$ preparing workspace preview...", "✓ Project structure mapped", "✓ Module boundaries loaded", "✓ Ready for your next step"],
};
export function LiveTerminal() {
  const [command, setCommand] = useState("");
  const [history, setHistory] = useState<string[]>(["NEXORA interactive preview · safe demo", "Type help to explore available commands."]);
  const [tick, setTick] = useState(0);
  useEffect(() => { const timer = window.setInterval(() => setTick((value) => value + 1), 850); return () => window.clearInterval(timer); }, []);
  function run(event: FormEvent<HTMLFormElement>) {
    event.preventDefault();
    const value = command.trim().toLowerCase();
    if (!value) return;
    if (value === "clear") setHistory([]);
    else setHistory((items) => [...items, "› " + value, ...(responses[value] ?? ["Command not found. Type help to see the demo commands."])].slice(-10));
    setCommand("");
  }
  return <div className="terminal live-terminal">
    <div className="terminal-bar"><span className="terminal-dots"><i/><i/><i/></span><span className="terminal-window-title">nexora — interactive shell</span><span className="terminal-live"><i/> LIVE PREVIEW</span></div>
    <div className="terminal-screen" aria-live="polite"><div className="terminal-output">{history.map((line, index) => <div key={index} className={line.startsWith("✓") ? "terminal-success" : line.startsWith("›") ? "terminal-command" : "terminal-muted"}>{line}</div>)}</div><form className="terminal-input-row" onSubmit={run}><span>›</span><input value={command} onChange={(event) => setCommand(event.target.value)} aria-label="Terminal demo command" placeholder="try help..." autoComplete="off" /><i className={tick % 2 ? "terminal-cursor dim" : "terminal-cursor"} /></form></div>
    <div className="terminal-status"><span><i/> SESSION READY</span><span>DEMO ENVIRONMENT · SAFE MODE</span></div>
  </div>;
}