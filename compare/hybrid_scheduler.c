/*
 * hybrid_scheduler.c
 * -------------------
 * Hybrid MLFQ Scheduler implementation for the Comparison module.
 *
 *   Q1 — Round Robin   (quantum = 2)
 *   Q2 — SRTF          (fully preemptive, threshold = 8)
 *   Q3 — Priority       (non-preemptive, threshold = 16)
 *   Q4 — FCFS           (run to completion)
 */

#include <stdio.h>
#include "scheduler.h"
#include "queue.h"

/* ------------------------------------------------------------------ */
static void hybridAdmitNewArrivals(Process processes[], int n,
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
static int hybridHighestNonEmpty(Queue queues[])
{
    for (int q = 0; q < NUM_QUEUES; q++)
        if (!isEmpty(&queues[q]))
            return q;
    return -1;
}

/* ------------------------------------------------------------------ */
static void hybridRecordBurst(Process processes[], int idx, int qLevel,
                              int gantt_start, int current_time, int ran,
                              SchedulerStats *stats)
{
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
}

/* ------------------------------------------------------------------ */
static void hybridCompleteProcess(Process *p, int current_time)
{
    p->completion_time = current_time;
    p->turnaround_time = current_time - p->arrival_time;
    p->waiting_time = p->turnaround_time - p->burst_time;
}

/* ================================================================== */
void runHybridMLFQ(Process processes[], int n, SchedulerStats *stats)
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

        hybridAdmitNewArrivals(processes, n, current_time, queues, admitted);

        int qLevel = hybridHighestNonEmpty(queues);
        stats->scheduler_decisions++;

        if (qLevel == -1)
        {
            current_time++;
            continue;
        }

        int idx;
        int gantt_start;
        int ran;
        int preempted;

        switch (qLevel)
        {

        /* ============================================================ */
        /* Q1 — Round Robin                                              */
        /* ============================================================ */
        case 0:
        {
            idx = dequeue(&queues[0]);
            stats->scheduler_decisions++;

            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            processes[idx].queue_usage_count[0]++;
            processes[idx].total_executions++;

            if (!processes[idx].started)
            {
                processes[idx].response_time = current_time - processes[idx].arrival_time;
                processes[idx].started = 1;
            }

            int exec_time = Q1_QUANTUM;
            if (processes[idx].remaining_time < exec_time)
                exec_time = processes[idx].remaining_time;

            gantt_start = current_time;
            ran = 0;

            for (int t = 0; t < exec_time; t++)
            {
                current_time++;
                processes[idx].remaining_time--;
                ran++;
                stats->total_busy_time++;

                hybridAdmitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;
            }

            hybridRecordBurst(processes, idx, 0, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                hybridCompleteProcess(&processes[idx], current_time);
                completed++;
            }
            else if (ran >= Q1_QUANTUM)
            {
                stats->queue_switches++;
                enqueue(&queues[1], idx);
                processes[idx].current_queue_level = 1;
            }
            else
            {
                enqueue(&queues[0], idx);
                processes[idx].current_queue_level = 0;
            }
            break;
        }

        /* ============================================================ */
        /* Q2 — SRTF                                                     */
        /* ============================================================ */
        case 1:
        {
            idx = dequeueSRTF(&queues[1], processes, &stats->comparison_count);
            stats->scheduler_decisions++;

            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            processes[idx].queue_usage_count[1]++;
            processes[idx].total_executions++;

            if (!processes[idx].started)
            {
                processes[idx].response_time = current_time - processes[idx].arrival_time;
                processes[idx].started = 1;
            }

            gantt_start = current_time;
            ran = 0;
            preempted = 0;

            for (int t = 0; t < Q2_THRESHOLD; t++)
            {
                current_time++;
                processes[idx].remaining_time--;
                ran++;
                stats->total_busy_time++;

                hybridAdmitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                if (!isEmpty(&queues[0]))
                {
                    preempted = 1;
                    break;
                }

                int min_rt = peekMinRemaining(&queues[1], processes,
                                              &stats->comparison_count);
                if (min_rt != -1 && min_rt < processes[idx].remaining_time)
                {
                    preempted = 1;
                    break;
                }
            }

            hybridRecordBurst(processes, idx, 1, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                hybridCompleteProcess(&processes[idx], current_time);
                completed++;
            }
            else if (preempted)
            {
                enqueue(&queues[1], idx);
                processes[idx].current_queue_level = 1;
            }
            else
            {
                stats->queue_switches++;
                enqueue(&queues[2], idx);
                processes[idx].current_queue_level = 2;
            }
            break;
        }

        /* ============================================================ */
        /* Q3 — Priority (non-preemptive within queue)                   */
        /* ============================================================ */
        case 2:
        {
            idx = dequeuePriority(&queues[2], processes, &stats->comparison_count);
            stats->scheduler_decisions++;

            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            processes[idx].queue_usage_count[2]++;
            processes[idx].total_executions++;

            if (!processes[idx].started)
            {
                processes[idx].response_time = current_time - processes[idx].arrival_time;
                processes[idx].started = 1;
            }

            int max_run = Q3_THRESHOLD;
            if (processes[idx].remaining_time < max_run)
                max_run = processes[idx].remaining_time;

            gantt_start = current_time;
            ran = 0;
            preempted = 0;

            for (int t = 0; t < max_run; t++)
            {
                current_time++;
                processes[idx].remaining_time--;
                ran++;
                stats->total_busy_time++;

                hybridAdmitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                int hq = hybridHighestNonEmpty(queues);
                if (hq != -1 && hq < 2)
                {
                    preempted = 1;
                    break;
                }
            }

            hybridRecordBurst(processes, idx, 2, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                hybridCompleteProcess(&processes[idx], current_time);
                completed++;
            }
            else if (preempted)
            {
                enqueue(&queues[2], idx);
                processes[idx].current_queue_level = 2;
            }
            else
            {
                stats->queue_switches++;
                enqueue(&queues[3], idx);
                processes[idx].current_queue_level = 3;
            }
            break;
        }

        /* ============================================================ */
        /* Q4 — FCFS                                                     */
        /* ============================================================ */
        case 3:
        {
            idx = dequeue(&queues[3]);
            stats->scheduler_decisions++;

            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            processes[idx].queue_usage_count[3]++;
            processes[idx].total_executions++;

            if (!processes[idx].started)
            {
                processes[idx].response_time = current_time - processes[idx].arrival_time;
                processes[idx].started = 1;
            }

            int exec_time = processes[idx].remaining_time;
            gantt_start = current_time;
            ran = 0;

            for (int t = 0; t < exec_time; t++)
            {
                current_time++;
                processes[idx].remaining_time--;
                ran++;
                stats->total_busy_time++;

                hybridAdmitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                int hq = hybridHighestNonEmpty(queues);
                if (hq != -1 && hq < 3)
                    break;
            }

            hybridRecordBurst(processes, idx, 3, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                hybridCompleteProcess(&processes[idx], current_time);
                completed++;
            }
            else
            {
                enqueue(&queues[3], idx);
                processes[idx].current_queue_level = 3;
            }
            break;
        }

        } /* end switch */
    } /* end while */
}
