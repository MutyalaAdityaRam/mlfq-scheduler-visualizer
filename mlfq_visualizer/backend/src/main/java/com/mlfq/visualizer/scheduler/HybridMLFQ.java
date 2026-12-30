package com.mlfq.visualizer.scheduler;

import com.mlfq.visualizer.model.GanttEntry;
import com.mlfq.visualizer.model.Process;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public class HybridMLFQ {
    private static final int NUM_QUEUES = 4;
    private static final int Q1_QUANTUM = 2;
    private static final int Q2_THRESHOLD = 8;
    private static final int Q3_THRESHOLD = 16;

    public SchedulerResult run(List<Process> inputProcesses) {
        List<Process> processes = copyAndPrepare(inputProcesses);
        List<Deque<Integer>> queues = createQueues();
        boolean[] admitted = new boolean[processes.size()];
        List<GanttEntry> gantt = new ArrayList<>();
        int[] queueCpuTime = new int[NUM_QUEUES];
        int[] comparisonsRef = {0};

        int currentTime = 0;
        int completed = 0;
        int schedulerDecisions = 0;
        int contextSwitches = 0;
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

            if (queueLevel == 0) {
                int processIndex = queues.get(0).removeFirst();
                schedulerDecisions++;
                Process process = processes.get(processIndex);

                if (lastPid != -1 && lastPid != process.getPid()) {
                    contextSwitches++;
                }
                lastPid = process.getPid();
                markDispatch(process, 0, currentTime);

                int start = currentTime;
                int maxRun = Math.min(process.getRemainingTime(), Q1_QUANTUM);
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
                }

                recordBurst(process, 0, start, currentTime, ran, gantt, queueCpuTime);

                if (process.getRemainingTime() == 0) {
                    finalizeProcess(process, currentTime);
                    completed++;
                } else if (ran >= Q1_QUANTUM) {
                    queueDemotions++;
                    queues.get(1).addLast(processIndex);
                    process.setQueueLevel(2);
                } else {
                    queues.get(0).addLast(processIndex);
                    process.setQueueLevel(1);
                }
                continue;
            }

            if (queueLevel == 1) {
                int processIndex = dequeueSrtf(queues.get(1), processes, comparisonsRef);
                schedulerDecisions++;
                Process process = processes.get(processIndex);

                if (lastPid != -1 && lastPid != process.getPid()) {
                    contextSwitches++;
                }
                lastPid = process.getPid();
                markDispatch(process, 1, currentTime);

                int start = currentTime;
                int ran = 0;
                boolean preempted = false;

                for (int t = 0; t < Q2_THRESHOLD; t++) {
                    currentTime++;
                    process.setRemainingTime(process.getRemainingTime() - 1);
                    ran++;
                    busyTime++;
                    admitNewArrivals(processes, currentTime, queues, admitted);

                    if (process.getRemainingTime() == 0) {
                        break;
                    }
                    if (!queues.get(0).isEmpty()) {
                        preempted = true;
                        break;
                    }

                    int minRemaining = peekMinRemaining(queues.get(1), processes, comparisonsRef);
                    if (minRemaining != -1 && minRemaining < process.getRemainingTime()) {
                        preempted = true;
                        break;
                    }
                }

                recordBurst(process, 1, start, currentTime, ran, gantt, queueCpuTime);

                if (process.getRemainingTime() == 0) {
                    finalizeProcess(process, currentTime);
                    completed++;
                } else if (preempted) {
                    queues.get(1).addLast(processIndex);
                    process.setQueueLevel(2);
                } else {
                    queueDemotions++;
                    queues.get(2).addLast(processIndex);
                    process.setQueueLevel(3);
                }
                continue;
            }

            if (queueLevel == 2) {
                int processIndex = dequeuePriority(queues.get(2), processes, comparisonsRef);
                schedulerDecisions++;
                Process process = processes.get(processIndex);

                if (lastPid != -1 && lastPid != process.getPid()) {
                    contextSwitches++;
                }
                lastPid = process.getPid();
                markDispatch(process, 2, currentTime);

                int start = currentTime;
                int maxRun = Math.min(process.getRemainingTime(), Q3_THRESHOLD);
                int ran = 0;
                boolean preempted = false;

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
                    if (higherQueue != -1 && higherQueue < 2) {
                        preempted = true;
                        break;
                    }
                }

                recordBurst(process, 2, start, currentTime, ran, gantt, queueCpuTime);

                if (process.getRemainingTime() == 0) {
                    finalizeProcess(process, currentTime);
                    completed++;
                } else if (preempted) {
                    queues.get(2).addLast(processIndex);
                    process.setQueueLevel(3);
                } else {
                    queueDemotions++;
                    queues.get(3).addLast(processIndex);
                    process.setQueueLevel(4);
                }
                continue;
            }

            int processIndex = queues.get(3).removeFirst();
            schedulerDecisions++;
            Process process = processes.get(processIndex);

            if (lastPid != -1 && lastPid != process.getPid()) {
                contextSwitches++;
            }
            lastPid = process.getPid();
            markDispatch(process, 3, currentTime);

            int start = currentTime;
            int ran = 0;
            int maxRun = process.getRemainingTime();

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
                if (higherQueue != -1 && higherQueue < 3) {
                    break;
                }
            }

            recordBurst(process, 3, start, currentTime, ran, gantt, queueCpuTime);

            if (process.getRemainingTime() == 0) {
                finalizeProcess(process, currentTime);
                completed++;
            } else {
                queues.get(3).addLast(processIndex);
                process.setQueueLevel(4);
            }
        }

        return buildResult(processes, gantt, schedulerDecisions, contextSwitches, comparisonsRef[0],
            busyTime, currentTime, queueDemotions, queueCpuTime);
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

    private int dequeueSrtf(Deque<Integer> queue, List<Process> processes, int[] comparisonsRef) {
        List<Integer> items = new ArrayList<>(queue);
        int bestPosition = 0;
        int bestIndex = items.get(0);
        int bestRemaining = processes.get(bestIndex).getRemainingTime();

        for (int i = 1; i < items.size(); i++) {
            int candidateIndex = items.get(i);
            comparisonsRef[0]++;
            int candidateRemaining = processes.get(candidateIndex).getRemainingTime();
            if (candidateRemaining < bestRemaining) {
                bestRemaining = candidateRemaining;
                bestIndex = candidateIndex;
                bestPosition = i;
            }
        }

        removeAt(queue, bestPosition);
        return bestIndex;
    }

    private int dequeuePriority(Deque<Integer> queue, List<Process> processes, int[] comparisonsRef) {
        List<Integer> items = new ArrayList<>(queue);
        int bestPosition = 0;
        int bestIndex = items.get(0);
        int bestPriority = processes.get(bestIndex).getPriority();

        for (int i = 1; i < items.size(); i++) {
            int candidateIndex = items.get(i);
            comparisonsRef[0]++;
            int candidatePriority = processes.get(candidateIndex).getPriority();
            if (candidatePriority < bestPriority) {
                bestPriority = candidatePriority;
                bestIndex = candidateIndex;
                bestPosition = i;
            }
        }

        removeAt(queue, bestPosition);
        return bestIndex;
    }

    private int peekMinRemaining(Deque<Integer> queue, List<Process> processes, int[] comparisonsRef) {
        if (queue.isEmpty()) {
            return -1;
        }

        boolean first = true;
        int minRemaining = -1;
        for (int processIndex : queue) {
            if (first) {
                minRemaining = processes.get(processIndex).getRemainingTime();
                first = false;
                continue;
            }
            comparisonsRef[0]++;
            minRemaining = Math.min(minRemaining, processes.get(processIndex).getRemainingTime());
        }
        return minRemaining;
    }

    private void removeAt(Deque<Integer> queue, int position) {
        List<Integer> items = new ArrayList<>(queue);
        items.remove(position);
        queue.clear();
        queue.addAll(items);
    }

    private SchedulerResult buildResult(List<Process> processes, List<GanttEntry> gantt, int schedulerDecisions,
                                        int contextSwitches, int comparisons, int busyTime, int totalTime,
                                        int queueDemotions, int[] queueCpuTime) {
        SchedulerResult result = new SchedulerResult();
        result.setScheduler("Hybrid MLFQ");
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
