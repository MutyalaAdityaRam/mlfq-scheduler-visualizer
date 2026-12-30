# MLFQ Scheduler Visualizer with AI-Based Scheduling

A full-stack CPU scheduling project that combines classic operating systems algorithms with modern AI-based decision making, presented through an interactive visual web interface.

## 1. Project Overview

### What is MLFQ scheduling?
Multi-Level Feedback Queue (MLFQ) is a CPU scheduling strategy that uses multiple queues with different priorities and time quanta. Processes move between queues based on their behavior (for example, how much CPU they consume), which helps balance responsiveness and throughput.

### Purpose of this project
This project is designed to:
- Implement and compare multiple scheduling strategies.
- Make scheduling behavior easy to understand through visualization.
- Show how learning-based approaches (RL) can be integrated with traditional OS schedulers.

### Problem it solves
Raw scheduling logs are hard to interpret for students and evaluators. This system provides a structured and visual way to:
- Run controlled scheduling experiments.
- Compare algorithm quality using clear metrics.
- Observe queue behavior and execution timelines.

### Why visualization is important
Visualization helps users quickly understand:
- Which process ran when.
- How queue transitions happened.
- Why one scheduler outperformed another.

This project includes:
- Classic MLFQ
- Hybrid MLFQ
- Reinforcement Learning-based Scheduler
- Comparison system
- Interactive web visualization

## 2. Features
- Java 17+ (project currently configured for Java 22)
- Maven
- Node.js + npm

### Install dependencies
Follow these steps to verify and install the required tools and then install project dependencies.

1) Verify tools are installed

- Check Java:

```
java -version
```

- Check Maven:

```
mvn -v
```

- Check Node / npm:

```
node -v
npm -v
```

2) Installing (links and package managers vary by OS)

- Windows (recommended):
  - Use the official installers from the vendors or package managers like `winget` / `chocolatey`.
  - Example (PowerShell + winget):

```
winget install --id EclipseAdoptium.Temurin.17 -e
winget install --id Apache.Maven -e
winget install --id OpenJS.NodeJS -e
```

- macOS (Homebrew):

```
brew install openjdk@17 maven node
```

- Linux (apt example for Debian/Ubuntu):

```
sudo apt update
sudo apt install openjdk-17-jdk maven nodejs npm
```

3) Install project dependencies and build

- Backend (download dependencies / build):

```
cd mlfq_visualizer/backend
mvn clean package
```

- Frontend (install npm packages):

```
cd ../frontend
npm install
```

After these steps, you can run the backend and frontend as described below.

- Classic scheduler execution
- Hybrid scheduler execution
- AI Mode (RL scheduler)
- Compare (Classic vs Hybrid)
- Compare All (Classic vs Hybrid vs RL)
- Gantt chart visualization
- Detailed analytics (queue usage, overhead, context switches, decisions)
- Interactive graphs for core performance metrics

## 3. Tech Stack

### Frontend
- React
- HTML/CSS/JavaScript
- Recharts (graphing and metric visualization)

### Backend
- Java (Spring Boot)
- REST APIs

### Core Logic
- C (original algorithm implementations and experiments)
- Java (converted and integrated scheduler logic for web runtime)

### AI Component
- Q-learning (tabular Reinforcement Learning)

## 4. Project Structure

```text
project/
├─ classic_mlfq/                # C implementation of classic MLFQ
│  ├─ main.c
│  ├─ scheduler.c
│  ├─ queue.c
│  └─ metrics.c
├─ hybrid_mlfq/                 # C implementation of hybrid MLFQ
│  ├─ main.c
│  ├─ scheduler.c
│  ├─ queue.c
│  └─ metrics.c
├─ compare/                     # C-based classic vs hybrid comparison utilities
├─ mlfq_visualizer/
│  ├─ backend/
│  │  └─ src/main/java/com/mlfq/visualizer/
│  │     ├─ controller/         # REST API endpoints
│  │     ├─ model/              # Shared data models (Process, Gantt entries)
│  │     ├─ scheduler/          # Classic, Hybrid, and RL scheduler logic
│  │     └─ service/            # Execution orchestration and comparison assembly
│  └─ frontend/
│     └─ src/
│        ├─ components/         # UI building blocks (hero, chart, background)
│        ├─ App.jsx             # Main application layout and flow
│        └─ index.css           # Styling
└─ README.md
```

