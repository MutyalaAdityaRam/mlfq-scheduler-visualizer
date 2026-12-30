/*
 * process.h
 * ---------
 * Unified Process structure for Hybrid MLFQ Scheduler.
 * Compatible with Classic MLFQ metrics for direct comparison.
 *
 * Queue layout:
 *   Q1 — Round Robin  (quantum = 2)
 *   Q2 — SRTF         (fully preemptive, threshold = 8)
 *   Q3 — Priority      (non-preemptive, threshold = 16)
 *   Q4 — FCFS          (runs to completion)
 */

#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 100
#define NUM_QUEUES 4
#define MAX_GANTT 5000

/* Queue-specific parameters */
#define Q1_QUANTUM 2    /* Q1: Round Robin time quantum */
#define Q2_THRESHOLD 8  /* Q2: SRTF max ticks per dispatch before demotion */
#define Q3_THRESHOLD 16 /* Q3: Priority max ticks per dispatch before demotion */
/* Q4: FCFS — runs to completion, no limit */

typedef struct
{
    int pid;                 /* Process ID (1-based) */
    int arrival_time;        /* Time the process arrives */
    int burst_time;          /* Total CPU burst required */
    int remaining_time;      /* Remaining burst still needed */
    int completion_time;     /* Time when process finishes */
    int waiting_time;        /* Total waiting time */
    int turnaround_time;     /* Completion - Arrival */
    int response_time;       /* First execution - Arrival */
    int priority;            /* For Q3 Priority scheduling (lower = higher priority) */
    int started;             /* 1 if process has started execution, 0 otherwise */
    int current_queue_level; /* Current queue (0 = Q1, 1 = Q2, 2 = Q3, 3 = Q4) */

    /* --- Analysis fields --- */
    int queue_usage_count[NUM_QUEUES]; /* Times process was dispatched in each queue */
    int total_executions;              /* Total CPU dispatch count */
    int queue_time[NUM_QUEUES];        /* CPU ticks spent executing in each queue */
} Process;

/* Single Gantt chart entry */
typedef struct
{
    int pid;   /* Process ID */
    int start; /* Start tick */
    int end;   /* End tick   */
    int queue; /* Queue level 0-3 */
} GanttEntry;

/* Gantt chart container */
typedef struct
{
    GanttEntry entries[MAX_GANTT];
    int count;
} GanttChart;

/*
 * Scheduler overhead / analysis counters.
 * Identical structure to Classic MLFQ for direct comparison.
 */
typedef struct
{
    int scheduler_decisions;        /* Queue selection + process selection */
    int queue_switches;             /* Demotions from one queue to another */
    int total_context_switches;     /* CPU switched from one process to another */
    int comparison_count;           /* SRTF + Priority comparisons (key hybrid metric) */
    int main_loop_iterations;       /* Iterations of the main scheduling loop */
    int total_busy_time;            /* Total ticks the CPU was executing */
    int queue_cpu_time[NUM_QUEUES]; /* Total CPU ticks consumed per queue */
    GanttChart gantt;               /* Execution timeline */
} SchedulerStats;

#endif /* PROCESS_H */
