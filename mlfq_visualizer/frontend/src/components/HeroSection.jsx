import React from "react";
import { Cpu, Play, Server, Settings, Zap } from "lucide-react";
import InteractiveHeading from "./InteractiveHeading";

const QUEUE_ACCENTS = ["bg-cyan-400", "bg-blue-400", "bg-violet-400", "bg-rose-400"];

export default function HeroSection({
  isSimulating,
  selectedAlgorithm,
  heroQueues,
  workloadCount,
  onRunSimulation,
  onConfigureQueues
}) {
  return (
    <>
      <nav className="fixed top-0 left-0 right-0 z-50 border-b border-white/10 bg-slate-950/45 backdrop-blur-2xl shadow-[0_10px_40px_rgba(2,6,23,0.25)]">
        <div className="max-w-7xl mx-auto px-6 h-16 flex items-center justify-between">
          <div className="flex items-center gap-2 text-white font-medium tracking-wide">
            <Cpu className="brand-chip w-5 h-5 text-cyan-400" />
            <span>
              MLFQ<span className="text-cyan-400/80">Viz</span>
            </span>
          </div>
          <div className="hidden md:flex items-center gap-6 text-sm font-medium text-slate-400">
            <a href="#dashboard" className="hover:text-white transition-colors">
              Simulator
            </a>
            <a href="#graphs" className="hover:text-white transition-colors">
              Analytics
            </a>
            <a href="#footer" className="hover:text-white transition-colors">
              Team
            </a>
          </div>
        </div>
      </nav>

      <main className="relative z-10 pt-32 pb-20 px-6 max-w-7xl mx-auto flex flex-col items-center justify-center min-h-screen">
        <div className="inline-flex items-center gap-2 px-3 py-1.5 rounded-full bg-cyan-500/12 border border-cyan-400/30 text-cyan-200 text-xs font-medium mb-8 backdrop-blur-xl shadow-[0_8px_24px_rgba(6,182,212,0.12)]">
          <span className="relative flex h-2 w-2">
            <span
              className={`animate-ping absolute inline-flex h-full w-full rounded-full bg-cyan-400 opacity-75 ${isSimulating ? "animate-pulse" : ""}`}
            />
            <span className="relative inline-flex rounded-full h-2 w-2 bg-cyan-500" />
          </span>
          {isSimulating ? "Simulation Active" : "Engine Ready"}
        </div>

        <InteractiveHeading />

        <p className="max-w-2xl text-center text-lg md:text-xl text-slate-400 mb-10 leading-relaxed font-light">
          An interactive, high-performance environment to analyze, simulate, and optimize complex CPU scheduling algorithms in real-time.
        </p>

        <div className="flex flex-col sm:flex-row gap-4 mb-24 w-full sm:w-auto">
          <button
            onClick={onRunSimulation}
            className={`group relative flex items-center justify-center gap-2 px-8 py-4 rounded-full font-medium text-white shadow-xl transition-all duration-300 overflow-hidden
              ${
                isSimulating
                  ? "bg-cyan-500/20 border border-cyan-400/55 shadow-cyan-500/20"
                  : "bg-slate-900/45 border border-white/15 hover:bg-slate-800/55 hover:border-white/25 hover:shadow-cyan-500/10"
              } backdrop-blur-md`}
          >
            <div className="absolute inset-0 bg-gradient-to-r from-cyan-500/0 via-cyan-500/10 to-blue-500/0 opacity-0 group-hover:opacity-100 transition-opacity duration-500" />

            {isSimulating ? (
              <Zap className="w-5 h-5 text-cyan-400 animate-pulse" />
            ) : (
              <Play className="w-5 h-5 text-cyan-400 group-hover:scale-110 transition-transform" />
            )}
            <span className="relative">{isSimulating ? "Running Simulation..." : "Run Simulation"}</span>
          </button>

          <button
            onClick={onConfigureQueues}
            className="queue-config-button flex items-center justify-center gap-2 px-8 py-4 rounded-full font-medium text-slate-200 bg-slate-900/45 border border-white/10 hover:bg-slate-800/55 hover:border-white/20 transition-all backdrop-blur-xl shadow-[0_10px_30px_rgba(2,6,23,0.2)]"
          >
            <Settings className="settings-gear w-5 h-5" />
            Configure Queues
          </button>
        </div>

        <div className="w-full max-w-5xl bg-slate-900/58 border border-white/14 rounded-2xl p-6 md:p-8 backdrop-blur-2xl shadow-[0_30px_120px_rgba(2,6,23,0.45)] relative">
          <div className="flex items-center justify-between mb-8 border-b border-white/5 pb-6">
            <div className="flex gap-2">
              <button type="button" aria-label="Close monitor" className="window-dot window-dot-red w-3 h-3 rounded-full bg-red-500/70" />
              <button type="button" aria-label="Minimize monitor" className="window-dot window-dot-amber w-3 h-3 rounded-full bg-yellow-500/70" />
              <button type="button" aria-label="Activate monitor" className="window-dot window-dot-green w-3 h-3 rounded-full bg-green-500/70" />
            </div>
            <div className={`monitor-link ${isSimulating ? "monitor-link-active" : ""} flex items-center gap-2 text-xs font-medium text-slate-500`}>
              <Server className="monitor-icon w-4 h-4" />
              <span>System Monitor</span>
            </div>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-2 xl:grid-cols-4 gap-6">
            {heroQueues.map((queue, index) => (
              <div key={queue.title} className="bg-slate-800/42 border border-white/10 rounded-xl p-5 relative overflow-hidden backdrop-blur-md">
                <div className="absolute top-0 right-0 w-32 h-32 bg-cyan-500/10 blur-3xl -mr-10 -mt-10 rounded-full" />
                <div className="flex justify-between items-center mb-4 gap-3">
                  <h3 className="text-white font-medium">{queue.title}</h3>
                  <span className="text-xs text-cyan-300 bg-cyan-500/10 px-2 py-1 rounded whitespace-nowrap">{queue.rule}</span>
                </div>
                <div className="space-y-3">
                  {queue.items.length ? (
                    queue.items.slice(0, 3).map((process) => (
                      <div
                        key={`${queue.title}-${process.pid}`}
                        className={`min-h-12 bg-slate-800/80 rounded-lg border border-slate-700/50 flex items-center px-4 py-3 transition-all duration-700 ${
                          isSimulating ? "translate-x-full opacity-0" : "translate-x-0 opacity-100"
                        }`}
                      >
                        <div className={`w-3 h-3 rounded-full ${QUEUE_ACCENTS[index]} mr-3 shrink-0`} />
                        <span className="text-sm text-slate-300">
                          P{process.pid} (Burst: {process.burstTime})
                        </span>
                      </div>
                    ))
                  ) : (
                    <div className="h-12 border border-dashed border-slate-700 rounded-lg flex items-center justify-center text-slate-600 text-sm">
                      Empty
                    </div>
                  )}
                </div>
              </div>
            ))}
          </div>

          <div className="mt-8 pt-8 border-t border-white/5 flex flex-col items-center">
            <div
              className={`cpu-chip ${isSimulating ? "cpu-chip-active" : ""} group relative overflow-hidden w-20 h-20 rounded-2xl flex items-center justify-center transition-all duration-500 hover:scale-[1.03] cursor-default ${
                isSimulating
                  ? "bg-cyan-500/20 border-cyan-500/50 shadow-[0_0_30px_rgba(6,182,212,0.3)]"
                  : "bg-slate-800/50 border-white/10 hover:border-cyan-400/40 hover:shadow-[0_0_30px_rgba(56,189,248,0.18)]"
              } border-2`}
              style={!isSimulating ? { animation: "pulseCurrent 2.2s ease-in-out infinite paused" } : undefined}
            >
              <Cpu
                className={`cpu-wire-icon relative z-10 w-8 h-8 transition-all duration-300 ${
                  isSimulating
                    ? "text-cyan-400 animate-pulse"
                    : "text-slate-400 group-hover:text-cyan-300 group-hover:drop-shadow-[0_0_10px_rgba(56,189,248,0.55)]"
                }`}
              />
            </div>
            <p className="text-xs font-medium text-slate-500 mt-4 tracking-widest uppercase">
              {selectedAlgorithm === "hybrid"
                ? "Hybrid MLFQ"
                : selectedAlgorithm === "rl"
                  ? "AI RL Scheduler"
                  : selectedAlgorithm === "compare-all"
                    ? "AI Compare All"
                    : selectedAlgorithm === "compare"
                      ? "Classic Snapshot"
                      : "Classic MLFQ"} · {workloadCount || 0} Processes
            </p>
          </div>
        </div>
      </main>
    </>
  );
}
