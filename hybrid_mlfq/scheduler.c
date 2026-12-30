/*
 * scheduler.c
 * -----------
 * Hybrid Multilevel Feedback Queue (MLFQ) Scheduler implementation.
 *
 * Queue hierarchy (strict priority — always service highest first):
 *   Q1 — Round Robin, quantum = 2
 *   Q2 — SRTF (Shortest Remaining Time First), fully preemptive
 *   Q3 — Priority Scheduling, non-preemptive within queue
 *   Q4 — FCFS (run to completion)
 *
 * Demotion rules:
 *   Q1 → Q2 : process uses full RR quantum without finishing
 *   Q2 → Q3 : process runs Q2_THRESHOLD ticks in one dispatch
 *   Q3 → Q4 : process runs Q3_THRESHOLD ticks in one dispatch
 *
 * Higher-priority queues always preempt lower ones.
 * New arrivals always enter Q1.
 */

#include <stdio.h>
#include "scheduler.h"
#include "queue.h"

/* ------------------------------------------------------------------ */
/* Helper: enqueue every process whose arrival_time <= current_time    */
/* into Q1.  Called at each scheduling decision point and each tick.   */
/* ------------------------------------------------------------------ */
static void admitNewArrivals(Process processes[], int n,
                             int current_time, Queue queues[],
                             int admitted[])
{
    for (int i = 0; i < n; i++)
    {
        if (!admitted[i] && processes[i].arrival_time <= current_time)
        {
            enqueue(&queues[0], i); /* All new jobs → Q1 */
            processes[i].current_queue_level = 0;
            admitted[i] = 1;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Find the highest-priority non-empty queue (0 = highest).           */
/* Returns queue index, or -1 if all queues are empty.                */
/* ------------------------------------------------------------------ */
static int highestNonEmptyQueue(Queue queues[])
{
    for (int q = 0; q < NUM_QUEUES; q++)
    {
        if (!isEmpty(&queues[q]))
            return q;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* Record a Gantt entry and update queue-time counters.               */
/* ------------------------------------------------------------------ */
static void recordBurst(Process processes[], int idx, int qLevel,
                        int gantt_start, int current_time, int ran,
                        SchedulerStats *stats)
{
    /* Gantt chart entry */
    if (ran > 0 && stats->gantt.count < MAX_GANTT)
    {
        int g = stats->gantt.count;
        stats->gantt.entries[g].pid = processes[idx].pid;
        stats->gantt.entries[g].start = gantt_start;
        stats->gantt.entries[g].end = current_time;
        stats->gantt.entries[g].queue = qLevel;
        stats->gantt.count++;
    }

    /* Per-process and per-queue time tracking */
    processes[idx].queue_time[qLevel] += ran;
    stats->queue_cpu_time[qLevel] += ran;
}

/* ------------------------------------------------------------------ */
/* Mark a process as completed and compute its final metrics.         */
/* ------------------------------------------------------------------ */
static void completeProcess(Process *p, int current_time)
{
    p->completion_time = current_time;
    p->turnaround_time = current_time - p->arrival_time;
    p->waiting_time = p->turnaround_time - p->burst_time;
}

/* ================================================================== */
/* Main Hybrid MLFQ scheduling loop                                   */
/* ================================================================== */
void runHybridMLFQ(Process processes[], int n, SchedulerStats *stats)
{
    Queue queues[NUM_QUEUES];
    int admitted[MAX_PROCESSES] = {0};
    int completed = 0;
    int current_time = 0;
    int last_pid = -1; /* For context-switch detection */

    /* Zero out stats */
    stats->scheduler_decisions = 0;
    stats->queue_switches = 0;
    stats->total_context_switches = 0;
    stats->comparison_count = 0;
    stats->main_loop_iterations = 0;
    stats->total_busy_time = 0;
    stats->gantt.count = 0;
    for (int q = 0; q < NUM_QUEUES; q++)
        stats->queue_cpu_time[q] = 0;

    /* Initialise every queue */
    for (int q = 0; q < NUM_QUEUES; q++)
        initQueue(&queues[q]);

    /* ---- Main scheduling loop ---- */
    while (completed < n)
    {
        stats->main_loop_iterations++;

        /* 1. Admit all processes that have arrived by current_time */
        admitNewArrivals(processes, n, current_time, queues, admitted);

        /* 2. Pick the highest-priority non-empty queue */
        int qLevel = highestNonEmptyQueue(queues);
        stats->scheduler_decisions++; /* Queue selection decision */

        if (qLevel == -1)
        {
            /* CPU idle — advance time */
            current_time++;
            continue;
        }

        /* 3. Dispatch based on queue type */
        int idx;
        int gantt_start;
        int ran;
        int preempted;

        switch (qLevel)
        {

        /* ============================================================ */
        /* Q1 — Round Robin (quantum = Q1_QUANTUM)                      */
        /* ============================================================ */
        case 0:
        {
            idx = dequeue(&queues[0]);
            stats->scheduler_decisions++; /* Process selection */

            /* Context switch */
            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            /* Track dispatch */
            processes[idx].queue_usage_count[0]++;
            processes[idx].total_executions++;

            /* Response time */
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

                admitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;
                /* Q1 is highest priority — no preemption check needed */
            }

            recordBurst(processes, idx, 0, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                completeProcess(&processes[idx], current_time);
                completed++;
            }
            else if (ran >= Q1_QUANTUM)
            {
                /* Full quantum used → demote to Q2 (SRTF) */
                stats->queue_switches++;
                enqueue(&queues[1], idx);
                processes[idx].current_queue_level = 1;
            }
            else
            {
                /* Preempted before quantum (shouldn't happen for Q1) */
                enqueue(&queues[0], idx);
                processes[idx].current_queue_level = 0;
            }
            break;
        }

        /* ============================================================ */
        /* Q2 — SRTF (Shortest Remaining Time First, fully preemptive)  */
        /* ============================================================ */
        case 1:
        {
            idx = dequeueSRTF(&queues[1], processes, &stats->comparison_count);
            stats->scheduler_decisions++; /* Process selection */

            /* Context switch */
            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            /* Track dispatch */
            processes[idx].queue_usage_count[1]++;
            processes[idx].total_executions++;

            /* Response time */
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

                admitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                /* Check Q1 preemption (higher priority) */
                if (!isEmpty(&queues[0]))
                {
                    preempted = 1;
                    break;
                }

                /* SRTF preemption within Q2: is there a shorter process? */
                int min_rt = peekMinRemaining(&queues[1], processes,
                                              &stats->comparison_count);
                if (min_rt != -1 && min_rt < processes[idx].remaining_time)
                {
                    preempted = 1;
                    break;
                }
            }

            recordBurst(processes, idx, 1, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                completeProcess(&processes[idx], current_time);
                completed++;
            }
            else if (preempted)
            {
                /* Preempted — stay in Q2 (no demotion for preemption) */
                enqueue(&queues[1], idx);
                processes[idx].current_queue_level = 1;
            }
            else
            {
                /* Used full Q2_THRESHOLD without finishing → demote to Q3 */
                stats->queue_switches++;
                enqueue(&queues[2], idx);
                processes[idx].current_queue_level = 2;
            }
            break;
        }

        /* ============================================================ */
        /* Q3 — Priority Scheduling (non-preemptive within queue)       */
        /* ============================================================ */
        case 2:
        {
            idx = dequeuePriority(&queues[2], processes, &stats->comparison_count);
            stats->scheduler_decisions++; /* Process selection */

            /* Context switch */
            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            /* Track dispatch */
            processes[idx].queue_usage_count[2]++;
            processes[idx].total_executions++;

            /* Response time */
            if (!processes[idx].started)
            {
                processes[idx].response_time = current_time - processes[idx].arrival_time;
                processes[idx].started = 1;
            }

            /* Determine max run: min of threshold and remaining */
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

                admitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                /* Check higher-queue preemption (Q1 or Q2) */
                int hq = highestNonEmptyQueue(queues);
                if (hq != -1 && hq < 2)
                {
                    preempted = 1;
                    break;
                }
                /* No within-Q3 preemption (non-preemptive) */
            }

            recordBurst(processes, idx, 2, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                completeProcess(&processes[idx], current_time);
                completed++;
            }
            else if (preempted)
            {
                /* Preempted by higher queue — stay in Q3 */
                enqueue(&queues[2], idx);
                processes[idx].current_queue_level = 2;
            }
            else
            {
                /* Used full Q3_THRESHOLD → demote to Q4 (FCFS) */
                stats->queue_switches++;
                enqueue(&queues[3], idx);
                processes[idx].current_queue_level = 3;
            }
            break;
        }

        /* ============================================================ */
        /* Q4 — FCFS (First Come First Served, runs to completion)      */
        /* ============================================================ */
        case 3:
        {
            idx = dequeue(&queues[3]);
            stats->scheduler_decisions++; /* Process selection */

            /* Context switch */
            if (last_pid != -1 && last_pid != processes[idx].pid)
                stats->total_context_switches++;
            last_pid = processes[idx].pid;

            /* Track dispatch */
            processes[idx].queue_usage_count[3]++;
            processes[idx].total_executions++;

            /* Response time */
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

                admitNewArrivals(processes, n, current_time, queues, admitted);

                if (processes[idx].remaining_time == 0)
                    break;

                /* Check higher-queue preemption (Q1, Q2, or Q3) */
                int hq = highestNonEmptyQueue(queues);
                if (hq != -1 && hq < 3)
                {
                    /* Preempt — re-enqueue in Q4 */
                    break;
                }
            }

            recordBurst(processes, idx, 3, gantt_start, current_time, ran, stats);

            if (processes[idx].remaining_time == 0)
            {
                completeProcess(&processes[idx], current_time);
                completed++;
            }
            else
            {
                /* Preempted — re-enqueue in Q4 (no demotion) */
                enqueue(&queues[3], idx);
                processes[idx].current_queue_level = 3;
            }
            break;
        }

        } /* end switch */
    } /* end while */
}
