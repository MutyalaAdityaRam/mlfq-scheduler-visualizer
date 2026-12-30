package com.mlfq.visualizer.scheduler;

import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.List;
import java.util.Map;
import java.util.Random;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.mlfq.visualizer.model.Process;

public class RlPolicyTrainer {
    private static final int POLICY_VERSION = 4;
    private static final int NUM_QUEUES = 4;
    private static final int STATE_CAP = 5;
    private static final int[] QUANTUM = {2, 4, 8, 0};
    private static final int DEFAULT_EPISODES = 5000;
    private static final double DEFAULT_ALPHA = 0.12;
    private static final double DEFAULT_GAMMA = 0.90;
    private static final double DEFAULT_EPSILON = 1.0;
    private static final double EPSILON_DECAY = 0.995;
    private static final double MIN_EPSILON = 0.1;
    private static final int EXCESSIVE_DELAY_THRESHOLD = 12;

    private final ObjectMapper objectMapper = new ObjectMapper();

    public RlQPolicy loadOrTrainPolicy() {
        RlQPolicy fromClasspath = loadFromClasspath();
        if (fromClasspath != null) {
            return fromClasspath;
        }

        Path localPolicyFile = Path.of("policy.json");
        if (Files.exists(localPolicyFile)) {
            RlQPolicy fromFile = loadFromFile(localPolicyFile);
            if (fromFile != null) {
                return fromFile;
            }
        }

        RlQPolicy trained = train(DEFAULT_EPISODES, DEFAULT_ALPHA, DEFAULT_GAMMA, DEFAULT_EPSILON, 42L);
        savePolicy(localPolicyFile, trained);
        return trained;
    }

    public RlQPolicy train(int episodes, double alpha, double gamma, double epsilon, long seed) {
        RlQPolicy policy = new RlQPolicy();
        policy.setPolicyVersion(POLICY_VERSION);
        policy.setEpisodes(episodes);
        policy.setAlpha(alpha);
        policy.setGamma(gamma);

        Random random = new Random(seed);
        double episodeEpsilon = epsilon;
        for (int episode = 0; episode < episodes; episode++) {
            List<Process> workload = generateRandomWorkload(random);
            runTrainingEpisode(workload, policy, alpha, gamma, episodeEpsilon, random);
            episodeEpsilon = Math.max(MIN_EPSILON, episodeEpsilon * EPSILON_DECAY);
        }
        return policy;
    }

    private void runTrainingEpisode(List<Process> inputProcesses, RlQPolicy policy, double alpha, double gamma,
                                    double epsilon, Random random) {
        List<Process> processes = copyAndPrepare(inputProcesses);
        List<Deque<Integer>> queues = createQueues();
        int[] queueSlice = new int[processes.size()];
        boolean[] admitted = new boolean[processes.size()];

        int currentTime = 0;
        int completed = 0;
        int steps = 0;

        while (completed < processes.size() && steps < 1000) {
            admitNewArrivals(processes, currentTime, queues, admitted);
            String state = encodeState(queues, processes, currentTime);

            int action = chooseAction(policy, state, epsilon, random);
            int selectedQueue = action;

            double reward;
            if (queues.get(selectedQueue).isEmpty()) {
                selectedQueue = highestNonEmptyQueue(queues);
                reward = selectedQueue == -1 ? -1.0 : -2.0;
            } else {
                reward = 0.0;
            }

            if (selectedQueue == -1) {
                currentTime++;
            } else {
                int processIndex = queues.get(selectedQueue).removeFirst();
                Process process = processes.get(processIndex);

                if (!process.isStarted()) {
                    process.setResponseTime(currentTime - process.getArrivalTime());
                    process.setStarted(true);
                }

                int maxRun = selectedQueue < NUM_QUEUES - 1
                    ? Math.min(process.getRemainingTime(), QUANTUM[selectedQueue])
                    : process.getRemainingTime();
                int ran = 0;
                double stepRewardAccumulator = 0.0;

                for (int t = 0; t < maxRun; t++) {
                    currentTime++;
                    process.setRemainingTime(process.getRemainingTime() - 1);
                    queueSlice[processIndex]++;
                    ran++;
                    stepRewardAccumulator += calculateStepReward(processes, processIndex, currentTime);

                    admitNewArrivals(processes, currentTime, queues, admitted);

                    if (process.getRemainingTime() == 0) {
                        break;
                    }
                }

                if (ran > 0) {
                    reward += stepRewardAccumulator / ran;
                }

                if (process.getRemainingTime() == 0) {
                    process.setCompletionTime(currentTime);
                    process.setTurnaroundTime(currentTime - process.getArrivalTime());
                    process.setWaitingTime(process.getTurnaroundTime() - process.getBurstTime());
                    completed++;
                    reward += 5.0;
                    queueSlice[processIndex] = 0;
                } else if (selectedQueue < NUM_QUEUES - 1
                    && queueSlice[processIndex] >= QUANTUM[selectedQueue]) {
                    queueSlice[processIndex] = 0;
                    queues.get(selectedQueue + 1).addLast(processIndex);
                } else {
                    queues.get(selectedQueue).addLast(processIndex);
                }
            }

            String nextState = encodeState(queues, processes, currentTime);
            double target = reward + gamma * policy.maxQ(nextState);
            policy.update(state, action, target, alpha);
            steps++;
        }
    }

