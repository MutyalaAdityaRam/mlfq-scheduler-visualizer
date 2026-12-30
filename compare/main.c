/*
 * main.c
 * ------
 * Comparison module: runs Classic MLFQ and Hybrid MLFQ on the
 * SAME input, then displays both results and a side-by-side
 * comparison summary.
 *
 * Modes:
 *   1. Manual Input   (Compare)
 *   2. Random Workload (Compare)
 *   3. Batch Experiment (Compare)
 *   4. Exit
 *
 * Compile:
 *   gcc main.c classic_scheduler.c hybrid_scheduler.c queue.c metrics.c -o compare.exe -Wall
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
/* Deep-copy process array so each scheduler gets its own copy         */
/* ------------------------------------------------------------------ */
static void copyProcesses(const Process src[], Process dst[], int n)
{
    memcpy(dst, src, n * sizeof(Process));
}

/* ------------------------------------------------------------------ */
/* Run both schedulers, print both full reports, then comparison       */
/* ------------------------------------------------------------------ */
static void runBothAndCompare(Process base[], int n)
{
    Process classic[MAX_PROCESSES];
    Process hybrid[MAX_PROCESSES];
    copyProcesses(base, classic, n);
    copyProcesses(base, hybrid, n);

    SchedulerStats c_stats, h_stats;

    /* --- Classic MLFQ --- */
    clock_t t0 = clock();
    runClassicMLFQ(classic, n, &c_stats);
    clock_t t1 = clock();
    double c_wall = (double)(t1 - t0) / CLOCKS_PER_SEC;

    int c_total_time = 0;
    for (int i = 0; i < n; i++)
        if (classic[i].completion_time > c_total_time)
            c_total_time = classic[i].completion_time;

    /* --- Hybrid MLFQ --- */
    clock_t t2 = clock();
    runHybridMLFQ(hybrid, n, &h_stats);
    clock_t t3 = clock();
    double h_wall = (double)(t3 - t2) / CLOCKS_PER_SEC;

    int h_total_time = 0;
    for (int i = 0; i < n; i++)
        if (hybrid[i].completion_time > h_total_time)
            h_total_time = hybrid[i].completion_time;

    /* --- Print Classic results --- */
    printf("\n");
    printf("################################################################\n");
    printf("##             CLASSIC MLFQ OUTPUT                           ##\n");
    printf("################################################################\n");
    calculateMetrics(classic, n, c_total_time, &c_stats, c_wall, SCHED_CLASSIC);

    /* --- Print Hybrid results --- */
    printf("\n");
    printf("################################################################\n");
    printf("##              HYBRID MLFQ OUTPUT                           ##\n");
    printf("################################################################\n");
    calculateMetrics(hybrid, n, h_total_time, &h_stats, h_wall, SCHED_HYBRID);

    /* --- Comparison summary --- */
    printComparisonSummary(classic, hybrid, n,
                           &c_stats, &h_stats,
                           c_total_time, h_total_time,
                           c_wall, h_wall);
}

/* ------------------------------------------------------------------ */
/* Run both silently and return averages (for batch mode)              */
/* ------------------------------------------------------------------ */
static void runBothQuiet(Process base[], int n,
                         float *c_awt, float *c_atat, float *c_art,
                         int *c_dec, int *c_ctx, int *c_cmp,
                         float *h_awt, float *h_atat, float *h_art,
                         int *h_dec, int *h_ctx, int *h_cmp)
{
    Process classic[MAX_PROCESSES], hybrid[MAX_PROCESSES];
    copyProcesses(base, classic, n);
    copyProcesses(base, hybrid, n);

    SchedulerStats cs, hs;
    runClassicMLFQ(classic, n, &cs);
    runHybridMLFQ(hybrid, n, &hs);

    float wt, tat, rt;

    /* Classic averages */
    wt = tat = rt = 0;
    for (int i = 0; i < n; i++)
    {
        wt += classic[i].waiting_time;
        tat += classic[i].turnaround_time;
        rt += classic[i].response_time;
    }
    *c_awt = wt / n;
    *c_atat = tat / n;
    *c_art = rt / n;
    *c_dec = cs.scheduler_decisions;
    *c_ctx = cs.total_context_switches;
    *c_cmp = cs.comparison_count;

    /* Hybrid averages */
    wt = tat = rt = 0;
    for (int i = 0; i < n; i++)
    {
        wt += hybrid[i].waiting_time;
        tat += hybrid[i].turnaround_time;
        rt += hybrid[i].response_time;
    }
    *h_awt = wt / n;
    *h_atat = tat / n;
    *h_art = rt / n;
    *h_dec = hs.scheduler_decisions;
    *h_ctx = hs.total_context_switches;
    *h_cmp = hs.comparison_count;
}

/* ------------------------------------------------------------------ */
/* Mode 1 — Manual Input (Compare)                                     */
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
    printf("  (Priority is used by Hybrid Q3; lower number = higher priority)\n\n");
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

    runBothAndCompare(procs, n);
}

