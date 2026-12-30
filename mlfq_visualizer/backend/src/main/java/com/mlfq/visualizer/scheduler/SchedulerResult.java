package com.mlfq.visualizer.scheduler;

import com.mlfq.visualizer.model.GanttEntry;
import com.mlfq.visualizer.model.Process;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public class SchedulerResult {
    private String scheduler;
    private List<Process> processes = new ArrayList<>();
    private List<GanttEntry> ganttChart = new ArrayList<>();
    private double avgWaitingTime;
    private double avgTurnaroundTime;
    private double avgResponseTime;
    private int schedulerDecisions;
    private int contextSwitches;
    private int comparisons;
    private double cpuUtilization;
    private int totalTime;
    private int busyTime;
    private int queueDemotions;
    private Map<String, Integer> queueCpuTime = new LinkedHashMap<>();

    public String getScheduler() {
        return scheduler;
    }

    public void setScheduler(String scheduler) {
        this.scheduler = scheduler;
    }

    public List<Process> getProcesses() {
        return processes;
    }

    public void setProcesses(List<Process> processes) {
        this.processes = processes;
    }

    public List<GanttEntry> getGanttChart() {
        return ganttChart;
    }

    public void setGanttChart(List<GanttEntry> ganttChart) {
        this.ganttChart = ganttChart;
    }

    public double getAvgWaitingTime() {
        return avgWaitingTime;
    }

    public void setAvgWaitingTime(double avgWaitingTime) {
        this.avgWaitingTime = avgWaitingTime;
    }

    public double getAvgTurnaroundTime() {
        return avgTurnaroundTime;
    }

    public void setAvgTurnaroundTime(double avgTurnaroundTime) {
        this.avgTurnaroundTime = avgTurnaroundTime;
    }

    public double getAvgResponseTime() {
        return avgResponseTime;
    }

    public void setAvgResponseTime(double avgResponseTime) {
        this.avgResponseTime = avgResponseTime;
    }

    public int getSchedulerDecisions() {
        return schedulerDecisions;
    }

    public void setSchedulerDecisions(int schedulerDecisions) {
        this.schedulerDecisions = schedulerDecisions;
    }

    public int getContextSwitches() {
        return contextSwitches;
    }

    public void setContextSwitches(int contextSwitches) {
        this.contextSwitches = contextSwitches;
    }

    public int getComparisons() {
        return comparisons;
    }

    public void setComparisons(int comparisons) {
        this.comparisons = comparisons;
    }

    public double getCpuUtilization() {
        return cpuUtilization;
    }

    public void setCpuUtilization(double cpuUtilization) {
        this.cpuUtilization = cpuUtilization;
    }

    public int getTotalTime() {
        return totalTime;
    }

    public void setTotalTime(int totalTime) {
        this.totalTime = totalTime;
    }

    public int getBusyTime() {
        return busyTime;
    }

    public void setBusyTime(int busyTime) {
        this.busyTime = busyTime;
    }

    public int getQueueDemotions() {
        return queueDemotions;
    }

    public void setQueueDemotions(int queueDemotions) {
        this.queueDemotions = queueDemotions;
    }

    public Map<String, Integer> getQueueCpuTime() {
        return queueCpuTime;
    }

    public void setQueueCpuTime(Map<String, Integer> queueCpuTime) {
        this.queueCpuTime = queueCpuTime;
    }
}
