package com.mlfq.visualizer.scheduler;

import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;

public class RlQPolicy {
    public static final int NUM_ACTIONS = 4;

    private int policyVersion;
    private int episodes;
    private double alpha;
    private double gamma;
    private Map<String, double[]> qTable = new HashMap<>();

    public int getPolicyVersion() {
        return policyVersion;
    }

    public void setPolicyVersion(int policyVersion) {
        this.policyVersion = policyVersion;
    }

    public int getEpisodes() {
        return episodes;
    }

    public void setEpisodes(int episodes) {
        this.episodes = episodes;
    }

    public double getAlpha() {
        return alpha;
    }

    public void setAlpha(double alpha) {
        this.alpha = alpha;
    }

    public double getGamma() {
        return gamma;
    }

    public void setGamma(double gamma) {
        this.gamma = gamma;
    }

    public Map<String, double[]> getQTable() {
        return qTable;
    }

    public void setQTable(Map<String, double[]> qTable) {
        this.qTable = qTable == null ? new HashMap<>() : qTable;
    }

    public double[] getOrCreateRow(String state) {
        return qTable.computeIfAbsent(state, ignored -> new double[NUM_ACTIONS]);
    }

    public int bestAction(String state) {
        double[] row = getOrCreateRow(state);
        int best = 0;
        double bestValue = row[0];
        for (int i = 1; i < row.length; i++) {
            if (row[i] > bestValue) {
                bestValue = row[i];
                best = i;
            }
        }
        return best;
    }

    public double maxQ(String state) {
        double[] row = getOrCreateRow(state);
        double max = row[0];
        for (int i = 1; i < row.length; i++) {
            if (row[i] > max) {
                max = row[i];
            }
        }
        return max;
    }

    public void update(String state, int action, double target, double alphaValue) {
        double[] row = getOrCreateRow(state);
        row[action] = row[action] + alphaValue * (target - row[action]);
    }

    public static double[] copyRow(double[] source) {
        return Arrays.copyOf(source, source.length);
    }
}
