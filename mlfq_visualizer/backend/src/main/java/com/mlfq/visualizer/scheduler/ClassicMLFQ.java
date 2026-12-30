package com.mlfq.visualizer.scheduler;

import com.mlfq.visualizer.model.GanttEntry;
import com.mlfq.visualizer.model.Process;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public class ClassicMLFQ {
    private static final int NUM_QUEUES = 4;
    private static final int[] QUANTUM = {2, 4, 8, 0};

    public SchedulerResult run(List<Process> inputProcesses) {
        List<Process> processes = copyAndPrepare(inputProcesses);
        List<Deque<Integer>> queues = createQueues();
        boolean[] admitted = new boolean[processes.size()];
        List<GanttEntry> gantt = new ArrayList<>();
        int[] queueCpuTime = new int[NUM_QUEUES];

        int currentTime = 0;
        int completed = 0;
        int schedulerDecisions = 0;
        int contextSwitches = 0;
        int comparisons = 0;
        int queueDemotions = 0;
        int busyTime = 0;
        int lastPid = -1;

        while (completed < processes.size()) {
            admitNewArrivals(processes, currentTime, queues, admitted);

            int queueLevel = highestNonEmptyQueue(queues);
            schedulerDecisions++;

            if (queueLevel == -1) {
                currentTime++;
                continue;
            }

            int processIndex = queues.get(queueLevel).removeFirst();
            schedulerDecisions++;
            Process process = processes.get(processIndex);

            if (lastPid != -1 && lastPid != process.getPid()) {
                contextSwitches++;
            }
            lastPid = process.getPid();

            markDispatch(process, queueLevel, currentTime);

            int start = currentTime;
            int maxRun = queueLevel < NUM_QUEUES - 1
                ? Math.min(process.getRemainingTime(), QUANTUM[queueLevel])
                : process.getRemainingTime();

            int ran = 0;
            for (int t = 0; t < maxRun; t++) {
                currentTime++;
                process.setRemainingTime(process.getRemainingTime() - 1);
                ran++;
                busyTime++;

                admitNewArrivals(processes, currentTime, queues, admitted);

                if (process.getRemainingTime() == 0) {
                    break;
                }

                int higherQueue = highestNonEmptyQueue(queues);
                if (higherQueue != -1 && higherQueue < queueLevel) {
                    break;
                }
            }

            recordBurst(process, queueLevel, start, currentTime, ran, gantt, queueCpuTime);

            if (process.getRemainingTime() == 0) {
                finalizeProcess(process, currentTime);
                completed++;
            } else if (queueLevel == NUM_QUEUES - 1 || ran < QUANTUM[queueLevel]) {
                queues.get(queueLevel).addLast(processIndex);
                process.setQueueLevel(queueLevel + 1);
            } else {
                int nextQueue = Math.min(queueLevel + 1, NUM_QUEUES - 1);
                if (nextQueue != queueLevel) {
                    queueDemotions++;
                }
                queues.get(nextQueue).addLast(processIndex);
                process.setQueueLevel(nextQueue + 1);
            }
        }

        return buildResult("Classic MLFQ", processes, gantt, schedulerDecisions, contextSwitches,
            comparisons, busyTime, currentTime, queueDemotions, queueCpuTime);
    }

    private List<Process> copyAndPrepare(List<Process> inputProcesses) {
        List<Process> copies = new ArrayList<>();
        for (Process process : inputProcesses) {
            Process copy = process.copy();
            copy.prepareForSimulation();
            copies.add(copy);
        }
        return copies;
    }

    private List<Deque<Integer>> createQueues() {
        List<Deque<Integer>> queues = new ArrayList<>();
        for (int i = 0; i < NUM_QUEUES; i++) {
            queues.add(new ArrayDeque<>());
        }
        return queues;
    }

    private void admitNewArrivals(List<Process> processes, int currentTime, List<Deque<Integer>> queues, boolean[] admitted) {
        for (int i = 0; i < processes.size(); i++) {
            if (!admitted[i] && processes.get(i).getArrivalTime() <= currentTime) {
                queues.get(0).addLast(i);
                processes.get(i).setQueueLevel(1);
                admitted[i] = true;
            }
        }
    }

    private int highestNonEmptyQueue(List<Deque<Integer>> queues) {
        for (int i = 0; i < queues.size(); i++) {
            if (!queues.get(i).isEmpty()) {
                return i;
            }
        }
        return -1;
    }

    private void markDispatch(Process process, int queueLevel, int currentTime) {
        process.getQueueUsageCount()[queueLevel]++;
        process.setTotalExecutions(process.getTotalExecutions() + 1);
        if (!process.isStarted()) {
            process.setResponseTime(currentTime - process.getArrivalTime());
            process.setStarted(true);
        }
    }

    private void recordBurst(Process process, int queueLevel, int start, int end, int ran,
                             List<GanttEntry> gantt, int[] queueCpuTime) {
        if (ran > 0) {
            gantt.add(new GanttEntry(process.getPid(), queueLevel + 1, start, end));
            process.getQueueTime()[queueLevel] += ran;
            queueCpuTime[queueLevel] += ran;
        }
    }

    private void finalizeProcess(Process process, int completionTime) {
        process.setCompletionTime(completionTime);
        process.setTurnaroundTime(completionTime - process.getArrivalTime());
        process.setWaitingTime(process.getTurnaroundTime() - process.getBurstTime());
    }

    private SchedulerResult buildResult(String schedulerName, List<Process> processes, List<GanttEntry> gantt,
                                        int schedulerDecisions, int contextSwitches, int comparisons,
                                        int busyTime, int totalTime, int queueDemotions, int[] queueCpuTime) {
        SchedulerResult result = new SchedulerResult();
        result.setScheduler(schedulerName);
        result.setProcesses(processes);
        result.setGanttChart(gantt);
        result.setSchedulerDecisions(schedulerDecisions);
        result.setContextSwitches(contextSwitches);
        result.setComparisons(comparisons);
        result.setBusyTime(busyTime);
        result.setTotalTime(totalTime);
        result.setQueueDemotions(queueDemotions);
        result.setAvgWaitingTime(processes.stream().mapToInt(Process::getWaitingTime).average().orElse(0));
        result.setAvgTurnaroundTime(processes.stream().mapToInt(Process::getTurnaroundTime).average().orElse(0));
        result.setAvgResponseTime(processes.stream().mapToInt(Process::getResponseTime).average().orElse(0));
        result.setCpuUtilization(totalTime == 0 ? 0 : (busyTime * 100.0) / totalTime);

        Map<String, Integer> queueTimeMap = new LinkedHashMap<>();
        queueTimeMap.put("Q1", queueCpuTime[0]);
        queueTimeMap.put("Q2", queueCpuTime[1]);
        queueTimeMap.put("Q3", queueCpuTime[2]);
        queueTimeMap.put("Q4", queueCpuTime[3]);
        result.setQueueCpuTime(queueTimeMap);
        return result;
    }
}
