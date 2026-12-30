package com.mlfq.visualizer.model;

public class GanttEntry {
    private int pid;
    private int queue;
    private int startTime;
    private int endTime;

    public GanttEntry() {
    }

    public GanttEntry(int pid, int queue, int startTime, int endTime) {
        this.pid = pid;
        this.queue = queue;
        this.startTime = startTime;
        this.endTime = endTime;
    }

    public int getPid() {
        return pid;
    }

    public void setPid(int pid) {
        this.pid = pid;
    }

    public int getQueue() {
        return queue;
    }

    public void setQueue(int queue) {
        this.queue = queue;
    }

    public int getStartTime() {
        return startTime;
    }

    public void setStartTime(int startTime) {
        this.startTime = startTime;
    }

    public int getEndTime() {
        return endTime;
    }

    public void setEndTime(int endTime) {
        this.endTime = endTime;
    }
}
