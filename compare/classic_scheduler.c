/*
 * classic_scheduler.c
 * --------------------
 * Classic MLFQ Scheduler implementation for the Comparison module.
 *
 *   Q1 — Round Robin, quantum = 2
 *   Q2 — Round Robin, quantum = 4
 *   Q3 — Round Robin, quantum = 8
 *   Q4 — FCFS (run to completion)
 */

#include <stdio.h>
#include "scheduler.h"
#include "queue.h"

/* Time quantum for each queue level */
static const int classic_quantum[NUM_QUEUES] = {
    Q1_QUANTUM, Q2_QUANTUM, Q3_QUANTUM, 0 /* 0 = FCFS */
};

/* ------------------------------------------------------------------ */
static void classicAdmitNewArrivals(Process processes[], int n,
                                    int current_time, Queue queues[],
                                    int admitted[])
{
    for (int i = 0; i < n; i++)
    {
        if (!admitted[i] && processes[i].arrival_time <= current_time)
        {
            enqueue(&queues[0], i);
            processes[i].current_queue_level = 0;
            admitted[i] = 1;
        }
    }
}

/* ------------------------------------------------------------------ */
static int classicHighestNonEmpty(Queue queues[])
{
    for (int q = 0; q < NUM_QUEUES; q++)
        if (!isEmpty(&queues[q]))
            return q;
    return -1;
}

/* ================================================================== */
void runClassicMLFQ(Process processes[], int n, SchedulerStats *stats)
{
    Queue queues[NUM_QUEUES];
    int admitted[MAX_PROCESSES] = {0};
    int completed = 0;
    int current_time = 0;
    int last_pid = -1;

    /* Zero stats */
    stats->scheduler_decisions = 0;
    stats->queue_switches = 0;
    stats->total_context_switches = 0;
    stats->comparison_count = 0;
    stats->main_loop_iterations = 0;
    stats->total_busy_time = 0;
    stats->gantt.count = 0;
    for (int q = 0; q < NUM_QUEUES; q++)
        stats->queue_cpu_time[q] = 0;

    for (int q = 0; q < NUM_QUEUES; q++)
        initQueue(&queues[q]);

    while (completed < n)
    {
        stats->main_loop_iterations++;

        classicAdmitNewArrivals(processes, n, current_time, queues, admitted);

        int qLevel = classicHighestNonEmpty(queues);
        stats->scheduler_decisions++;

        if (qLevel == -1)
        {
            current_time++;
            continue;
        }

        int idx = dequeue(&queues[qLevel]);
        stats->scheduler_decisions++;

        if (last_pid != -1 && last_pid != processes[idx].pid)
            stats->total_context_switches++;
        last_pid = processes[idx].pid;

        processes[idx].queue_usage_count[qLevel]++;
        processes[idx].total_executions++;

        int gantt_start = current_time;

        if (!processes[idx].started)
        {
            processes[idx].response_time = current_time - processes[idx].arrival_time;
            processes[idx].started = 1;
        }

        int exec_time;
        if (qLevel < NUM_QUEUES - 1)
        {
            exec_time = classic_quantum[qLevel];
            if (processes[idx].remaining_time < exec_time)
                exec_time = processes[idx].remaining_time;
        }
        else
        {
            exec_time = processes[idx].remaining_time;
        }

        int ran = 0;
        for (int t = 0; t < exec_time; t++)
        {
            current_time++;
            processes[idx].remaining_time--;
            ran++;
            stats->total_busy_time++;

            classicAdmitNewArrivals(processes, n, current_time, queues, admitted);

            if (processes[idx].remaining_time == 0)
                break;

            int hq = classicHighestNonEmpty(queues);
            if (hq != -1 && hq < qLevel)
                break;
        }

        if (ran > 0 && stats->gantt.count < MAX_GANTT)
        {
            int g = stats->gantt.count;
            stats->gantt.entries[g].pid = processes[idx].pid;
            stats->gantt.entries[g].start = gantt_start;
            stats->gantt.entries[g].end = current_time;
            stats->gantt.entries[g].queue = qLevel;
            stats->gantt.count++;
        }

        processes[idx].queue_time[qLevel] += ran;
        stats->queue_cpu_time[qLevel] += ran;

        if (processes[idx].remaining_time == 0)
        {
            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = current_time - processes[idx].arrival_time;
            processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
            completed++;
        }
        else if (ran < classic_quantum[qLevel] || qLevel == NUM_QUEUES - 1)
        {
            enqueue(&queues[qLevel], idx);
            processes[idx].current_queue_level = qLevel;
        }
        else
        {
            int nextQ = qLevel + 1;
            if (nextQ >= NUM_QUEUES)
                nextQ = NUM_QUEUES - 1;
            if (nextQ != qLevel)
                stats->queue_switches++;
            enqueue(&queues[nextQ], idx);
            processes[idx].current_queue_level = nextQ;
        }
    }
}
