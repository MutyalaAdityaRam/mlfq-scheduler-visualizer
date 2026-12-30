import React, { useMemo, useState } from "react";

const QUEUE_STYLES = {
  1: "from-emerald-400 to-teal-500",
  2: "from-amber-300 to-yellow-500",
  3: "from-blue-400 to-indigo-500",
  4: "from-rose-400 to-red-500"
};

const QUEUE_DOTS = {
  1: "bg-emerald-400",
  2: "bg-amber-400",
  3: "bg-blue-400",
  4: "bg-rose-400"
};

export default function GanttChart({ title, entries }) {
  const [hovered, setHovered] = useState(null);
  const totalTime = useMemo(() => (entries?.length ? entries[entries.length - 1].endTime : 0), [entries]);

  if (!entries?.length) {
    return (
      <div className="section-card">
        <div className="text-sm text-slate-400">{title}: No Gantt data available.</div>
      </div>
    );
  }

  return (
    <div className="section-card">
      <div className="flex flex-col gap-4">
        <div className="flex flex-col gap-4 lg:flex-row lg:items-center lg:justify-between">
          <div>
            <p className="metric-label">Execution Timeline</p>
            <h3 className="mt-2 text-2xl font-semibold text-white">{title}</h3>
          </div>
          <div className="flex flex-wrap items-center gap-3 text-sm text-slate-300">
            {[1, 2, 3, 4].map((queue) => (
              <span key={queue} className="inline-flex items-center gap-2">
                <i className={`h-2.5 w-2.5 rounded-full ${QUEUE_DOTS[queue]}`} />
                Q{queue}
              </span>
            ))}
          </div>
        </div>

        <div className="rounded-2xl border border-white/10 bg-slate-950/80 p-4 md:p-5 shadow-[0_18px_60px_rgba(2,6,23,0.35)] overflow-y-hidden">
          <div className="overflow-x-auto overflow-y-hidden">
            <div className="relative min-w-max flex min-h-[112px] gap-3 items-stretch">
              {entries.map((entry, index) => {
                const duration = entry.endTime - entry.startTime;
                const width = Math.max(duration * 44, 120);
                return (
                  <div
                    key={`${entry.pid}-${entry.startTime}-${entry.endTime}-${index}`}
                    className={`relative flex-shrink-0 rounded-2xl border border-white/20 bg-gradient-to-r ${QUEUE_STYLES[entry.queue] || QUEUE_STYLES[4]} px-4 py-3 text-slate-950 shadow-[0_12px_30px_rgba(15,23,42,0.2)]`}
                    style={{
                      width: `${width}px`,
                      transformOrigin: "left",
                      animation: "grow 0.6s ease forwards",
                      animationDelay: `${index * 0.1}s`,
                      animationFillMode: "forwards",
                      opacity: 0
                    }}
                    onMouseEnter={() => setHovered(index)}
                    onMouseLeave={() => setHovered(null)}
                  >
                    <div className="text-sm font-semibold">P{entry.pid}</div>
                    <div className="mt-1 text-xs font-medium opacity-80">Queue Q{entry.queue}</div>
                    <div className="mt-2 text-xs opacity-80">
                      {entry.startTime} - {entry.endTime}
                    </div>

                    {hovered === index ? (
                      <div className="absolute left-1/2 top-full z-20 mt-3 w-40 -translate-x-1/2 rounded-xl border border-white/10 bg-slate-950/95 px-3 py-2 text-left text-xs text-slate-100 shadow-2xl">
                        <div className="font-semibold">P{entry.pid}</div>
                        <div className="mt-1">Queue: Q{entry.queue}</div>
                        <div>
                          Time: {entry.startTime}-{entry.endTime}
                        </div>
                      </div>
                    ) : null}
                  </div>
                );
              })}
            </div>
          </div>

          <div className="mt-4 flex items-center justify-between text-xs uppercase tracking-[0.25em] text-slate-400">
            <span>0</span>
            <span>Total Time {totalTime}</span>
          </div>
        </div>
      </div>
    </div>
  );
}
