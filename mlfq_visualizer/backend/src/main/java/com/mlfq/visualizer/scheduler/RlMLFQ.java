package com.mlfq.visualizer.scheduler;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;

import com.mlfq.visualizer.model.GanttEntry;
import com.mlfq.visualizer.model.Process;

public class RlMLFQ {
    private static final int NUM_QUEUES = 4;
    private static final int STATE_CAP = 5;
    private static final int[] QUANTUM = {2, 4, 8, 0};

    private final RlPolicyTrainer policyTrainer = new RlPolicyTrainer();
    private final Random random = new Random(99L);
    private final RlQPolicy trainedPolicy;

    public RlMLFQ() {
        this.trainedPolicy = policyTrainer.loadOrTrainPolicy();
    }

    public SchedulerResult run(List<Process> inputProcesses, boolean randomPolicyMode) {
        List<Process> processes = copyAndPrepare(inputProcesses);
        List<Deque<Integer>> queues = createQueues();
        boolean[] admitted = new boolean[processes.size()];
        int[] queueSlice = new int[processes.size()];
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

        RlQPolicy policy = randomPolicyMode ? null : trainedPolicy;

        while (completed < processes.size()) {
            admitNewArrivals(processes, currentTime, queues, admitted);

            int selectedQueue = selectQueue(queues, processes, currentTime, policy, randomPolicyMode);
            schedulerDecisions++;

            if (selectedQueue == -1) {
                currentTime++;
                continue;
            }

            int processIndex = queues.get(selectedQueue).removeFirst();
            schedulerDecisions++;
            Process process = processes.get(processIndex);

            if (lastPid != -1 && lastPid != process.getPid()) {
                contextSwitches++;
            }
            lastPid = process.getPid();

            process.getQueueUsageCount()[selectedQueue]++;
            process.setTotalExecutions(process.getTotalExecutions() + 1);
            if (!process.isStarted()) {
                process.setResponseTime(currentTime - process.getArrivalTime());
                process.setStarted(true);
            }

            int start = currentTime;
            int maxRun = selectedQueue < NUM_QUEUES - 1
                ? Math.min(process.getRemainingTime(), QUANTUM[selectedQueue])
                : process.getRemainingTime();

            int ran = 0;
            for (int t = 0; t < maxRun; t++) {
                currentTime++;
                process.setRemainingTime(process.getRemainingTime() - 1);
                queueSlice[processIndex]++;
                ran++;
                busyTime++;

                admitNewArrivals(processes, currentTime, queues, admitted);

                if (process.getRemainingTime() == 0) {
                    break;
                }
            }

            if (ran > 0) {
                gantt.add(new GanttEntry(process.getPid(), selectedQueue + 1, start, currentTime));
                process.getQueueTime()[selectedQueue] += ran;
                queueCpuTime[selectedQueue] += ran;
            }

            if (process.getRemainingTime() == 0) {
                process.setCompletionTime(currentTime);
                process.setTurnaroundTime(currentTime - process.getArrivalTime());
                process.setWaitingTime(process.getTurnaroundTime() - process.getBurstTime());
                completed++;
                queueSlice[processIndex] = 0;
                continue;
            }

            if (selectedQueue < NUM_QUEUES - 1 && queueSlice[processIndex] >= QUANTUM[selectedQueue]) {
                queueSlice[processIndex] = 0;
                queueDemotions++;
                queues.get(selectedQueue + 1).addLast(processIndex);
                process.setQueueLevel(selectedQueue + 2);
            } else {
                queues.get(selectedQueue).addLast(processIndex);
                process.setQueueLevel(selectedQueue + 1);
            }
        }

        return buildResult(
            randomPolicyMode ? "RL MLFQ (Random Policy)" : "RL MLFQ (Q-Learning)",
            processes,
            gantt,
            schedulerDecisions,
            contextSwitches,
            comparisons,
            busyTime,
            currentTime,
            queueDemotions,
            queueCpuTime
        );
    }

    private int selectQueue(List<Deque<Integer>> queues, List<Process> processes, int currentTime,
                            RlQPolicy policy, boolean randomPolicyMode) {
        int action;
        if (randomPolicyMode) {
            action = random.nextInt(NUM_QUEUES);
        } else {
            String state = encodeState(queues, processes, currentTime);
            action = policy.bestAction(state);
        }

        if (!queues.get(action).isEmpty()) {
            return action;
        }

        return highestNonEmptyQueue(queues);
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

    private String encodeState(List<Deque<Integer>> queues, List<Process> processes, int currentTime) {
        int q1Size = Math.min(STATE_CAP, queues.get(0).size());
        int q2Size = Math.min(STATE_CAP, queues.get(1).size());
        int avgBurstBucket = bucketAvgRemainingBurst(processes, currentTime);
        int maxWaitingBucket = bucketMaxWaiting(processes, currentTime);
        return q1Size + "," + q2Size + "," + avgBurstBucket + "," + maxWaitingBucket;
    }

    private int bucketAvgRemainingBurst(List<Process> processes, int currentTime) {
        if (processes == null) {
            return 0;
        }

        int totalRemaining = 0;
        int readyCount = 0;
        for (Process process : processes) {
            if (process.getRemainingTime() > 0 && process.getArrivalTime() <= currentTime) {
                totalRemaining += process.getRemainingTime();
                readyCount++;
            }
        }

        if (readyCount == 0) {
            return 0;
        }

        int avg = totalRemaining / readyCount;
        if (avg <= 5) {
            return 0;
        }
        if (avg <= 10) {
            return 1;
        }
        if (avg <= 15) {
            return 2;
        }
        return 3;
    }

    private int bucketMaxWaiting(List<Process> processes, int currentTime) {
        if (processes == null) {
            return 0;
        }

        int maxWaiting = 0;
        for (Process process : processes) {
            if (process.getRemainingTime() <= 0 || process.getArrivalTime() > currentTime) {
                continue;
            }

            int serviceReceived = process.getBurstTime() - process.getRemainingTime();
            int waiting = Math.max(0, currentTime - process.getArrivalTime() - serviceReceived);
            maxWaiting = Math.max(maxWaiting, waiting);
        }

        if (maxWaiting <= 5) {
            return 0;
        }
        if (maxWaiting <= 10) {
            return 1;
        }
        if (maxWaiting <= 15) {
            return 2;
        }
        return 3;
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
