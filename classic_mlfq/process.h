/*
 * process.h
 * ---------
 * Unified Process structure for Classic MLFQ Scheduler.
 * Contains all fields needed for scheduling and metric computation.
 */

#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 100
#define NUM_QUEUES 4
#define MAX_GANTT 5000

/* Time quanta for each queue level (Q1..Q4) */
#define Q1_QUANTUM 2
#define Q2_QUANTUM 4
#define Q3_QUANTUM 8
/* Q4 is FCFS — no quantum limit */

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
    int started;             /* 1 if process has started execution, 0 otherwise */
    int current_queue_level; /* Current queue (0 = Q1, 1 = Q2, 2 = Q3, 3 = Q4) */

    /* --- Analysis fields --- */
    int queue_usage_count[NUM_QUEUES]; /* Times process ran in each queue */
    int total_executions;              /* Total CPU dispatch count */
    int queue_time[NUM_QUEUES];        /* CPU ticks spent in each queue */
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
 * Populated by the scheduler, consumed by the metrics module.
 */
typedef struct
{
    int scheduler_decisions;        /* Queue selection + process selection */
    int queue_switches;             /* Demotions from one queue to another */
    int total_context_switches;     /* CPU switched from one process to another */
    int comparison_count;           /* Reserved for future hybrid comparison */
    int main_loop_iterations;       /* Iterations of the main scheduling loop */
    int total_busy_time;            /* Total ticks the CPU was executing */
    int queue_cpu_time[NUM_QUEUES]; /* Total CPU ticks consumed per queue */
    GanttChart gantt;               /* Execution timeline */
} SchedulerStats;

#endif /* PROCESS_H */
