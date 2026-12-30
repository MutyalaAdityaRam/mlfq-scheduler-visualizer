/*
 * main.c
 * ------
 * Input controller for the Hybrid MLFQ CPU Scheduler Simulator.
 *
 * Modes:
 *   1. Manual Input Mode   (with priority)
 *   2. Random Workload Simulation
 *   3. Batch Experiment Mode
 *   4. Exit
 *
 * Compile:
 *   gcc main.c scheduler.c queue.c metrics.c -o mlfq_simulator
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "process.h"
#include "scheduler.h"
#include "metrics.h"

/* ------------------------------------------------------------------ */
/* Helper: initialise runtime fields for a process                     */
/* ------------------------------------------------------------------ */
static void initProcess(Process *p, int id, int at, int bt, int pri)
{
    p->pid = id;
    p->arrival_time = at;
    p->burst_time = bt;
    p->remaining_time = bt;
    p->completion_time = 0;
    p->waiting_time = 0;
    p->turnaround_time = 0;
    p->response_time = 0;
    p->priority = pri;
    p->started = 0;
    p->current_queue_level = 0;
    p->total_executions = 0;
    for (int q = 0; q < NUM_QUEUES; q++)
    {
        p->queue_usage_count[q] = 0;
        p->queue_time[q] = 0;
    }
}

/* ------------------------------------------------------------------ */
/* Run scheduler on a process set and (optionally) print full report   */
/* Returns key stats via out-params for batch accumulation.            */
/* ------------------------------------------------------------------ */
static void runOnce(Process procs[], int n,
                    float *out_awt, float *out_atat, float *out_art,
                    int *out_decisions, int *out_ctx, int *out_cmp,
                    int verbose)
{
    SchedulerStats stats;
    clock_t t0 = clock();

    runHybridMLFQ(procs, n, &stats);

    clock_t t1 = clock();
    double wall = (double)(t1 - t0) / CLOCKS_PER_SEC;

    int total_time = 0;
    for (int i = 0; i < n; i++)
        if (procs[i].completion_time > total_time)
            total_time = procs[i].completion_time;

    float wt = 0, tat = 0, rt = 0;
    for (int i = 0; i < n; i++)
    {
        wt += procs[i].waiting_time;
        tat += procs[i].turnaround_time;
        rt += procs[i].response_time;
    }

    *out_awt = wt / n;
    *out_atat = tat / n;
    *out_art = rt / n;
    *out_decisions = stats.scheduler_decisions;
    *out_ctx = stats.total_context_switches;
    *out_cmp = stats.comparison_count;

    if (verbose)
        calculateMetrics(procs, n, total_time, &stats, wall);
}

/* ------------------------------------------------------------------ */
/* Mode 1 — Manual Input (with Priority)                               */
/* ------------------------------------------------------------------ */
static void modeManual(void)
{
    int n;
    printf("\nEnter number of processes: ");
    scanf("%d", &n);
    if (n <= 0 || n > MAX_PROCESSES)
    {
        printf("Invalid number of processes.\n");
        return;
    }

    Process procs[MAX_PROCESSES];
    printf("  (Priority: lower number = higher priority)\n\n");
    for (int i = 0; i < n; i++)
    {
        int at, bt, pri;
        printf("  P%d Arrival Time : ", i + 1);
        scanf("%d", &at);
        printf("  P%d Burst Time   : ", i + 1);
        scanf("%d", &bt);
        printf("  P%d Priority     : ", i + 1);
        scanf("%d", &pri);
        initProcess(&procs[i], i + 1, at, bt, pri);
        printf("\n");
    }

    float awt, atat, art;
    int dec, ctx, cmp;
    runOnce(procs, n, &awt, &atat, &art, &dec, &ctx, &cmp, 1);
}

/* ------------------------------------------------------------------ */
/* Mode 2 — Random Workload Simulation                                 */
/* ------------------------------------------------------------------ */
static void modeRandom(void)
{
    int n, max_arrival, max_burst, max_priority;
    printf("\nNumber of processes   : ");
    scanf("%d", &n);
    if (n <= 0 || n > MAX_PROCESSES)
    {
        printf("Invalid.\n");
        return;
    }
    printf("Maximum arrival time  : ");
    scanf("%d", &max_arrival);
    printf("Maximum burst time    : ");
    scanf("%d", &max_burst);
    printf("Maximum priority      : ");
    scanf("%d", &max_priority);
    if (max_arrival < 0 || max_burst <= 0 || max_priority <= 0)
    {
        printf("Invalid.\n");
        return;
    }

    Process procs[MAX_PROCESSES];

    printf("\n=========== Generated Processes ===========\n");
    printf(" PID |  AT  |  BT  | PRI\n");
    printf("-----+------+------+-----\n");
    for (int i = 0; i < n; i++)
    {
        int at = rand() % (max_arrival + 1);
        int bt = 1 + rand() % max_burst;
        int pri = 1 + rand() % max_priority;
        initProcess(&procs[i], i + 1, at, bt, pri);
        printf(" P%-2d | %4d | %4d | %3d\n", i + 1, at, bt, pri);
    }
    printf("-----+------+------+-----\n");

    float awt, atat, art;
    int dec, ctx, cmp;
    runOnce(procs, n, &awt, &atat, &art, &dec, &ctx, &cmp, 1);
}

