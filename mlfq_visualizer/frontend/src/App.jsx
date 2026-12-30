import React, { useMemo, useState } from "react";
import {
  Bar,
  BarChart,
  CartesianGrid,
  Legend,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis
} from "recharts";
import { BarChart3, GitBranch, LoaderCircle, Mail, Shuffle, Table2 } from "lucide-react";
import AnimatedBackground from "./components/AnimatedBackground";
import GanttChart from "./components/GanttChart";
import HeroSection from "./components/HeroSection";

const INITIAL_RANDOM = {
  count: 4,
  maxArrival: 6,
  maxBurst: 10,
  maxPriority: 5
};

const METRIC_KEYS = [
  { label: "Avg WT", key: "avgWaitingTime", higherIsBetter: false, formatter: formatNumber },
  { label: "Avg TAT", key: "avgTurnaroundTime", higherIsBetter: false, formatter: formatNumber },
  { label: "Avg RT", key: "avgResponseTime", higherIsBetter: false, formatter: formatNumber },
  { label: "CPU Utilization", key: "cpuUtilization", higherIsBetter: true, formatter: (value) => `${formatNumber(value)}%` }
];

const COMPARISON_ROWS = ["Avg WT", "Avg TAT", "Avg RT", "Decisions", "Context Switches", "Comparisons", "CPU Utilization"];