    private double calculateStepReward(List<Process> processes, int runningIndex, int currentTime) {
        double waitingTime = 0.0;
        double responseTime = 0.0;
        double maxWaitingTime = 0.0;

        for (int i = 0; i < processes.size(); i++) {
            Process process = processes.get(i);
            if (process.getRemainingTime() <= 0 || process.getArrivalTime() > currentTime) {
                continue;
            }

            int serviceReceived = process.getBurstTime() - process.getRemainingTime();
            double currentWaiting = Math.max(0, currentTime - process.getArrivalTime() - serviceReceived);
            maxWaitingTime = Math.max(maxWaitingTime, currentWaiting);

            if (i != runningIndex) {
                waitingTime += 1.0;
            }
            if (!process.isStarted()) {
                responseTime += 1.0;
            }
        }

        double reward = -1.0 * (waitingTime + responseTime);
        if (maxWaitingTime > EXCESSIVE_DELAY_THRESHOLD) {
            reward -= 2.0;
        }
        return reward;
    }

    private List<Process> generateRandomWorkload(Random random) {
        int count = 4 + random.nextInt(13);
        List<Process> processes = new ArrayList<>();
        int workloadType = random.nextInt(4);

        for (int i = 0; i < count; i++) {
            Process process = new Process();
            process.setPid(i + 1);
            process.setArrivalTime(random.nextInt(20));
            process.setBurstTime(randomBurstByWorkloadType(random, workloadType));
            process.setPriority(1 + random.nextInt(5));
            process.setRemainingTime(process.getBurstTime());
            processes.add(process);
        }

        return processes;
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
                admitted[i] = true;
            }
        }
    }

    private int chooseAction(RlQPolicy policy, String state, double epsilon, Random random) {
        if (random.nextDouble() < epsilon) {
            return random.nextInt(RlQPolicy.NUM_ACTIONS);
        }
        return policy.bestAction(state);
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

    private int randomBurstByWorkloadType(Random random, int workloadType) {
        if (workloadType == 0) {
            return 1 + random.nextInt(5);
        }
        if (workloadType == 1) {
            return 5 + random.nextInt(6);
        }
        if (workloadType == 2) {
            return 10 + random.nextInt(11);
        }
        int profile = random.nextInt(3);
        if (profile == 0) {
            return 1 + random.nextInt(5);
        }
        if (profile == 1) {
            return 5 + random.nextInt(6);
        }
        return 10 + random.nextInt(11);
    }

    private RlQPolicy loadFromClasspath() {
        try (InputStream stream = getClass().getClassLoader().getResourceAsStream("policy.json")) {
            if (stream == null) {
                return null;
            }
            RlQPolicy policy = objectMapper.readValue(stream, RlQPolicy.class);
            return sanitizePolicy(policy);
        } catch (IOException exception) {
            return null;
        }
    }

    private RlQPolicy loadFromFile(Path path) {
        try {
            RlQPolicy policy = objectMapper.readValue(path.toFile(), RlQPolicy.class);
            return sanitizePolicy(policy);
        } catch (IOException exception) {
            return null;
        }
    }

    private void savePolicy(Path path, RlQPolicy policy) {
        try {
            objectMapper.writerWithDefaultPrettyPrinter().writeValue(path.toFile(), policy);
        } catch (IOException ignored) {
            // Keep scheduling available even when file persistence fails.
        }
    }

    private RlQPolicy sanitizePolicy(RlQPolicy policy) {
        if (policy == null) {
            return null;
        }

        if (policy.getPolicyVersion() != POLICY_VERSION) {
            return null;
        }

        Map<String, double[]> table = policy.getQTable();
        if (table == null || table.isEmpty()) {
            return null;
        }

        for (Map.Entry<String, double[]> entry : table.entrySet()) {
            double[] row = entry.getValue();
            if (row == null || row.length != RlQPolicy.NUM_ACTIONS) {
                return null;
            }
        }

        return policy;
    }
}
