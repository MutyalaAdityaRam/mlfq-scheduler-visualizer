/*
 * process.h
 * ---------
 * Unified Process structure for the Comparison module.
 * Merges constants from Classic MLFQ and Hybrid MLFQ so both
 * schedulers can compile against the same header.
 */

#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 100
#define NUM_QUEUES 4
#define MAX_GANTT 5000

/* ---- Classic MLFQ queue parameters ---- */
#define Q1_QUANTUM 2 /* Q1: Round Robin time quantum (shared) */
#define Q2_QUANTUM 4 /* Q2: Round Robin time quantum (Classic) */
#define Q3_QUANTUM 8 /* Q3: Round Robin time quantum (Classic) */

/* ---- Hybrid MLFQ queue parameters ---- */
#define Q2_THRESHOLD 8  /* Q2: SRTF max ticks per dispatch (Hybrid) */
#define Q3_THRESHOLD 16 /* Q3: Priority max ticks per dispatch (Hybrid) */
/* Q4: FCFS — runs to completion, no limit (both) */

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
    int priority;            /* For Hybrid Q3 Priority scheduling (lower = higher) */
    int started;             /* 1 if process has started execution, 0 otherwise */
    int current_queue_level; /* Current queue (0 = Q1 .. 3 = Q4) */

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
 * Identical structure for both Classic and Hybrid.
 */
typedef struct
{
    int scheduler_decisions;
    int queue_switches;
    int total_context_switches;
    int comparison_count;
    int main_loop_iterations;
    int total_busy_time;
    int queue_cpu_time[NUM_QUEUES];
    GanttChart gantt;
} SchedulerStats;

#endif /* PROCESS_H */