export default function App() {
  const [heroPulse, setHeroPulse] = useState(false);
  const [viewMode, setViewMode] = useState("basic");
  const [topMode, setTopMode] = useState("classic");
  const [aiMode, setAiMode] = useState("rl");
  const [rlPolicyMode, setRlPolicyMode] = useState("trained");
  const [processes, setProcesses] = useState([]);
  const [manualDraft, setManualDraft] = useState([]);
  const [manualIndex, setManualIndex] = useState(0);
  const [processCount, setProcessCount] = useState(4);
  const [randomConfig, setRandomConfig] = useState(INITIAL_RANDOM);
  const [modalStep, setModalStep] = useState(null);
  const [pendingMode, setPendingMode] = useState("compare");
  const [selectedAlgorithm, setSelectedAlgorithm] = useState("classic");
  const [results, setResults] = useState(null);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState("");

  const runScheduler = async (mode, processList = processes) => {
    try {
      if (!processList.length) {
        setPendingMode(mode);
        setProcessCount((value) => Math.max(Number(value) || 4, 1));
        setModalStep("count");
        return;
      }

      setLoading(true);
      setError("");
      setSelectedAlgorithm(mode);

      const requiresPolicyMode = mode === "rl" || mode === "compare-all";
      const endpoint = requiresPolicyMode ? `/run/${mode}?policyMode=${rlPolicyMode}` : `/run/${mode}`;

      const response = await fetch(endpoint, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(processList)
      });
      const payload = await response.json();

      if (!response.ok) {
        throw new Error(payload.error || "Simulation failed.");
      }

      setResults({ mode, payload });
      setSelectedAlgorithm(mode);
      setTimeout(() => {
        document.getElementById("dashboard")?.scrollIntoView({ behavior: "smooth", block: "start" });
      }, 150);
    } catch (simulationError) {
      setError(simulationError.message);
      setResults(null);
    } finally {
      setLoading(false);
    }
  };

  const activeRunMode = topMode === "ai" ? aiMode : topMode;

  const triggerRunForMode = (mode) => {
    setSelectedAlgorithm(mode);
    runScheduler(mode);
  };

  const beginSetup = (mode = "compare") => {
    setPendingMode(mode);
    setProcessCount(processes.length || Number(processCount) || 4);
    setModalStep("count");
  };

  const triggerHeroPulse = () => {
    setHeroPulse(true);
    window.clearTimeout(window.__mlfqHeroPulseTimer);
    window.__mlfqHeroPulseTimer = window.setTimeout(() => {
      setHeroPulse(false);
    }, 2500);
  };

  const handleCountContinue = () => {
    try {
      const count = parsePositiveInteger(processCount, "Enter a valid number of processes.");
      setError("");
      setProcessCount(count);
      setModalStep("mode");
    } catch (countError) {
      setError(countError.message);
    }
  };

  const startManualFlow = () => {
    try {
      const count = parsePositiveInteger(processCount, "Enter a valid number of processes.");
      const draft = Array.from({ length: count }, (_, index) => {
        const existing = processes[index];
        return {
          pid: index + 1,
          arrivalTime: existing?.arrivalTime ?? 0,
          burstTime: existing?.burstTime ?? 1,
          priority: existing?.priority ?? 1
        };
      });
      setError("");
      setManualDraft(draft);
      setManualIndex(0);
      setModalStep("manual");
    } catch (manualStartError) {
      setError(manualStartError.message);
    }
  };

  const saveManualField = (field, value) => {
    setManualDraft((current) =>
      current.map((process, index) =>
        index === manualIndex
          ? {
            ...process,
            [field]: value
          }
          : process
      )
    );
  };

  const proceedManual = async () => {
    try {
      const current = manualDraft[manualIndex];
      const validated = {
        pid: manualIndex + 1,
        arrivalTime: parseNonNegativeInteger(current.arrivalTime, "Arrival time must be zero or more."),
        burstTime: parsePositiveInteger(current.burstTime, "Burst time must be greater than zero."),
        priority: parsePositiveInteger(current.priority, "Priority must be greater than zero.")
      };

      const nextDraft = manualDraft.map((process, index) => (index === manualIndex ? validated : process));
      setManualDraft(nextDraft);

      if (manualIndex < nextDraft.length - 1) {
        setManualIndex((value) => value + 1);
        return;
      }

      const finalProcesses = nextDraft.map((process, index) => ({
        pid: index + 1,
        arrivalTime: Number(process.arrivalTime),
        burstTime: Number(process.burstTime),
        priority: Number(process.priority)
      }));

      setProcesses(finalProcesses);
      setModalStep(null);
      await runScheduler(pendingMode, finalProcesses);
    } catch (manualError) {
      setError(manualError.message);
    }
  };

  const handleRandomGenerate = async () => {
    try {
      const total = parsePositiveInteger(randomConfig.count, "Enter a valid random process count.");
      const maxArrival = parseNonNegativeInteger(randomConfig.maxArrival, "Enter a valid max arrival time.");
      const maxBurst = parsePositiveInteger(randomConfig.maxBurst, "Enter a valid max burst time.");
      const maxPriority = parsePositiveInteger(randomConfig.maxPriority, "Enter a valid max priority.");

      const generated = Array.from({ length: total }, (_, index) => ({
        pid: index + 1,
        arrivalTime: randomInt(0, maxArrival),
        burstTime: randomInt(1, maxBurst),
        priority: randomInt(1, maxPriority)
      }));

      setProcesses(generated);
      setProcessCount(total);
      setModalStep(null);
      await runScheduler(pendingMode, generated);
    } catch (randomError) {
      setError(randomError.message);
    }
  };

  const activeMetrics = useMemo(() => {
    if (!results) {
      return [];
    }

    if (results.mode === "compare") {
      return METRIC_KEYS.map((metric) => {
        const classic = Number(results.payload.comparisonTable[metric.label]?.classic ?? 0);
        const hybrid = Number(results.payload.comparisonTable[metric.label]?.hybrid ?? 0);
        const isTie = classic === hybrid;
        const winner = metric.higherIsBetter
          ? classic > hybrid
            ? "Classic"
            : "Hybrid"
          : classic < hybrid
            ? "Classic"
            : "Hybrid";

        return {
          label: metric.label,
          value: `C ${metric.formatter(classic)} / H ${metric.formatter(hybrid)}`,
          subtext: isTie ? "Balanced" : `${winner} performs better`
        };
      });
    }

    if (results.mode === "compare-all") {
      return METRIC_KEYS.map((metric) => {
        const classic = Number(results.payload.comparisonTable[metric.label]?.classic ?? 0);
        const hybrid = Number(results.payload.comparisonTable[metric.label]?.hybrid ?? 0);
        const rl = Number(results.payload.comparisonTable[metric.label]?.rl ?? 0);
        const values = [
          { name: "Classic", value: classic },
          { name: "Hybrid", value: hybrid },
          { name: "RL", value: rl }
        ];
        const sorted = [...values].sort((a, b) => (metric.higherIsBetter ? b.value - a.value : a.value - b.value));
        const best = sorted[0];
        const tie = sorted.length > 1 && sorted[0].value === sorted[1].value;

        return {
          label: metric.label,
          value: `C ${metric.formatter(classic)} / H ${metric.formatter(hybrid)} / RL ${metric.formatter(rl)}`,
          subtext: tie ? "Balanced" : `${best.name} performs better`
        };
      });
    }

    return METRIC_KEYS.map((metric) => ({
      label: metric.label,
      value: metric.formatter(results.payload.metrics[metric.key]),
      subtext: results.payload.scheduler
    }));
  }, [results]);

  const chartData = useMemo(() => {
    if (!results) {
      return [];
    }

    if (results.mode === "compare") {
      return [
        {
          name: "Waiting Time",
          Classic: Number(results.payload.comparisonTable["Avg WT"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["Avg WT"]?.hybrid ?? 0)
        },
        {
          name: "Turnaround Time",
          Classic: Number(results.payload.comparisonTable["Avg TAT"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["Avg TAT"]?.hybrid ?? 0)
        },
        {
          name: "CPU Utilization",
          Classic: Number(results.payload.comparisonTable["CPU Utilization"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["CPU Utilization"]?.hybrid ?? 0)
        }
      ];
    }

    if (results.mode === "compare-all") {
      return [
        {
          name: "Waiting Time",
          Classic: Number(results.payload.comparisonTable["Avg WT"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["Avg WT"]?.hybrid ?? 0),
          RL: Number(results.payload.comparisonTable["Avg WT"]?.rl ?? 0)
        },
        {
          name: "Turnaround Time",
          Classic: Number(results.payload.comparisonTable["Avg TAT"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["Avg TAT"]?.hybrid ?? 0),
          RL: Number(results.payload.comparisonTable["Avg TAT"]?.rl ?? 0)
        },
        {
          name: "CPU Utilization",
          Classic: Number(results.payload.comparisonTable["CPU Utilization"]?.classic ?? 0),
          Hybrid: Number(results.payload.comparisonTable["CPU Utilization"]?.hybrid ?? 0),
          RL: Number(results.payload.comparisonTable["CPU Utilization"]?.rl ?? 0)
        }
      ];
    }

    const metrics = results.payload.metrics;
    return [
      { name: "Waiting Time", Value: Number(metrics.avgWaitingTime ?? 0) },
      { name: "Turnaround Time", Value: Number(metrics.avgTurnaroundTime ?? 0) },
      { name: "CPU Utilization", Value: Number(metrics.cpuUtilization ?? 0) }
    ];
  }, [results]);

  const schedulerRuns = useMemo(() => {
    if (!results) {
      return [];
    }

    if (results.mode === "compare") {
      return [
        { key: "classic", title: results.payload.classic.scheduler, data: results.payload.classic },
        { key: "hybrid", title: results.payload.hybrid.scheduler, data: results.payload.hybrid }
      ];
    }

    if (results.mode === "compare-all") {
      return [
        { key: "classic", title: results.payload.classic.scheduler, data: results.payload.classic },
        { key: "hybrid", title: results.payload.hybrid.scheduler, data: results.payload.hybrid },
        { key: "rl", title: results.payload.rl.scheduler, data: results.payload.rl }
      ];
    }

    return [{ key: results.mode, title: results.payload.scheduler, data: results.payload }];
  }, [results]);

  const generatedWorkload = useMemo(() => {
    if (results?.payload?.generatedWorkload) {
      return results.payload.generatedWorkload;
    }
    if ((results?.mode === "compare" || results?.mode === "compare-all") && results.payload?.classic?.generatedWorkload) {
      return results.payload.classic.generatedWorkload;
    }
    return processes;
  }, [processes, results]);

  const heroQueues = useMemo(() => buildHeroQueues(processes, results, selectedAlgorithm), [processes, results, selectedAlgorithm]);

  return (
    <div className="relative isolate min-h-screen overflow-x-hidden bg-[#020617] text-slate-200 font-sans selection:bg-cyan-500/30">
      <AnimatedBackground isSimulating={loading} />

      <div className="relative z-10">
        <HeroSection
          isSimulating={loading || heroPulse}
          selectedAlgorithm={selectedAlgorithm}
          heroQueues={heroQueues}
          workloadCount={processes.length}
          onRunSimulation={() => {
            triggerHeroPulse();
            beginSetup(activeRunMode);
          }}
          onConfigureQueues={() => {
            triggerHeroPulse();
            beginSetup(activeRunMode);
          }}
        />

        <section id="dashboard" className="relative z-10 max-w-7xl mx-auto px-6 pb-10">
          <div className="section-card animate-fade-up">
            <div className="flex flex-col gap-6 lg:flex-row lg:items-end lg:justify-between">
              <div className="max-w-2xl">
                <p className="metric-label">Simulation Workspace</p>
                <h2 className="mt-3 text-3xl font-semibold text-white">Run the MLFQ schedulers on your current workload</h2>
                <p className="mt-3 text-slate-400">
                  Use the control layer below to configure processes, execute Classic, Hybrid, or RL MLFQ, and compare strategies side by side.
                </p>
              </div>
              <div className="flex flex-wrap gap-3">
                <button
                  className={`action-pill ${topMode === "classic" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setTopMode("classic");
                    triggerRunForMode("classic");
                  }}
                >
                  Classic
                </button>
                <button
                  className={`action-pill ${topMode === "hybrid" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setTopMode("hybrid");
                    triggerRunForMode("hybrid");
                  }}
                >
                  Hybrid
                </button>
                <button
                  className={`action-pill ${topMode === "compare" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setTopMode("compare");
                    triggerRunForMode("compare");
                  }}
                >
                  Compare
                </button>
                <button
                  className={`action-pill ${topMode === "ai" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setTopMode("ai");
                    triggerRunForMode(aiMode);
                  }}
                >
                  AI Mode
                </button>
                <button className="action-pill" onClick={() => beginSetup(activeRunMode)}>
                  <Shuffle className="mr-2 h-4 w-4" />
                  Edit Workload
                </button>
              </div>
            </div>

            {topMode === "ai" ? (
              <div className="mt-5 flex flex-wrap items-center gap-3 rounded-2xl border border-cyan-400/20 bg-cyan-500/5 px-4 py-3">
                <span className="metric-label text-cyan-200">AI-Powered Scheduler</span>
                <button
                  className={`action-pill ${aiMode === "rl" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setAiMode("rl");
                    triggerRunForMode("rl");
                  }}
                >
                  RL Scheduler
                </button>
                <button
                  className={`action-pill ${aiMode === "compare-all" ? "action-pill-active" : ""}`}
                  onClick={() => {
                    setAiMode("compare-all");
                    triggerRunForMode("compare-all");
                  }}
                >
                  Compare All
                </button>
                <button
                  className={`action-pill ${rlPolicyMode === "trained" ? "action-pill-active" : ""}`}
                  onClick={() => setRlPolicyMode("trained")}
                >
                  Trained RL
                </button>
                <button
                  className={`action-pill ${rlPolicyMode === "random" ? "action-pill-active" : ""}`}
                  onClick={() => setRlPolicyMode("random")}
                >
                  Random Policy
                </button>
              </div>
            ) : null}

            <div className="mt-8 flex flex-wrap items-center gap-3 rounded-2xl border border-white/10 bg-slate-950/40 px-4 py-3 text-sm text-slate-300">
              {loading ? <LoaderCircle className="h-4 w-4 animate-spin text-cyan-300" /> : <GitBranch className="h-4 w-4 text-cyan-300" />}
              <span>
                {loading
                  ? `Running ${selectedAlgorithm} scheduler...`
                  : processes.length
                    ? `Current workload: ${processes.length} processes ready`
                    : "No workload configured yet"}
              </span>
            </div>

            <div className="mt-6 flex flex-wrap items-center gap-3">
              <button className={`action-pill ${viewMode === "basic" ? "action-pill-active" : ""}`} onClick={() => setViewMode("basic")}>
                Basic View
              </button>
              <button className={`action-pill ${viewMode === "detailed" ? "action-pill-active" : ""}`} onClick={() => setViewMode("detailed")}>
                Detailed View
              </button>
            </div>

            {error ? (
              <div className="mt-6 rounded-2xl border border-rose-400/20 bg-rose-500/10 px-4 py-3 text-sm text-rose-200">{error}</div>
            ) : null}
          </div>
        </section>

        <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          <div className="section-card">
            <div className="flex items-center gap-3">
              <Table2 className="h-5 w-5 text-cyan-300" />
              <div>
                <p className="metric-label">Generated Workload</p>
                <h3 className="mt-2 text-2xl font-semibold text-white">Input processes</h3>
              </div>
            </div>
            <div className="mt-6">
              <WorkloadTable processes={generatedWorkload} />
            </div>
          </div>
        </section>

        <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          <div className="grid grid-cols-1 gap-5 md:grid-cols-2 xl:grid-cols-4">
            {activeMetrics.length ? (
              activeMetrics.map((metric) => (
                <article key={metric.label} className="metric-tile">
                  <p className="metric-label">{metric.label}</p>
                  <div className="metric-value">{metric.value}</div>
                  <p className="mt-3 text-sm text-slate-400">{metric.subtext}</p>
                </article>
              ))
            ) : (
              <article className="section-card md:col-span-2 xl:col-span-4">
                <p className="text-slate-400">Run a workload to populate metrics, tables, graphs, and the Gantt chart.</p>
              </article>
            )}
          </div>
        </section>

        <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          <div className="section-card">
            <div className="flex items-center gap-3">
              <BarChart3 className="h-5 w-5 text-cyan-300" />
              <div>
                <p className="metric-label">Scheduler Analysis</p>
                <h3 className="mt-2 text-2xl font-semibold text-white">Overhead and execution analysis</h3>
              </div>
            </div>
            <div className={`mt-6 grid grid-cols-1 gap-6 ${schedulerRuns.length > 1 ? "xl:grid-cols-2" : ""}`}>
              {schedulerRuns.length ? (
                schedulerRuns.map((run) => <SchedulerAnalysisPanel key={run.key} title={run.title} metrics={run.data.metrics} />)
              ) : (
                <div className="text-sm text-slate-400">Run a scheduler to inspect decisions, context switches, and queue behavior.</div>
              )}
            </div>
          </div>
        </section>

        <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          <div className="grid grid-cols-1 gap-6 xl:grid-cols-[minmax(0,1.4fr)_minmax(320px,1fr)]">
            <div className="section-card min-w-0">
              <div className="flex items-center gap-3">
                <Table2 className="h-5 w-5 text-cyan-300" />
                <div>
                  <p className="metric-label">Tables</p>
                  <h3 className="mt-2 text-2xl font-semibold text-white">Process Table</h3>
                </div>
              </div>
              <div className="mt-6">
                <ProcessTables results={results} />
              </div>
            </div>

            <div className="section-card min-w-0">
              <div className="flex items-center gap-3">
                <BarChart3 className="h-5 w-5 text-cyan-300" />
                <div>
                  <p className="metric-label">{results?.mode === "compare" ? "Comparison" : "Scheduler Summary"}</p>
                  <h3 className="mt-2 text-2xl font-semibold text-white">
                    {results?.mode === "compare" ? "Comparison Table" : results?.payload?.scheduler || "Scheduler Metrics"}
                  </h3>
                </div>
              </div>
              <div className="mt-6">
                <ComparisonTable results={results} />
              </div>
            </div>
          </div>
        </section>

        <section id="graphs" className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          <div className="section-card">
            <div className="flex items-center gap-3">
              <BarChart3 className="h-5 w-5 text-cyan-300" />
              <div>
                <p className="metric-label">Performance Graphs</p>
                <h3 className="mt-2 text-2xl font-semibold text-white">Waiting, turnaround, and CPU behavior</h3>
              </div>
            </div>
            <div className="mt-8 h-[360px]">
              <GraphPanel results={results} data={chartData} />
            </div>
          </div>
        </section>

        {viewMode === "detailed" ? (
          <>
            <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
              <div className="section-card">
                <div className="flex items-center gap-3">
                  <Table2 className="h-5 w-5 text-cyan-300" />
                  <div>
                    <p className="metric-label">Queue Usage Per Process</p>
                    <h3 className="mt-2 text-2xl font-semibold text-white">Per-queue execution counts</h3>
                  </div>
                </div>
                <div className={`mt-6 grid grid-cols-1 gap-6 ${schedulerRuns.length > 1 ? "xl:grid-cols-2" : ""}`}>
                  {schedulerRuns.length ? (
                    schedulerRuns.map((run) => <QueueUsageTable key={run.key} title={run.title} processes={run.data.processes} />)
                  ) : (
                    <div className="text-sm text-slate-400">Queue usage will appear after a run.</div>
                  )}
                </div>
              </div>
            </section>

            <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
              <div className="section-card">
                <div className="flex items-center gap-3">
                  <Table2 className="h-5 w-5 text-cyan-300" />
                  <div>
                    <p className="metric-label">Time Spent in Each Queue</p>
                    <h3 className="mt-2 text-2xl font-semibold text-white">Per-process queue time</h3>
                  </div>
                </div>
                <div className={`mt-6 grid grid-cols-1 gap-6 ${schedulerRuns.length > 1 ? "xl:grid-cols-2" : ""}`}>
                  {schedulerRuns.length ? (
                    schedulerRuns.map((run) => <QueueTimeTable key={run.key} title={run.title} processes={run.data.processes} />)
                  ) : (
                    <div className="text-sm text-slate-400">Queue timing will appear after a run.</div>
                  )}
                </div>
              </div>
            </section>

            <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
              <div className="section-card">
                <div className="flex items-center gap-3">
                  <BarChart3 className="h-5 w-5 text-cyan-300" />
                  <div>
                    <p className="metric-label">CPU Time Distribution</p>
                    <h3 className="mt-2 text-2xl font-semibold text-white">Queue-level CPU usage</h3>
                  </div>
                </div>
                <div className={`mt-6 grid grid-cols-1 gap-6 ${schedulerRuns.length > 1 ? "xl:grid-cols-2" : ""}`}>
                  {schedulerRuns.length ? (
                    schedulerRuns.map((run) => <CpuDistributionPanel key={run.key} title={run.title} metrics={run.data.metrics} />)
                  ) : (
                    <div className="text-sm text-slate-400">CPU queue distribution appears after a run.</div>
                  )}
                </div>
              </div>
            </section>
          </>
        ) : null}

        <section className="relative z-10 max-w-7xl mx-auto px-6 py-6">
          {results ? (
            results.mode === "compare" ? (
              <div className="grid grid-cols-1 gap-6 xl:grid-cols-2">
                <GanttChart title={results.payload.classic.scheduler} entries={results.payload.classic.ganttChart} />
                <GanttChart title={results.payload.hybrid.scheduler} entries={results.payload.hybrid.ganttChart} />
              </div>
            ) : results.mode === "compare-all" ? (
              <div className="grid grid-cols-1 gap-6 xl:grid-cols-2">
                <GanttChart title={results.payload.classic.scheduler} entries={results.payload.classic.ganttChart} />
                <GanttChart title={results.payload.hybrid.scheduler} entries={results.payload.hybrid.ganttChart} />
                <GanttChart title={results.payload.rl.scheduler} entries={results.payload.rl.ganttChart} />
              </div>
            ) : (
              <GanttChart title={results.payload.scheduler} entries={results.payload.ganttChart} />
            )
          ) : (
            <div className="section-card">
              <p className="text-slate-400">The Gantt chart will appear here after the first simulation run.</p>
            </div>
          )}
        </section>

        <footer id="footer" className="relative z-10 max-w-7xl mx-auto px-6 py-12">
          <div className="section-card text-center">
            <p className="metric-label">Built By</p>
            <h3 className="mt-3 text-2xl font-semibold text-white">M ADITYA RAM • K NEHA LAKSHMI • P SAI MAHESH</h3>
            <div className="mt-6 flex flex-col items-center gap-3 text-slate-300">
              <div className="inline-flex items-center gap-2 flex-col sm:flex-row">
                <Mail className="h-4 w-4 text-cyan-300" />
                <div className="flex flex-col sm:flex-row gap-3 text-sm">
                  <span>adityaram.mutyala@gmail.com</span>
                  <span className="hidden sm:inline text-slate-500">•</span>
                  <span>nehalajio@gmail.com</span>
                  <span className="hidden sm:inline text-slate-500">•</span>
                  <span>saimaheshponugoti@gmail.com</span>
                </div>
              </div>
            </div>
          </div>
        </footer>
      </div>

      <ModalFrame isOpen={Boolean(modalStep)} onClose={() => setModalStep(null)}>
        {modalStep === "count" ? (
          <CountStep
            processCount={processCount}
            setProcessCount={setProcessCount}
            onContinue={handleCountContinue}
            error={error}
          />
        ) : null}
        {modalStep === "mode" ? (
          <ModeStep
            onManual={startManualFlow}
            onRandom={() => {
              setRandomConfig((current) => ({ ...current, count: Number(processCount) || current.count }));
              setModalStep("random");
            }}
          />
        ) : null}
        {modalStep === "manual" ? (
          <ManualStep
            process={manualDraft[manualIndex]}
            processNumber={manualIndex + 1}
            total={manualDraft.length}
            onChange={saveManualField}
            onPrevious={manualIndex > 0 ? () => setManualIndex((value) => value - 1) : null}
            onNext={proceedManual}
          />
        ) : null}
        {modalStep === "random" ? (
          <RandomStep config={randomConfig} setConfig={setRandomConfig} onGenerate={handleRandomGenerate} />
        ) : null}
      </ModalFrame>
    </div>
  );
}

function ProcessTables({ results }) {
  if (!results) {
    return <div className="text-sm text-slate-400">No process data yet.</div>;
  }

  if (results.mode === "compare") {
    return (
      <div className="grid grid-cols-1 gap-5 2xl:grid-cols-2">
        <ProcessTable title={results.payload.classic.scheduler} processes={results.payload.classic.processes} />
        <ProcessTable title={results.payload.hybrid.scheduler} processes={results.payload.hybrid.processes} />
      </div>
    );
  }

  if (results.mode === "compare-all") {
    return (
      <div className="grid grid-cols-1 gap-5 xl:grid-cols-2 2xl:grid-cols-3">
        <ProcessTable title={results.payload.classic.scheduler} processes={results.payload.classic.processes} />
        <ProcessTable title={results.payload.hybrid.scheduler} processes={results.payload.hybrid.processes} />
        <ProcessTable title={results.payload.rl.scheduler} processes={results.payload.rl.processes} />
      </div>
    );
  }

  return <ProcessTable title={results.payload.scheduler} processes={results.payload.processes} />;
}

function ProcessTable({ title, processes }) {
  return (
    <div className="min-w-0 rounded-2xl border border-white/10 bg-white/[0.03] p-4">
      <p className="metric-label">{title}</p>
      <div className="table-shell mt-4 max-h-[320px] w-full max-w-full">
        <table className="min-w-[900px] w-full border-collapse text-sm text-slate-200">
          <thead className="sticky top-0 z-10 bg-slate-950/95">
            <tr className="text-left">
              {["PID", "Arrival", "Burst", "Priority", "Completion", "Waiting", "Turnaround", "Response", "Queue"].map((heading) => (
                <th key={heading} className="px-4 py-3 font-semibold tracking-[0.18em] uppercase text-slate-400 text-xs">
                  {heading}
                </th>
              ))}
            </tr>
          </thead>
          <tbody>
            {processes.map((process) => (
              <tr key={`${title}-${process.pid}`} className="border-t border-white/5">
                <td className="px-4 py-3">P{process.pid}</td>
                <td className="px-4 py-3">{process.arrivalTime}</td>
                <td className="px-4 py-3">{process.burstTime}</td>
                <td className="px-4 py-3">{process.priority}</td>
                <td className="px-4 py-3">{process.completionTime}</td>
                <td className="px-4 py-3">{process.waitingTime}</td>
                <td className="px-4 py-3">{process.turnaroundTime}</td>
                <td className="px-4 py-3">{process.responseTime}</td>
                <td className="px-4 py-3">Q{process.queueLevel || 1}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </div>
  );
}

function WorkloadTable({ processes }) {
  if (!processes.length) {
    return <div className="text-sm text-slate-400">Generate or enter a workload to populate this table.</div>;
  }

  return (
    <div className="table-shell max-h-[260px] w-full max-w-full">
      <table className="min-w-[420px] w-full border-collapse text-sm text-slate-200">
        <thead className="sticky top-0 z-10 bg-slate-950/95">
          <tr className="text-left">
            {["PID", "Arrival Time", "Burst Time"].map((heading) => (
              <th key={heading} className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">
                {heading}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {processes.map((process) => (
            <tr key={`workload-${process.pid}`} className="border-t border-white/5">
              <td className="px-4 py-3">P{process.pid}</td>
              <td className="px-4 py-3">{process.arrivalTime}</td>
              <td className="px-4 py-3">{process.burstTime}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function ComparisonTable({ results }) {
  if (!results) {
    return <div className="text-sm text-slate-400">Comparison data appears after a simulation run.</div>;
  }

  if (results.mode !== "compare" && results.mode !== "compare-all") {
    const rows = [
      ["Avg WT", formatNumber(results.payload.metrics.avgWaitingTime)],
      ["Avg TAT", formatNumber(results.payload.metrics.avgTurnaroundTime)],
      ["Avg RT", formatNumber(results.payload.metrics.avgResponseTime)],
      ["Decisions", formatNumber(results.payload.metrics.schedulerDecisions)],
      ["Context Switches", formatNumber(results.payload.metrics.contextSwitches)],
      ["Comparisons", formatNumber(results.payload.metrics.comparisons)],
      ["CPU Utilization", `${formatNumber(results.payload.metrics.cpuUtilization)}%`],
      ["Busy Time", formatNumber(results.payload.metrics.busyTime)],
      ["Total Time", formatNumber(results.payload.metrics.totalTime)],
      ["Queue Demotions", formatNumber(results.payload.metrics.queueDemotions)]
    ];

    return (
      <div className="table-shell max-h-[320px] w-full max-w-full">
        <table className="min-w-[420px] w-full border-collapse text-sm text-slate-200">
          <thead className="sticky top-0 z-10 bg-slate-950/95">
            <tr className="text-left">
              <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">Metric</th>
              <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">Value</th>
            </tr>
          </thead>
          <tbody>
            {rows.map(([metric, value]) => (
              <tr key={metric} className="border-t border-white/5">
                <td className="px-4 py-3">{metric}</td>
                <td className="px-4 py-3">{value}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    );
  }

  const rows = COMPARISON_ROWS.map((metric) => ({
    metric,
    classic: results.payload.comparisonTable[metric]?.classic,
    hybrid: results.payload.comparisonTable[metric]?.hybrid,
    rl: results.payload.comparisonTable[metric]?.rl
  }));

  return (
    <div className="table-shell max-h-[320px] w-full max-w-full">
      <table className="min-w-[520px] w-full border-collapse text-sm text-slate-200">
        <thead className="sticky top-0 z-10 bg-slate-950/95">
          <tr className="text-left">
            <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">Metric</th>
            <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">Classic</th>
            <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">Hybrid</th>
            {results.mode === "compare-all" ? (
              <th className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">RL</th>
            ) : null}
          </tr>
        </thead>
        <tbody>
          {rows.map((row) => (
            <tr key={row.metric} className="border-t border-white/5">
              <td className="px-4 py-3">{row.metric}</td>
              <td className="px-4 py-3">{formatNumber(row.classic)}</td>
              <td className="px-4 py-3">{typeof row.hybrid === "string" ? row.hybrid : formatNumber(row.hybrid)}</td>
              {results.mode === "compare-all" ? <td className="px-4 py-3">{formatNumber(row.rl)}</td> : null}
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function SchedulerAnalysisPanel({ title, metrics }) {
  const rows = [
    ["Total Scheduler Decisions", formatNumber(metrics?.schedulerDecisions)],
    ["Total Conditional Checks", formatNumber(metrics?.conditionalChecks)],
    ["Total Context Switches", formatNumber(metrics?.contextSwitches)],
    ["Total Queue Demotions", formatNumber(metrics?.queueDemotions)],
    ["Total Comparisons", formatNumber(metrics?.comparisons)],
    ["Busy Time", formatNumber(metrics?.busyTime)],
    ["Total Time", formatNumber(metrics?.totalTime)]
  ];

  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4">
      <p className="metric-label">{title}</p>
      <div className="mt-4 grid grid-cols-1 gap-4 sm:grid-cols-2">
        {rows.map(([label, value]) => (
          <div key={label} className="rounded-2xl border border-white/10 bg-slate-950/55 px-4 py-4">
            <div className="text-xs uppercase tracking-[0.18em] text-slate-400">{label}</div>
            <div className="mt-3 text-2xl font-semibold text-white">{value}</div>
          </div>
        ))}
      </div>
    </div>
  );
}

function QueueUsageTable({ title, processes }) {
  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4 min-w-0">
      <p className="metric-label">{title}</p>
      <div className="table-shell mt-4 max-h-[320px] w-full max-w-full">
        <table className="min-w-[620px] w-full border-collapse text-sm text-slate-200">
          <thead className="sticky top-0 z-10 bg-slate-950/95">
            <tr className="text-left">
              {["PID", "Q1", "Q2", "Q3", "Q4", "Total Runs"].map((heading) => (
                <th key={heading} className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">
                  {heading}
                </th>
              ))}
            </tr>
          </thead>
          <tbody>
            {processes.map((process) => {
              const usage = safeArray(process.queueUsageCount, 4);
              return (
                <tr key={`${title}-usage-${process.pid}`} className="border-t border-white/5">
                  <td className="px-4 py-3">P{process.pid}</td>
                  <td className="px-4 py-3">{usage[0]}</td>
                  <td className="px-4 py-3">{usage[1]}</td>
                  <td className="px-4 py-3">{usage[2]}</td>
                  <td className="px-4 py-3">{usage[3]}</td>
                  <td className="px-4 py-3">{process.totalExecutions ?? usage.reduce((sum, value) => sum + value, 0)}</td>
                </tr>
              );
            })}
          </tbody>
        </table>
      </div>
    </div>
  );
}

function QueueTimeTable({ title, processes }) {
  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4 min-w-0">
      <p className="metric-label">{title}</p>
      <div className="table-shell mt-4 max-h-[320px] w-full max-w-full">
        <table className="min-w-[700px] w-full border-collapse text-sm text-slate-200">
          <thead className="sticky top-0 z-10 bg-slate-950/95">
            <tr className="text-left">
              {["PID", "Q1 Time", "Q2 Time", "Q3 Time", "Q4 Time", "Total"].map((heading) => (
                <th key={heading} className="px-4 py-3 text-xs uppercase tracking-[0.18em] text-slate-400">
                  {heading}
                </th>
              ))}
            </tr>
          </thead>
          <tbody>
            {processes.map((process) => {
              const times = safeArray(process.queueTime, 4);
              const total = times.reduce((sum, value) => sum + value, 0);
              return (
                <tr key={`${title}-time-${process.pid}`} className="border-t border-white/5">
                  <td className="px-4 py-3">P{process.pid}</td>
                  <td className="px-4 py-3">{times[0]}</td>
                  <td className="px-4 py-3">{times[1]}</td>
                  <td className="px-4 py-3">{times[2]}</td>
                  <td className="px-4 py-3">{times[3]}</td>
                  <td className="px-4 py-3">{total}</td>
                </tr>
              );
            })}
          </tbody>
        </table>
      </div>
    </div>
  );
}

function CpuDistributionPanel({ title, metrics }) {
  const queueCpuTime = metrics?.queueCpuTime || {};
  const distribution = ["Q1", "Q2", "Q3", "Q4"].map((queue) => ({
    queue,
    value: Number(queueCpuTime[queue] ?? 0)
  }));
  const totalCpuTime = distribution.reduce((sum, item) => sum + item.value, 0);

  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4">
      <p className="metric-label">{title}</p>
      <div className="mt-4 grid grid-cols-2 gap-4 lg:grid-cols-5">
        {distribution.map((item) => (
          <div key={`${title}-${item.queue}`} className="rounded-2xl border border-white/10 bg-slate-950/55 px-4 py-4">
            <div className="text-xs uppercase tracking-[0.18em] text-slate-400">{item.queue} CPU Time</div>
            <div className="mt-3 text-2xl font-semibold text-white">{formatNumber(item.value)}</div>
          </div>
        ))}
        <div className="rounded-2xl border border-cyan-400/20 bg-cyan-500/10 px-4 py-4">
          <div className="text-xs uppercase tracking-[0.18em] text-cyan-200">Total CPU Time</div>
          <div className="mt-3 text-2xl font-semibold text-white">{formatNumber(totalCpuTime)}</div>
        </div>
      </div>
      <div className="mt-6 h-[280px]">
        <ResponsiveContainer width="100%" height="100%">
          <BarChart data={distribution} margin={{ top: 8, right: 16, left: 0, bottom: 8 }}>
            <CartesianGrid strokeDasharray="3 3" stroke="rgba(148, 163, 184, 0.15)" />
            <XAxis dataKey="queue" tick={{ fill: "#cbd5e1", fontSize: 12 }} axisLine={false} tickLine={false} />
            <YAxis tick={{ fill: "#94a3b8", fontSize: 12 }} axisLine={false} tickLine={false} />
            <Tooltip
              cursor={false}
              contentStyle={{
                background: "rgba(2, 6, 23, 0.96)",
                border: "1px solid rgba(255,255,255,0.12)",
                borderRadius: "16px",
                color: "#e2e8f0"
              }}
            />
            <Bar dataKey="value" fill="#38bdf8" radius={[10, 10, 0, 0]} animationDuration={700} />
          </BarChart>
        </ResponsiveContainer>
      </div>
    </div>
  );
}

function GraphPanel({ results, data }) {
  if (!results) {
    return <div className="flex h-full items-center justify-center text-slate-400">Charts will appear after running a scheduler.</div>;
  }

  return (
    <ResponsiveContainer width="100%" height="100%">
      <BarChart data={data} margin={{ top: 8, right: 16, left: 0, bottom: 8 }}>
        <CartesianGrid strokeDasharray="3 3" stroke="rgba(148, 163, 184, 0.15)" />
        <XAxis dataKey="name" tick={{ fill: "#cbd5e1", fontSize: 12 }} axisLine={false} tickLine={false} />
        <YAxis tick={{ fill: "#94a3b8", fontSize: 12 }} axisLine={false} tickLine={false} />
        <Tooltip
          cursor={false}
          contentStyle={{
            background: "rgba(2, 6, 23, 0.96)",
            border: "1px solid rgba(255,255,255,0.12)",
            borderRadius: "16px",
            color: "#e2e8f0"
          }}
        />
        <Legend wrapperStyle={{ color: "#cbd5e1" }} />
        {results.mode === "compare" || results.mode === "compare-all" ? (
          <>
            <Bar dataKey="Classic" fill="#22c55e" radius={[10, 10, 0, 0]} animationDuration={700} />
            <Bar dataKey="Hybrid" fill="#38bdf8" radius={[10, 10, 0, 0]} animationDuration={700} />
            {results.mode === "compare-all" ? <Bar dataKey="RL" fill="#f59e0b" radius={[10, 10, 0, 0]} animationDuration={700} /> : null}
          </>
        ) : (
          <Bar dataKey="Value" fill="#38bdf8" radius={[10, 10, 0, 0]} animationDuration={700} />
        )}
      </BarChart>
    </ResponsiveContainer>
  );
}

function ModalFrame({ isOpen, onClose, children }) {
  if (!isOpen) {
    return null;
  }

  return (
    <div className="fixed inset-0 z-[60] flex items-center justify-center bg-slate-950/70 px-4 backdrop-blur-md" onClick={onClose}>
      <div
        className="w-full max-w-xl rounded-3xl border border-white/10 bg-slate-900/75 p-6 shadow-2xl backdrop-blur-2xl animate-fade-up"
        onClick={(event) => event.stopPropagation()}
      >
        {children}
      </div>
    </div>
  );
}

function CountStep({ processCount, setProcessCount, onContinue, error }) {
  return (
    <div>
      <p className="metric-label">Step 1</p>
      <h3 className="mt-3 text-3xl font-semibold text-white">Enter Number of Processes</h3>
      <p className="mt-3 text-slate-400">Choose how many processes you want to simulate before selecting manual entry or random generation.</p>
      <label className="mt-6 block">
        <span className="mb-2 block text-sm font-medium text-slate-300">Process Count</span>
        <input
          type="number"
          min="1"
          value={processCount}
          onChange={(event) => setProcessCount(event.target.value)}
          className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/40"
        />
      </label>
      {error ? <div className="mt-4 rounded-2xl border border-rose-400/20 bg-rose-500/10 px-4 py-3 text-sm text-rose-200">{error}</div> : null}
      <div className="mt-6 flex justify-end">
        <button className="action-pill action-pill-active" onClick={onContinue}>
          Continue
        </button>
      </div>
    </div>
  );
}

function ModeStep({ onManual, onRandom }) {
  return (
    <div>
      <p className="metric-label">Step 2</p>
      <h3 className="mt-3 text-3xl font-semibold text-white">Choose an input style</h3>
      <p className="mt-3 text-slate-400">Enter process values one by one or let the app generate a workload automatically.</p>
      <div className="mt-6 grid grid-cols-1 gap-4 md:grid-cols-2">
        <button className="glass-card p-5 text-left transition-all duration-300 hover:-translate-y-1 hover:border-cyan-400/25" onClick={onManual}>
          <div className="metric-label">Manual Entry</div>
          <div className="mt-3 text-xl font-semibold text-white">Create processes yourself</div>
          <p className="mt-3 text-sm text-slate-400">Step through each process and control arrival, burst, and priority values directly.</p>
        </button>
        <button className="glass-card p-5 text-left transition-all duration-300 hover:-translate-y-1 hover:border-cyan-400/25" onClick={onRandom}>
          <div className="metric-label">Random Generate</div>
          <div className="mt-3 text-xl font-semibold text-white">Auto-build a workload</div>
          <p className="mt-3 text-sm text-slate-400">Set limits for arrival time, burst duration, and priority, then generate instantly.</p>
        </button>
      </div>
    </div>
  );
}

function ManualStep({ process, processNumber, total, onChange, onPrevious, onNext }) {
  if (!process) {
    return null;
  }

  const isLast = processNumber === total;

  return (
    <div>
      <p className="metric-label">Manual Entry</p>
      <h3 className="mt-3 text-3xl font-semibold text-white">
        Process {processNumber} of {total}
      </h3>
      <p className="mt-3 text-slate-400">Enter this process, then continue to the next one. The final step will start the selected simulation.</p>

      <div className="mt-6 space-y-4">
        <InputField label="Arrival Time" value={process.arrivalTime} min="0" onChange={(value) => onChange("arrivalTime", value)} />
        <InputField label="Burst Time" value={process.burstTime} min="1" onChange={(value) => onChange("burstTime", value)} />
        <InputField label="Priority" value={process.priority} min="1" onChange={(value) => onChange("priority", value)} />
      </div>

      <div className="mt-6 flex justify-between gap-3">
        <button className="action-pill" onClick={onPrevious} disabled={!onPrevious}>
          Previous
        </button>
        <button className="action-pill action-pill-active" onClick={onNext}>
          {isLast ? "Run Simulation" : "Next"}
        </button>
      </div>
    </div>
  );
}

function RandomStep({ config, setConfig, onGenerate }) {
  const updateField = (field, value) => {
    setConfig((current) => ({
      ...current,
      [field]: value
    }));
  };

  return (
    <div>
      <p className="metric-label">Random Workload</p>
      <h3 className="mt-3 text-3xl font-semibold text-white">Generate scheduling data</h3>
      <p className="mt-3 text-slate-400">Set upper bounds for a synthetic workload and the simulator will generate the processes automatically.</p>

      <div className="mt-6 space-y-4">
        <InputField label="Number of Processes" value={config.count} min="1" onChange={(value) => updateField("count", value)} />
        <InputField label="Max Arrival Time" value={config.maxArrival} min="0" onChange={(value) => updateField("maxArrival", value)} />
        <InputField label="Max Burst Time" value={config.maxBurst} min="1" onChange={(value) => updateField("maxBurst", value)} />
        <InputField label="Max Priority" value={config.maxPriority} min="1" onChange={(value) => updateField("maxPriority", value)} />
      </div>

      <div className="mt-6 flex justify-end">
        <button className="action-pill action-pill-active" onClick={onGenerate}>
          Generate and Run
        </button>
      </div>
    </div>
  );
}

function InputField({ label, value, min, onChange }) {
  return (
    <label className="block">
      <span className="mb-2 block text-sm font-medium text-slate-300">{label}</span>
      <input
        type="number"
        min={min}
        value={value}
        onChange={(event) => onChange(event.target.value)}
        className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/40"
      />
    </label>
  );
}

function parsePositiveInteger(value, message) {
  const parsed = Number(value);
  if (!Number.isFinite(parsed) || parsed <= 0) {
    throw new Error(message);
  }
  return Math.floor(parsed);
}

function parseNonNegativeInteger(value, message) {
  const parsed = Number(value);
  if (!Number.isFinite(parsed) || parsed < 0) {
    throw new Error(message);
  }
  return Math.floor(parsed);
}

function randomInt(min, max) {
  return Math.floor(Math.random() * (max - min + 1)) + min;
}

function formatNumber(value) {
  if (typeof value !== "number") {
    return value ?? "-";
  }
  return value.toFixed(2).replace(/\.00$/, "");
}

function safeArray(value, length) {
  const base = Array.isArray(value) ? value : [];
  return Array.from({ length }, (_, index) => Number(base[index] ?? 0));
}

function buildHeroQueues(processes, results, selectedAlgorithm) {
  const mode = selectedAlgorithm === "hybrid" ? "hybrid" : "classic";
  const labels =
    mode === "hybrid"
      ? [
        { title: "Queue 1", rule: "RR (Q=2)" },
        { title: "Queue 2", rule: "SRTF" },
        { title: "Queue 3", rule: "Priority" },
        { title: "Queue 4", rule: "FCFS" }
      ]
      : [
        { title: "Queue 1", rule: "RR (Q=2)" },
        { title: "Queue 2", rule: "RR (Q=4)" },
        { title: "Queue 3", rule: "RR (Q=8)" },
        { title: "Queue 4", rule: "FCFS" }
      ];

  let sourceProcesses = [];
  if (results?.mode === "compare") {
    const preferred = selectedAlgorithm === "hybrid" ? results.payload.hybrid : results.payload.classic;
    sourceProcesses = preferred?.processes ?? [];
  } else if (results?.mode === "compare-all") {
    const preferred =
      selectedAlgorithm === "hybrid"
        ? results.payload.hybrid
        : selectedAlgorithm === "rl" || selectedAlgorithm === "compare-all"
          ? results.payload.rl
          : results.payload.classic;
    sourceProcesses = preferred?.processes ?? [];
  } else if (results?.payload?.processes) {
    sourceProcesses = results.payload.processes;
  } else {
    sourceProcesses = processes;
  }

  const grouped = [[], [], [], []];

  if (results?.payload || results?.mode === "compare") {
    sourceProcesses.forEach((process) => {
      const level = Math.min(Math.max((process.queueLevel || 1) - 1, 0), 3);
      grouped[level].push({
        pid: process.pid,
        burstTime: process.burstTime,
        arrivalTime: process.arrivalTime,
        priority: process.priority
      });
    });
  } else {
    sourceProcesses.forEach((process, index) => {
      const level = Math.min(index, 3);
      grouped[level].push({
        pid: process.pid,
        burstTime: process.burstTime,
        arrivalTime: process.arrivalTime,
        priority: process.priority
      });
    });
  }

  return labels.map((queue, index) => ({
    ...queue,
    items: grouped[index]
  }));
}