### Folder purpose summary
- `classic_mlfq/`, `hybrid_mlfq/`, `compare/`: Original C experimentation and baseline logic.
- `mlfq_visualizer/backend/`: API and runtime scheduler engine in Java.
- `mlfq_visualizer/frontend/`: Interactive visualization and control panel for simulation.

## 5. How to Run the Project

### Prerequisites
- Java 17+ (project currently configured for Java 22)
- Maven
- Node.js + npm

### Backend (Spring Boot)
1. Open terminal.
2. Navigate to backend:

```bash
cd mlfq_visualizer/backend
```

3. Run server:

```bash
mvn spring-boot:run
```

4. Backend runs at:
- `http://localhost:8080`

### Frontend (React + Vite)
1. Open a second terminal.
2. Navigate to frontend:

```bash
cd mlfq_visualizer/frontend
```

3. Install dependencies:

```bash
npm install
```

4. Start frontend:

```bash
npm run dev
```

5. Open browser:
- `http://localhost:5500`

### Frontend-backend connection
- Frontend uses Vite proxy (`/run`) to connect to backend at `http://localhost:8080`.

## 6. How to Use the Application

1. Enter number of processes.
2. Choose input mode:
- Manual entry
- Random generation
3. Select execution mode:
- Classic
- Hybrid
- Compare
- AI Mode (RL)
4. Observe results in:
- Process tables
- Performance graphs
- Gantt chart timeline
- Queue/overhead analytics

### Input Types Supported

The application supports multiple ways to provide process data, so you can test different scenarios easily.

#### 1) Manual Input (Step-by-Step)
- You first choose the total number of processes.
- Then you enter each process one by one.
- For each process, you provide:
  - `arrivalTime`
  - `burstTime`
  - `priority`
- Best for viva/demo cases where you want full control of values.

#### 2) Random Input
- You set limits such as:
  - Number of processes
  - Max arrival time
  - Max burst time
  - Max priority
- The system auto-generates a workload within those ranges.
- Best for stress testing and repeated comparisons.

#### 3) Batch-Wise Input (API Style)
- A full list of processes can be sent in one request body (JSON array).
- Each array item represents one process object.
- Best for automated testing, repeated experiments, and scripted evaluation.

Example batch payload:

```json
[
  { "pid": 1, "arrivalTime": 0, "burstTime": 5, "priority": 2 },
  { "pid": 2, "arrivalTime": 1, "burstTime": 3, "priority": 1 },
  { "pid": 3, "arrivalTime": 2, "burstTime": 8, "priority": 4 }
]
```

### Outputs You Get in Each Mode

#### Common outputs (all modes)
- Generated workload table (input processes used for run)
- Process result table (completion, waiting, turnaround, response, queue level)
- Scheduler metrics summary
- Gantt chart timeline
- Graph panel (waiting, turnaround, CPU utilization)

#### Classic Mode Output
- Classic MLFQ process table and metrics
- Queue behavior according to RR/RR/RR/FCFS
- Overhead details:
  - Scheduler decisions
  - Context switches
  - Queue demotions
  - CPU utilization

#### Hybrid Mode Output
- Hybrid MLFQ process table and metrics
- Queue behavior according to RR/SRTF/Priority/FCFS
- Overhead details including comparisons used in decision logic

#### Compare Mode (Classic vs Hybrid)
- Side-by-side result blocks for Classic and Hybrid
- Comparison table with both values for each metric
- Dual Gantt view (one chart per scheduler)
- Comparative graph bars for core metrics

#### AI Mode: RL Scheduler
- RL-only process table and metrics
- RL queue-selection behavior based on learned policy
- Gantt chart and analytics similar to other single modes
- Policy variant support:
  - Trained RL
  - Random Policy

