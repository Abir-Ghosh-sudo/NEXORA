"use client";

import { FormEvent, ReactNode, useEffect, useState } from "react";

interface AnimatedSpanProps { children: ReactNode; className?: string; delay?: number }
export function AnimatedSpan({ children, className = "", delay = 0 }: AnimatedSpanProps) {
  return <div className={`terminal-sequence-line ${className}`} style={{ animationDelay: `${delay}ms` }}>{children}</div>;
}

interface TypingAnimationProps { children: string; className?: string; duration?: number; delay?: number }
export function TypingAnimation({ children, className = "", duration = 32, delay = 0 }: TypingAnimationProps) {
  const [shown, setShown] = useState("");
  useEffect(() => {
    let index = 0;
    let interval: number | undefined;
    const start = window.setTimeout(() => {
      interval = window.setInterval(() => {
        index += 1;
        setShown(children.slice(0, index));
        if (index >= children.length && interval !== undefined) {
          window.clearInterval(interval);
          interval = undefined;
        }
      }, duration);
    }, delay);
    return () => {
      window.clearTimeout(start);
      if (interval !== undefined) window.clearInterval(interval);
    };
  }, [children, delay, duration]);
  return <span className={className}>{shown}</span>;
}

interface TerminalProps { children: ReactNode; className?: string; label?: string }
export function Terminal({ children, className = "", label = "nexora · interactive preview" }: TerminalProps) {
  return <div className={`terminal live-terminal ${className}`}>
    <div className="terminal-bar"><span className="terminal-dots"><i/><i/><i/></span><span className="terminal-window-title">{label}</span><span className="terminal-live"><i/> LIVE PREVIEW</span></div>
    <div className="terminal-screen"><div className="terminal-output">{children}</div></div>
    <div className="terminal-status"><span><i/> SESSION READY</span><span>DEMO ENVIRONMENT · SAFE MODE</span></div>
  </div>;
}

const responses: Record<string, string[]> = {
  help: ["Available demo commands:", "  help       show this guide", "  status     inspect demo workspace", "  init       preview workspace setup", "  clear      clear terminal output"],
  status: ["Workspace: nexora-demo", "Native modules: runtime · configuration · diagnostics", "Environment: interactive preview", "Execution: simulated — no system commands run"],
  init: ["$ preparing workspace preview...", "✓ Project structure mapped", "✓ Module boundaries loaded", "✓ Ready for your next step"],
};

export function LiveTerminal() {
  const [command, setCommand] = useState("");
  const [history, setHistory] = useState<string[]>([]);
  const [started, setStarted] = useState(false);

  useEffect(() => {
    const timer = window.setTimeout(() => setStarted(true), 500);
    return () => window.clearTimeout(timer);
  }, []);

  function run(event: FormEvent<HTMLFormElement>) {
    event.preventDefault();
    const value = command.trim().toLowerCase();
    if (!value) return;
    if (value === "clear") setHistory([]);
    else setHistory((items) => [...items, "› " + value, ...(responses[value] ?? ["Command not found. Type help to see the demo commands."])].slice(-10));
    setCommand("");
  }

  return <div className="terminal live-terminal">
    <div className="terminal-bar"><span className="terminal-dots"><i/><i/><i/></span><span className="terminal-window-title">nexora — workspace preview</span><span className="terminal-live"><i/> LIVE PREVIEW</span></div>
    <div className="terminal-screen" aria-live="polite">
      <div className="terminal-output">
        {!started ? <TypingAnimation duration={28}>$ booting nexora-demo environment...</TypingAnimation> : <>
          <AnimatedSpan className="terminal-muted">NEXORA interactive preview · safe demo</AnimatedSpan>
          <AnimatedSpan className="terminal-success" delay={100}>✓ Native foundations discovered</AnimatedSpan>
          <AnimatedSpan className="terminal-success" delay={240}>✓ Configuration interface loaded</AnimatedSpan>
          <AnimatedSpan className="terminal-success" delay={380}>✓ Developer workspace ready</AnimatedSpan>
          <AnimatedSpan className="terminal-muted" delay={520}>Type help to explore available commands.</AnimatedSpan>
        </>}
        {history.map((line, index) => <div key={index} className={line.startsWith("✓") ? "terminal-success" : line.startsWith("›") ? "terminal-command" : "terminal-muted"}>{line}</div>)}
      </div>
      <form className="terminal-input-row" onSubmit={run}><span>›</span><input value={command} onChange={(event) => setCommand(event.target.value)} aria-label="Terminal demo command" placeholder="try help..." autoComplete="off" /><i className="terminal-cursor" /></form>
    </div>
    <div className="terminal-status"><span><i/> SESSION READY</span><span>DEMO ENVIRONMENT · SAFE MODE</span></div>
  </div>;
}