/* ------------------------------------------------------------------ */
/* Mode 3 — Batch Experiment Mode                                      */
/* ------------------------------------------------------------------ */
static void modeBatch(void)
{
    int runs, n, max_arrival, max_burst, max_priority;
    printf("\nNumber of experiments      : ");
    scanf("%d", &runs);
    printf("Processes per experiment   : ");
    scanf("%d", &n);
    printf("Max arrival time           : ");
    scanf("%d", &max_arrival);
    printf("Max burst time             : ");
    scanf("%d", &max_burst);
    printf("Max priority               : ");
    scanf("%d", &max_priority);

    if (runs <= 0 || n <= 0 || n > MAX_PROCESSES ||
        max_arrival < 0 || max_burst <= 0 || max_priority <= 0)
    {
        printf("Invalid parameters.\n");
        return;
    }

    float sum_wt = 0, sum_tat = 0, sum_rt = 0;
    long sum_dec = 0, sum_ctx = 0, sum_cmp = 0;

    for (int r = 0; r < runs; r++)
    {
        Process procs[MAX_PROCESSES];
        for (int i = 0; i < n; i++)
        {
            int at = rand() % (max_arrival + 1);
            int bt = 1 + rand() % max_burst;
            int pri = 1 + rand() % max_priority;
            initProcess(&procs[i], i + 1, at, bt, pri);
        }

        float awt, atat, art;
        int dec, ctx, cmp;
        runOnce(procs, n, &awt, &atat, &art, &dec, &ctx, &cmp, 0);

        sum_wt += awt;
        sum_tat += atat;
        sum_rt += art;
        sum_dec += dec;
        sum_ctx += ctx;
        sum_cmp += cmp;
    }

    printf("\n=========== EXPERIMENT RESULTS (Hybrid MLFQ) ===========\n\n");
    printf(" Runs Performed              : %d\n", runs);
    printf(" Processes Per Run           : %d\n\n", n);
    printf(" Average Waiting Time        : %.1f\n", sum_wt / runs);
    printf(" Average Turnaround Time     : %.1f\n", sum_tat / runs);
    printf(" Average Response Time       : %.1f\n\n", sum_rt / runs);
    printf(" Average Scheduler Decisions : %.0f\n", (double)sum_dec / runs);
    printf(" Average Context Switches    : %.0f\n", (double)sum_ctx / runs);
    printf(" Average Comparisons         : %.0f\n", (double)sum_cmp / runs);
    printf("\n=========================================================\n");
}

/* ================================================================== */
/* main — menu loop                                                    */
/* ================================================================== */
int main(void)
{
    srand((unsigned)time(NULL));

    int mode = 0;
    while (mode != 4)
    {
        printf("\n==================================\n");
        printf("   MLFQ Scheduler Simulator\n");
        printf("      (Hybrid MLFQ)\n");
        printf("==================================\n");
        printf("  Q1: Round Robin (q=%d)\n", Q1_QUANTUM);
        printf("  Q2: SRTF (threshold=%d)\n", Q2_THRESHOLD);
        printf("  Q3: Priority (threshold=%d)\n", Q3_THRESHOLD);
        printf("  Q4: FCFS\n");
        printf("==================================\n\n");
        printf("  Select Mode:\n\n");
        printf("    1. Manual Input Mode\n");
        printf("    2. Random Workload Simulation\n");
        printf("    3. Batch Experiment Mode\n");
        printf("    4. Exit\n\n");
        printf("  Choice: ");
        scanf("%d", &mode);

        switch (mode)
        {
        case 1:
            modeManual();
            break;
        case 2:
            modeRandom();
            break;
        case 3:
            modeBatch();
            break;
        case 4:
            printf("\nGoodbye.\n");
            break;
        default:
            printf("\nInvalid choice. Try again.\n");
            break;
        }
    }

    return 0;
}