#### AI Mode: Compare All (Classic vs Hybrid vs RL)
- Three-way comparison table:
  - Classic
  - Hybrid
  - RL
- Three-way graph bars for waiting, turnaround, and CPU utilization
- Multi-panel process outputs and Gantt charts for all three models
- Best for final evaluation and viva conclusion discussion

## 7. Scheduler Logic Explanation

### Classic MLFQ
- Uses multiple queues with fixed priority levels.
- Uses fixed time quantum in higher queues.
- Round Robin in upper queues and FCFS in last queue.
- Processes are demoted when they consume their quantum.

### Hybrid MLFQ
- `Q1`: Round Robin
- `Q2`: SRTF (Shortest Remaining Time First)
- `Q3`: Priority scheduling
- `Q4`: FCFS
- Designed to improve average waiting/turnaround by mixing policies.

### RL Scheduler
- Uses Q-learning to decide which queue to run next.
- Makes decisions based on observed system state.
- Learns from rewards and penalties over many training episodes.
- Reuses learned policy during runtime inference.

## Detailed Working of MLFQ Schedulers

### Classic MLFQ - Full Explanation

#### Overall idea
- MLFQ uses multiple queues with different priorities.
- Every new process enters the highest-priority queue first.
- CPU scheduling depends on the queue level where the process currently exists.
- Processes move between queues based on their CPU usage behavior.

#### Queue structure

##### Q1 (Highest Priority)
- Algorithm: Round Robin
- Time quantum: small (for example, 2)
- Handles short and interactive processes quickly.
- If process is not finished in its quantum, it is demoted to Q2.

##### Q2
- Algorithm: Round Robin
- Time quantum: larger than Q1 (for example, 4)
- Handles medium-length processes.
- If process is not finished, it is demoted to Q3.

##### Q3
- Algorithm: Round Robin
- Time quantum: larger again (for example, 8)
- Handles longer-running processes.
- If process is not finished, it is demoted to Q4.

##### Q4 (Lowest Priority)
- Algorithm: FCFS (First Come First Serve)
- No time slicing.
- Handles long CPU-bound processes that have already used multiple quantums.

#### Overall flow (step-by-step)
1. All processes start in Q1.
2. Scheduler always selects the highest non-empty queue.
3. Process runs using that queue's algorithm.
4. If process consumes full quantum, it is demoted to the next queue.
5. If process completes, it is removed from the system.
6. Lower queues run only when all higher queues are empty.

#### Key idea
- Short jobs finish early in high-priority queues.
- Long jobs gradually move down to lower queues.
- This gives both responsiveness and fairness.

### Hybrid MLFQ - Full Explanation

Hybrid MLFQ improves Classic MLFQ by using different scheduling algorithms in different queues, instead of using Round Robin for most queues.

#### Queue structure

##### Q1
- Algorithm: Round Robin
- Quantum: small (for example, 2)
- Handles new and short processes quickly.
- Improves initial response time.

##### Q2
- Algorithm: SRTF (Shortest Remaining Time First)
- Chooses the process with the smallest remaining burst time.
- Helps reduce waiting time for medium jobs.
- Usually more efficient than plain RR in this layer.

##### Q3
- Algorithm: Priority Scheduling
- Runs processes based on priority value.
- Lower numeric value means higher priority.
- Useful when process importance should affect scheduling.

##### Q4
- Algorithm: FCFS
- Final queue for long-running leftovers.
- No preemption.
- Provides simple completion path for remaining CPU-bound tasks.

#### Overall flow
1. All processes start in Q1.
2. If not completed in Q1, process moves to Q2.
3. Q2 applies SRTF and picks shortest remaining jobs first.
4. If still not completed, process moves to Q3.
5. Q3 schedules based on priority.
6. Any remaining process moves to Q4 (FCFS).
7. Scheduler always prefers higher-priority non-empty queues.

#### Key improvements over Classic
- SRTF in Q2 can reduce average waiting time.
- Priority in Q3 can better handle important processes.
- Decision logic is more optimized for mixed workloads.
- In many workloads, it gives better average performance.

