package com.mlfq.visualizer.controller;

import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

import org.springframework.http.HttpStatus;
import org.springframework.web.bind.annotation.CrossOrigin;
import org.springframework.web.bind.annotation.ExceptionHandler;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;
import org.springframework.web.server.ResponseStatusException;

import com.mlfq.visualizer.model.Process;
import com.mlfq.visualizer.scheduler.SchedulerResult;
import com.mlfq.visualizer.service.SchedulerService;

@RestController
@CrossOrigin(origins = "*")
@RequestMapping("/run")
public class SchedulerController {
    private final SchedulerService schedulerService;

    public SchedulerController(SchedulerService schedulerService) {
        this.schedulerService = schedulerService;
    }

    @PostMapping("/classic")
    public Map<String, Object> runClassic(@RequestBody List<Process> processes) {
        validateProcesses(processes, false);
        SchedulerResult result = schedulerService.runClassic(processes);
        return wrapSingleResult(result, processes);
    }

    @PostMapping("/hybrid")
    public Map<String, Object> runHybrid(@RequestBody List<Process> processes) {
        validateProcesses(processes, true);
        SchedulerResult result = schedulerService.runHybrid(processes);
        return wrapSingleResult(result, processes);
    }

    @PostMapping("/compare")
    public Map<String, Object> runCompare(@RequestBody List<Process> processes) {
        validateProcesses(processes, true);
        Map<String, Object> comparison = schedulerService.runComparison(processes);
        SchedulerResult classic = (SchedulerResult) comparison.get("classic");
        SchedulerResult hybrid = (SchedulerResult) comparison.get("hybrid");

        Map<String, Object> response = new LinkedHashMap<>();
        response.put("generatedWorkload", buildGeneratedWorkload(processes));
        response.put("classic", wrapSingleResult(classic, processes));
        response.put("hybrid", wrapSingleResult(hybrid, processes));
        response.put("comparisonTable", comparison.get("comparisonTable"));
        return response;
    }

    @PostMapping("/rl")
    public Map<String, Object> runRl(@RequestBody List<Process> processes,
                                     @RequestParam(defaultValue = "trained") String policyMode) {
        validateProcesses(processes, false);
        SchedulerResult result = schedulerService.runRl(processes, isRandomPolicyMode(policyMode));
        return wrapSingleResult(result, processes);
    }

    @PostMapping("/compare-all")
    public Map<String, Object> runCompareAll(@RequestBody List<Process> processes,
                                             @RequestParam(defaultValue = "trained") String policyMode) {
        validateProcesses(processes, false);
        Map<String, Object> comparison = schedulerService.runCompareAll(processes, isRandomPolicyMode(policyMode));
        SchedulerResult classic = (SchedulerResult) comparison.get("classic");
        SchedulerResult hybrid = (SchedulerResult) comparison.get("hybrid");
        SchedulerResult rl = (SchedulerResult) comparison.get("rl");

        Map<String, Object> response = new LinkedHashMap<>();
        response.put("generatedWorkload", buildGeneratedWorkload(processes));
        response.put("classic", wrapSingleResult(classic, processes));
        response.put("hybrid", wrapSingleResult(hybrid, processes));
        response.put("rl", wrapSingleResult(rl, processes));
        response.put("comparisonTable", comparison.get("comparisonTable"));
        return response;
    }

    @ExceptionHandler(ResponseStatusException.class)
    public Map<String, String> handleResponseStatus(ResponseStatusException exception) {
        return Map.of("error", exception.getReason() == null ? "Request failed." : exception.getReason());
    }

    private Map<String, Object> wrapSingleResult(SchedulerResult result, List<Process> workload) {
        Map<String, Object> metrics = new LinkedHashMap<>();
        metrics.put("avgWaitingTime", result.getAvgWaitingTime());
        metrics.put("avgTurnaroundTime", result.getAvgTurnaroundTime());
        metrics.put("avgResponseTime", result.getAvgResponseTime());
        metrics.put("schedulerDecisions", result.getSchedulerDecisions());
        metrics.put("contextSwitches", result.getContextSwitches());
        metrics.put("comparisons", result.getComparisons());
        metrics.put("conditionalChecks", estimateConditionalChecks(result));
        metrics.put("cpuUtilization", result.getCpuUtilization());
        metrics.put("busyTime", result.getBusyTime());
        metrics.put("totalTime", result.getTotalTime());
        metrics.put("queueDemotions", result.getQueueDemotions());
        metrics.put("queueCpuTime", result.getQueueCpuTime());

        Map<String, Object> response = new LinkedHashMap<>();
        response.put("scheduler", result.getScheduler());
        response.put("generatedWorkload", buildGeneratedWorkload(workload));
        response.put("processes", result.getProcesses());
        response.put("ganttChart", result.getGanttChart());
        response.put("metrics", metrics);
        return response;
    }

    private int estimateConditionalChecks(SchedulerResult result) {
        if ("Hybrid MLFQ".equalsIgnoreCase(result.getScheduler())) {
            return result.getSchedulerDecisions() + result.getComparisons();
        }
        return result.getSchedulerDecisions();
    }

    private List<Map<String, Integer>> buildGeneratedWorkload(List<Process> processes) {
        return processes.stream()
            .map(process -> {
                Map<String, Integer> row = new LinkedHashMap<>();
                row.put("pid", process.getPid());
                row.put("arrivalTime", process.getArrivalTime());
                row.put("burstTime", process.getBurstTime());
                row.put("priority", process.getPriority());
                return row;
            })
            .collect(Collectors.toList());
    }

    private void validateProcesses(List<Process> processes, boolean requirePriority) {
        if (processes == null || processes.isEmpty()) {
            throw new ResponseStatusException(HttpStatus.BAD_REQUEST, "At least one process is required.");
        }

        for (Process process : processes) {
            if (process.getPid() <= 0) {
                throw new ResponseStatusException(HttpStatus.BAD_REQUEST, "Each process must have a positive pid.");
            }
            if (process.getArrivalTime() < 0) {
                throw new ResponseStatusException(HttpStatus.BAD_REQUEST, "Arrival time cannot be negative.");
            }
            if (process.getBurstTime() <= 0) {
                throw new ResponseStatusException(HttpStatus.BAD_REQUEST, "Burst time must be greater than zero.");
            }
            if (requirePriority && process.getPriority() <= 0) {
                throw new ResponseStatusException(HttpStatus.BAD_REQUEST, "Priority must be greater than zero for hybrid and comparison runs.");
            }
        }
    }

    private boolean isRandomPolicyMode(String policyMode) {
        return "random".equalsIgnoreCase(policyMode);
    }
}
