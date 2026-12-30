package com.mlfq.visualizer.model;

import java.util.Arrays;

public class Process {
    private int pid;
    private int arrivalTime;
    private int burstTime;
    private int remainingTime;
    private int priority;
    private int completionTime;
    private int waitingTime;
    private int turnaroundTime;
    private int responseTime;
    private int queueLevel;
    private boolean started;
    private int[] queueUsageCount = new int[4];
    private int[] queueTime = new int[4];
    private int totalExecutions;

    public Process copy() {
        Process clone = new Process();
        clone.pid = pid;
        clone.arrivalTime = arrivalTime;
        clone.burstTime = burstTime;
        clone.remainingTime = remainingTime > 0 ? remainingTime : burstTime;
        clone.priority = priority;
        clone.completionTime = completionTime;
        clone.waitingTime = waitingTime;
        clone.turnaroundTime = turnaroundTime;
        clone.responseTime = responseTime;
        clone.queueLevel = queueLevel;
        clone.started = started;
        clone.queueUsageCount = Arrays.copyOf(queueUsageCount, queueUsageCount.length);
        clone.queueTime = Arrays.copyOf(queueTime, queueTime.length);
        clone.totalExecutions = totalExecutions;
        return clone;
    }

    public void prepareForSimulation() {
        remainingTime = burstTime;
        completionTime = 0;
        waitingTime = 0;
        turnaroundTime = 0;
        responseTime = 0;
        queueLevel = 0;
        started = false;
        totalExecutions = 0;
        Arrays.fill(queueUsageCount, 0);
        Arrays.fill(queueTime, 0);
    }

    public int getPid() {
        return pid;
    }

    public void setPid(int pid) {
        this.pid = pid;
    }

    public int getArrivalTime() {
        return arrivalTime;
    }

    public void setArrivalTime(int arrivalTime) {
        this.arrivalTime = arrivalTime;
    }

    public int getBurstTime() {
        return burstTime;
    }

    public void setBurstTime(int burstTime) {
        this.burstTime = burstTime;
    }

    public int getRemainingTime() {
        return remainingTime;
    }

    public void setRemainingTime(int remainingTime) {
        this.remainingTime = remainingTime;
    }

    public int getPriority() {
        return priority;
    }

    public void setPriority(int priority) {
        this.priority = priority;
    }

    public int getCompletionTime() {
        return completionTime;
    }

    public void setCompletionTime(int completionTime) {
        this.completionTime = completionTime;
    }

    public int getWaitingTime() {
        return waitingTime;
    }

    public void setWaitingTime(int waitingTime) {
        this.waitingTime = waitingTime;
    }

    public int getTurnaroundTime() {
        return turnaroundTime;
    }

    public void setTurnaroundTime(int turnaroundTime) {
        this.turnaroundTime = turnaroundTime;
    }

    public int getResponseTime() {
        return responseTime;
    }

    public void setResponseTime(int responseTime) {
        this.responseTime = responseTime;
    }

    public int getQueueLevel() {
        return queueLevel;
    }

    public void setQueueLevel(int queueLevel) {
        this.queueLevel = queueLevel;
    }

    public boolean isStarted() {
        return started;
    }

    public void setStarted(boolean started) {
        this.started = started;
    }

    public int[] getQueueUsageCount() {
        return queueUsageCount;
    }

    public void setQueueUsageCount(int[] queueUsageCount) {
        this.queueUsageCount = queueUsageCount;
    }

    public int[] getQueueTime() {
        return queueTime;
    }

    public void setQueueTime(int[] queueTime) {
        this.queueTime = queueTime;
    }

    public int getTotalExecutions() {
        return totalExecutions;
    }

    public void setTotalExecutions(int totalExecutions) {
        this.totalExecutions = totalExecutions;
    }
}