### Comparison Summary

#### Classic MLFQ
- Simple to understand and implement.
- Uses Round Robin in upper queues and FCFS in final queue.
- Usually less optimized for mixed process patterns.

#### Hybrid MLFQ
- Uses multiple algorithms across queues.
- More efficient for varied workloads.
- Often achieves lower waiting and turnaround time.

## 8. RL Model Explanation

The RL scheduler follows a simple learning loop:
- **State**: queue sizes and workload indicators (burst/waiting information after discretization).
- **Action**: choose one of the available queues (`Q1` to `Q4`).
- **Reward**: encourages lower waiting/response delays and rewards completion.
- **Training**: runs on simulated random workloads before runtime use.
- **Policy reuse**: learned Q-table is stored and loaded (`policy.json`) for inference.

Important note:
- RL may not always outperform Hybrid but demonstrates adaptive behavior.

## 9. Analysis and Comparison

### How comparison works
- Same workload is cloned and executed by each scheduler.
- Results are aggregated in comparison tables and graphs.

### Metrics used
- Average Waiting Time
- Average Turnaround Time
- Average Response Time
- CPU Utilization
- Scheduler Overhead (decisions, context switches, comparisons/checks)

### Typical observations
- Hybrid often performs best in this setup.
- RL adapts and improves with tuning/training quality.
- Classic serves as baseline behavior.

## 10. File Explanation (Important)

### Backend
- `backend/src/main/java/com/mlfq/visualizer/model/Process.java`
  - Process data structure and runtime fields.
- `backend/src/main/java/com/mlfq/visualizer/scheduler/ClassicMLFQ.java`
  - Classic MLFQ implementation.
- `backend/src/main/java/com/mlfq/visualizer/scheduler/HybridMLFQ.java`
  - Hybrid scheduler implementation.
- `backend/src/main/java/com/mlfq/visualizer/scheduler/RlMLFQ.java`
  - RL scheduler runtime logic (equivalent role to an `RLScheduler`).
- `backend/src/main/java/com/mlfq/visualizer/scheduler/RlPolicyTrainer.java`
  - RL training loop, state encoding, reward strategy.
- `backend/src/main/java/com/mlfq/visualizer/service/SchedulerService.java`
  - Scheduler execution and comparison orchestration.
- `backend/src/main/java/com/mlfq/visualizer/controller/SchedulerController.java`
  - REST endpoints (`/run/classic`, `/run/hybrid`, `/run/compare`, `/run/rl`, `/run/compare-all`).

### Frontend
- `frontend/src/App.jsx`
  - Main app layout, mode selection, API calls, dashboard composition.
- `frontend/src/components/HeroSection.jsx`
  - Landing and top control section.
- `frontend/src/components/GanttChart.jsx`
  - Gantt chart visualization.
- `frontend/src/components/AnimatedBackground.jsx`
  - Visual background effects.
- Graph rendering
  - Implemented using Recharts within `App.jsx` panels.

### C Code
- `classic_mlfq/main.c` (plus scheduler/queue/metrics files)
  - Base classic logic and experimentation.
- `hybrid_mlfq/main.c` (plus scheduler/queue/metrics files)
  - Hybrid queue-policy behavior in C.

## 11. Future Improvements

- Deep Reinforcement Learning (DQN/PPO variants)
- Better RL state representation (more runtime context)
- Real-time scheduling playback simulation
- Cloud deployment (containerized backend + hosted frontend)

## 12. Conclusion

This project demonstrates a practical comparison between:
- Rule-based scheduling (Classic, Hybrid)
- Learning-based scheduling (RL)

It highlights the trade-off between:
- Strong handcrafted heuristics (often faster to optimize)
- Adaptive learning systems (flexible but sensitive to state/reward design)

The result is an educational and evaluative platform for understanding scheduling deeply, visually, and experimentally.

## 13. Authors

- **M ADITYA RAM** - adityaram.mutyala@gmail.com
- **K NEHA LAKSHMI** - nehalajio@gmail.com
- **P SAI MAHESH** - saimaheshponugoti@gmail.com
