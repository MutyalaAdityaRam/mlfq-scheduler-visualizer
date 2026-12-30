/*
 * scheduler.c
 * -----------
 * Classic Multilevel Feedback Queue (MLFQ) Scheduler implementation.
 *
 * Queue hierarchy (strict priority — always service highest first):
 *   Q1 — Round Robin, quantum = 2
 *   Q2 — Round Robin, quantum = 4
 *   Q3 — Round Robin, quantum = 8
 *   Q4 — FCFS (no quantum, run to completion)
 *
 * Rules:
 *   - New arrivals always enter Q1.
 *   - If a process exhausts its quantum it is demoted to the next queue.
 *   - If a process finishes, it is removed permanently.
 *   - Higher-priority queues always preempt lower ones (checked each tick
 *     boundary after a quantum expires or a process completes).
 */

#include <stdio.h>
#include "scheduler.h"
#include "queue.h"

/* Time quantum for each queue level (index 0–3) */
static const int quantum[NUM_QUEUES] = {
    Q1_QUANTUM, Q2_QUANTUM, Q3_QUANTUM, 0 /* 0 = FCFS */
};

/* ------------------------------------------------------------------ */
/* Helper: enqueue every process whose arrival_time == current_time    */
/* into Q1.  Called once per advancing time unit / at each scheduling  */
/* decision point.                                                     */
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
        {
            return q;
        }
    }
    return -1;
}

/* ================================================================== */
/* Main MLFQ scheduling loop                                          */
/* ================================================================== */
void runClassicMLFQ(Process processes[], int n, SchedulerStats *stats)
{
    Queue queues[NUM_QUEUES];
    int admitted[MAX_PROCESSES] = {0}; /* 1 once a process has entered a queue */
    int completed = 0;
    int current_time = 0;
    int last_pid = -1; /* Track last running process for context-switch detection */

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
    {
        initQueue(&queues[q]);
    }

    /* ---- Scheduling loop: continue until every process finishes ---- */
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
            /* CPU is idle — no ready process. Advance time by 1. */
            current_time++;
            continue;
        }

        /* 3. Dequeue one process from selected queue */
        int idx = dequeue(&queues[qLevel]);
        stats->scheduler_decisions++; /* Process selection decision */

        /* Context switch detection */
        if (last_pid != -1 && last_pid != processes[idx].pid)
        {
            stats->total_context_switches++;
        }
        last_pid = processes[idx].pid;

        /* Track queue usage for this process */
        processes[idx].queue_usage_count[qLevel]++;
        processes[idx].total_executions++;

        /* Record Gantt start time for this burst */
        int gantt_start_time = current_time;

        /* 4. Record response time on first execution */
        if (!processes[idx].started)
        {
            processes[idx].response_time = current_time - processes[idx].arrival_time;
            processes[idx].started = 1;
        }

        /* 5. Determine how long this process will run now */
        int exec_time;
        if (qLevel < NUM_QUEUES - 1)
        {
            /* RR queues (Q1–Q3): execute for at most one quantum */
            exec_time = quantum[qLevel];
            if (processes[idx].remaining_time < exec_time)
            {
                exec_time = processes[idx].remaining_time;
            }
        }
        else
        {
            /* Q4 (FCFS): run to completion */
            exec_time = processes[idx].remaining_time;
        }

        /*
         * 6. Execute tick-by-tick so we can admit new arrivals that
         *    appear *during* this burst and give higher queues a
         *    chance to preempt for the RR levels.
         *
         *    For Q4 (FCFS) we also execute tick-by-tick to detect
         *    higher-priority arrivals that should preempt.
         */
        int ran = 0; /* ticks actually executed in this burst */
        for (int t = 0; t < exec_time; t++)
        {
            /* Advance one tick */
            current_time++;
            processes[idx].remaining_time--;
            ran++;
            stats->total_busy_time++;

            /* Admit any process that arrives at this new time */
            admitNewArrivals(processes, n, current_time, queues, admitted);

            /* Check if the process just finished */
            if (processes[idx].remaining_time == 0)
            {
                break;
            }

            /*
             * Preemption check (for RR queues Q1–Q3):
             * After each tick, if a higher-priority queue now has work,
             * stop executing the current process and re-queue it.
             *
             * For Q4 we also preempt if a higher queue has work
             * (strict priority).
             */
            int hq = highestNonEmptyQueue(queues);
            if (hq != -1 && hq < qLevel)
            {
                /* Higher-priority work appeared — preempt */
                break;
            }
        }

        /* Record Gantt entry for this burst */
        if (ran > 0 && stats->gantt.count < MAX_GANTT)
        {
            int g = stats->gantt.count;
            stats->gantt.entries[g].pid = processes[idx].pid;
            stats->gantt.entries[g].start = gantt_start_time;
            stats->gantt.entries[g].end = current_time;
            stats->gantt.entries[g].queue = qLevel;
            stats->gantt.count++;
        }

        /* Track time spent in this queue */
        processes[idx].queue_time[qLevel] += ran;
        stats->queue_cpu_time[qLevel] += ran;

        /* 7. Post-execution disposition */
        if (processes[idx].remaining_time == 0)
        {
            /* Process finished */
            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = current_time - processes[idx].arrival_time;
            processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
            completed++;
        }
        else if (ran < quantum[qLevel] || qLevel == NUM_QUEUES - 1)
        {
            /*
             * Process was preempted before finishing its quantum,
             * or it's a Q4 process that got preempted.
             * Re-enqueue in the SAME queue (no demotion for preemption).
             */
            enqueue(&queues[qLevel], idx);
            processes[idx].current_queue_level = qLevel;
        }
        else
        {
            /*
             * Process used its full quantum but still has work left.
             * Demote to the next lower queue (if not already in Q4).
             */
            int nextQ = qLevel + 1;
            if (nextQ >= NUM_QUEUES)
            {
                nextQ = NUM_QUEUES - 1; /* Stay in Q4 */
            }
            if (nextQ != qLevel)
            {
                stats->queue_switches++; /* Actual demotion */
            }
            enqueue(&queues[nextQ], idx);
            processes[idx].current_queue_level = nextQ;
        }
    }
}
