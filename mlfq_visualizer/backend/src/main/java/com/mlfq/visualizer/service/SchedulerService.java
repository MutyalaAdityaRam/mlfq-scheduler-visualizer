package com.mlfq.visualizer.service;

import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

import org.springframework.stereotype.Service;

import com.mlfq.visualizer.model.Process;
import com.mlfq.visualizer.scheduler.ClassicMLFQ;
import com.mlfq.visualizer.scheduler.HybridMLFQ;
import com.mlfq.visualizer.scheduler.RlMLFQ;
import com.mlfq.visualizer.scheduler.SchedulerResult;

@Service
public class SchedulerService {
    private final ClassicMLFQ classicMLFQ = new ClassicMLFQ();
    private final HybridMLFQ hybridMLFQ = new HybridMLFQ();
    private final RlMLFQ rlMLFQ = new RlMLFQ();

    public SchedulerResult runClassic(List<Process> processes) {
        return classicMLFQ.run(cloneProcesses(processes, false));
    }

    public SchedulerResult runHybrid(List<Process> processes) {
        return hybridMLFQ.run(cloneProcesses(processes, true));
    }

    public Map<String, Object> runComparison(List<Process> processes) {
        SchedulerResult classic = classicMLFQ.run(cloneProcesses(processes, false));
        SchedulerResult hybrid = hybridMLFQ.run(cloneProcesses(processes, true));

        Map<String, Object> result = new LinkedHashMap<>();
        result.put("classic", classic);
        result.put("hybrid", hybrid);
        result.put("comparisonTable", buildComparisonTable(classic, hybrid));
        return result;
    }

    public SchedulerResult runRl(List<Process> processes, boolean randomPolicy) {
        return rlMLFQ.run(cloneProcesses(processes, true), randomPolicy);
    }

    public Map<String, Object> runCompareAll(List<Process> processes, boolean randomPolicy) {
        SchedulerResult classic = classicMLFQ.run(cloneProcesses(processes, false));
        SchedulerResult hybrid = hybridMLFQ.run(cloneProcesses(processes, true));
        SchedulerResult rl = rlMLFQ.run(cloneProcesses(processes, true), randomPolicy);

        Map<String, Object> result = new LinkedHashMap<>();
        result.put("classic", classic);
        result.put("hybrid", hybrid);
        result.put("rl", rl);
        result.put("comparisonTable", buildComparisonTable(classic, hybrid, rl));
        return result;
    }

    private List<Process> cloneProcesses(List<Process> processes, boolean ensurePriority) {
        return processes.stream()
            .map(process -> {
                Process copy = process.copy();
                if (copy.getRemainingTime() <= 0) {
                    copy.setRemainingTime(copy.getBurstTime());
                }
                if (ensurePriority && copy.getPriority() <= 0) {
                    copy.setPriority(1);
                }
                return copy;
            })
            .collect(Collectors.toList());
    }

    private Map<String, Map<String, Number>> buildComparisonTable(SchedulerResult classic, SchedulerResult hybrid) {
        Map<String, Map<String, Number>> table = new LinkedHashMap<>();
        addRow(table, "Avg WT", classic.getAvgWaitingTime(), hybrid.getAvgWaitingTime());
        addRow(table, "Avg TAT", classic.getAvgTurnaroundTime(), hybrid.getAvgTurnaroundTime());
        addRow(table, "Avg RT", classic.getAvgResponseTime(), hybrid.getAvgResponseTime());
        addRow(table, "Decisions", classic.getSchedulerDecisions(), hybrid.getSchedulerDecisions());
        addRow(table, "Context Switches", classic.getContextSwitches(), hybrid.getContextSwitches());
        addRow(table, "Comparisons", classic.getComparisons(), hybrid.getComparisons());
        addRow(table, "CPU Utilization", classic.getCpuUtilization(), hybrid.getCpuUtilization());
        return table;
    }

    private Map<String, Map<String, Number>> buildComparisonTable(SchedulerResult classic, SchedulerResult hybrid, SchedulerResult rl) {
        Map<String, Map<String, Number>> table = new LinkedHashMap<>();
        addRow(table, "Avg WT", classic.getAvgWaitingTime(), hybrid.getAvgWaitingTime(), rl.getAvgWaitingTime());
        addRow(table, "Avg TAT", classic.getAvgTurnaroundTime(), hybrid.getAvgTurnaroundTime(), rl.getAvgTurnaroundTime());
        addRow(table, "Avg RT", classic.getAvgResponseTime(), hybrid.getAvgResponseTime(), rl.getAvgResponseTime());
        addRow(table, "Decisions", classic.getSchedulerDecisions(), hybrid.getSchedulerDecisions(), rl.getSchedulerDecisions());
        addRow(table, "Context Switches", classic.getContextSwitches(), hybrid.getContextSwitches(), rl.getContextSwitches());
        addRow(table, "Comparisons", classic.getComparisons(), hybrid.getComparisons(), rl.getComparisons());
        addRow(table, "CPU Utilization", classic.getCpuUtilization(), hybrid.getCpuUtilization(), rl.getCpuUtilization());
        return table;
    }

    private void addRow(Map<String, Map<String, Number>> table, String metric, Number classic, Number hybrid) {
        Map<String, Number> values = new LinkedHashMap<>();
        values.put("classic", classic);
        values.put("hybrid", hybrid);
        table.put(metric, values);
    }

    private void addRow(Map<String, Map<String, Number>> table, String metric, Number classic, Number hybrid, Number rl) {
        Map<String, Number> values = new LinkedHashMap<>();
        values.put("classic", classic);
        values.put("hybrid", hybrid);
        values.put("rl", rl);
        table.put(metric, values);
    }
}