/* ------------------------------------------------------------------ */
/* Mode 2 — Random Workload (Compare)                                  */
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

    runBothAndCompare(procs, n);
}

/* ------------------------------------------------------------------ */
/* Mode 3 — Batch Experiment (Compare)                                 */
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

    /* Accumulators for both schedulers */
    float csum_wt = 0, csum_tat = 0, csum_rt = 0;
    long csum_dec = 0, csum_ctx = 0, csum_cmp = 0;
    float hsum_wt = 0, hsum_tat = 0, hsum_rt = 0;
    long hsum_dec = 0, hsum_ctx = 0, hsum_cmp = 0;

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

        float c_awt, c_atat, c_art, h_awt, h_atat, h_art;
        int c_dec, c_ctx, c_cmp, h_dec, h_ctx, h_cmp;

        runBothQuiet(procs, n,
                     &c_awt, &c_atat, &c_art, &c_dec, &c_ctx, &c_cmp,
                     &h_awt, &h_atat, &h_art, &h_dec, &h_ctx, &h_cmp);

        csum_wt += c_awt;
        csum_tat += c_atat;
        csum_rt += c_art;
        csum_dec += c_dec;
        csum_ctx += c_ctx;
        csum_cmp += c_cmp;
        hsum_wt += h_awt;
        hsum_tat += h_atat;
        hsum_rt += h_art;
        hsum_dec += h_dec;
        hsum_ctx += h_ctx;
        hsum_cmp += h_cmp;
    }

    /* --- Print batch comparison results --- */
    printf("\n");
    printf("=================================================================\n");
    printf("          BATCH EXPERIMENT COMPARISON RESULTS\n");
    printf("=================================================================\n\n");
    printf(" Runs Performed              : %d\n", runs);
    printf(" Processes Per Run           : %d\n\n", n);

    printf(" %-32s | %12s | %12s\n", "Metric (average across runs)", "Classic", "Hybrid");
    printf(" --------------------------------+--------------+--------------\n");
    printf(" %-32s | %12.1f | %12.1f\n", "Avg Waiting Time",
           csum_wt / runs, hsum_wt / runs);
    printf(" %-32s | %12.1f | %12.1f\n", "Avg Turnaround Time",
           csum_tat / runs, hsum_tat / runs);
    printf(" %-32s | %12.1f | %12.1f\n", "Avg Response Time",
           csum_rt / runs, hsum_rt / runs);
    printf(" --------------------------------+--------------+--------------\n");
    printf(" %-32s | %12.0f | %12.0f\n", "Avg Scheduler Decisions",
           (double)csum_dec / runs, (double)hsum_dec / runs);
    printf(" %-32s | %12.0f | %12.0f\n", "Avg Context Switches",
           (double)csum_ctx / runs, (double)hsum_ctx / runs);
    printf(" %-32s | %12.0f | %12.0f\n", "Avg Comparisons",
           (double)csum_cmp / runs, (double)hsum_cmp / runs);
    printf(" --------------------------------+--------------+--------------\n");

    /* Determine winners */
    float c_avg_wt = csum_wt / runs;
    float h_avg_wt = hsum_wt / runs;
    float c_avg_tat = csum_tat / runs;
    float h_avg_tat = hsum_tat / runs;
    float c_avg_rt = csum_rt / runs;
    float h_avg_rt = hsum_rt / runs;

    printf("\n --- Winners (across %d experiments) ---\n", runs);
    printf(" Lower Avg WT  : %s  (%.1f vs %.1f)\n",
           (c_avg_wt < h_avg_wt) ? "Classic" : (h_avg_wt < c_avg_wt) ? "Hybrid"
                                                                     : "Tie",
           c_avg_wt, h_avg_wt);
    printf(" Lower Avg TAT : %s  (%.1f vs %.1f)\n",
           (c_avg_tat < h_avg_tat) ? "Classic" : (h_avg_tat < c_avg_tat) ? "Hybrid"
                                                                         : "Tie",
           c_avg_tat, h_avg_tat);
    printf(" Lower Avg RT  : %s  (%.1f vs %.1f)\n",
           (c_avg_rt < h_avg_rt) ? "Classic" : (h_avg_rt < c_avg_rt) ? "Hybrid"
                                                                     : "Tie",
           c_avg_rt, h_avg_rt);

    printf("\n=================================================================\n");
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
        printf("\n==================================================\n");
        printf("     MLFQ Scheduler COMPARISON Simulator\n");
        printf("       Classic MLFQ  vs  Hybrid MLFQ\n");
        printf("==================================================\n");
        printf("  Classic: Q1(RR q=2) Q2(RR q=4) Q3(RR q=8) Q4(FCFS)\n");
        printf("  Hybrid : Q1(RR q=2) Q2(SRTF)   Q3(Priority) Q4(FCFS)\n");
        printf("==================================================\n\n");
        printf("  Select Mode:\n\n");
        printf("    1. Manual Input   (Compare)\n");
        printf("    2. Random Workload (Compare)\n");
        printf("    3. Batch Experiment (Compare)\n");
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
