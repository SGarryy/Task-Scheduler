# Product Requirements Document (PRD): Multi-Level Priority Task Scheduler

**Course:** Data Structures & Algorithms (BCA Semester III — PBL)  
**Department:** Department of Computer Application, Graphic Era Hill University, Haldwani  
**Supervisor:** Mr. Diwakar Upadhyay  
**Language:** Standard C (C99)  

---

## 1. Overview & Problem Statement
In operating systems, different workloads have conflicting scheduling requirements:
* **Single FIFO Queue:** Causes the **Convoy Effect**, where a long background job blocks urgent real-time tasks.
* **Single Round Robin Queue:** Hurts batch throughput and treats emergency interrupts the same as background jobs.
* **Single SJF / SRTF Queue:** Can starve longer interactive tasks and ignores strict task deadlines.
* **Simulation & Input Bottleneck:** Real CPU bursts finish in microseconds (making queue transitions invisible during evaluation), and standard `scanf()` calls block the clock loop while waiting for keyboard input.

**Solution:** A cycle-by-cycle Multi-Level Queue (MLQ) CPU Task Scheduler in C that ticks at 1-second intervals (`Sleep(1000)` / `sleep(1)`), separates workloads into three priority tiers backed by distinct data structures, and accepts live task injections from a second terminal via non-blocking file IPC.

---

## 2. System Architecture & Flowcharts

### 2.1 High-Level Architecture
```mermaid
flowchart TD
    T[(tasks.txt<br/>Batch Workload)] --> CLK[Ingestion & Master Clock<br/>t = 0, 1, 2... 1s tick]
    INJ[Terminal 2: injector.exe] -->|Writes live_input.txt| CLK

    CLK -->|Priority 9-10| T1[Tier 1: Real-Time<br/>Binary Min-Heap - EDF]
    CLK -->|Priority 5-8| T2[Tier 2: Interactive<br/>Circular Queue - RR q=2]
    CLK -->|Priority 1-4| T3[Tier 3: Batch<br/>Binary Min-Heap - SRTF]

    T1 -->|Preempts T2 & T3| CPU[CPU Dispatcher & Runner<br/>1s execution tick]
    T2 -->|Runs if T1 empty| CPU
    T3 -->|Runs if T1 & T2 empty| CPU

    CPU -.->|Quantum Expired q=2| T2
    CPU -.->|Preempted by Higher Tier| T3
    CPU -->|rem_time == 0| HIST[(Execution History Log<br/>Singly Linked List)]
```

### 2.2 Per-Tick Clock Loop
```mermaid
flowchart LR
    A[Start Tick t] --> B{live_input.txt<br/>exists?}
    B -->|Yes| C[Read, Delete File &<br/>Print Live Banner]
    B -->|No| D[Load tasks.txt<br/>where arrival == t]
    C --> D
    D --> E{Higher Tier<br/>Waiting?}
    E -->|Yes| F[Preempt Running Task<br/>Back to Home Queue]
    E -->|No| G[Dispatch Highest<br/>Priority Task]
    F --> G
    G --> H[Run 1s Tick<br/>rem_time--]
    H --> I{rem_time == 0?}
    I -->|Yes| J[Append to History<br/>Linked List]
    I -->|No| K{Tier 2 &<br/>q_used == 2?}
    K -->|Yes| L[Yield to Rear of<br/>Circular Queue]
    K -->|No| M[Sleep 1s & t++]
    J --> M
    L --> M
```

### 2.3 Three-Tier Scheduling Pipeline
| Tier | Priority Range | Scheduling Policy | Data Structure | Complexity | Behavior |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Tier 1: Real-Time** | 9 – 10 | Earliest Deadline First (EDF) | Binary Min-Heap (1D Array, key: `deadline`) | $O(\log n)$ insert/extract | Preempts Tier 2 and Tier 3 immediately |
| **Tier 2: Interactive** | 5 – 8 | Round Robin ($q = 2$ ticks) | Circular Queue (1D Array) | $O(1)$ enqueue/dequeue | Runs when Tier 1 is empty; yields after 2 ticks |
| **Tier 3: Batch** | 1 – 4 | Preemptive SJF / SRTF | Binary Min-Heap (1D Array, key: `rem_time`) | $O(\log n)$ insert/extract | Runs when Tiers 1 & 2 are empty |
| **Execution History** | Completed | Sequential Audit Log | Singly Linked List (`head` & `tail`) | $O(1)$ append / $O(n)$ print | Stores completion metrics and frees memory on exit |

### 2.4 Preemption & Dispatcher Rules
1. **Strict Top-Down Preemption:** Tier 1 preempts Tier 2 and Tier 3; Tier 2 preempts Tier 3.
2. **State Preservation:** When a running task is preempted, its `rem_time` is preserved and it is re-inserted into its home tier queue.
3. **Time Slicing:** Tier 2 tasks execute for a quantum of $q = 2$ ticks. If unfinished after 2 ticks, the task yields to the rear of the Circular Queue.

---

## 3. Dual-Terminal Live IPC Protocol
To allow live task injection without freezing the scheduler clock or introducing multi-threading race conditions, the system uses two independent executables communicating via `live_input.txt`:

1. **`scheduler.exe` (Terminal 1):**
   * Loads baseline tasks from `tasks.txt`.
   * Advances a discrete master clock (`t = 0, 1, 2, ...`) once per second.
   * At the start of each tick, checks if `live_input.txt` exists. If present, reads the task record, deletes `live_input.txt`, announces the arrival clearly on screen, and routes the task into its tier.
   * Terminates cleanly after all `tasks.txt` entries arrive and all queues remain idle for 5 consecutive grace ticks, printing a summary table of Turnaround Time ($\text{Completion} - \text{Arrival}$) and Waiting Time ($\text{Turnaround} - \text{Burst}$) before freeing all linked list nodes.

2. **`injector.exe` (Terminal 2):**
   * Accepts a new task via command-line arguments (`injector <id> <name> <priority> <burst> <deadline>`) or interactive prompts.
   * Writes the record formatted as `id,name,priority,burst,deadline` to `live_input.txt` and exits immediately.

---

## 4. Baseline Workload (`tasks.txt`)
Format: `id,name,priority,burst_time,deadline,arrival_time`

```text
101,DiskCleanup,2,5,50,0
102,ChromeTab,6,5,35,2
103,LogRotate,3,3,45,3
104,VideoCall,7,4,30,5
105,SensorSync,9,3,15,7
106,IndexFiles,1,6,60,9
107,ShellInput,5,3,40,11
108,Heartbeat,10,2,16,14
109,AutoSave,4,2,55,16
110,AudioStream,8,4,38,18
```

---

## 5. Project Files
* `scheduler.h` — Core data structures (`Task`, `MinHeap`, `CircularQueue`, `HistoryNode`) and function prototypes.
* `scheduler.c` — Clock loop, file ingestion, heap/queue operations, preemption dispatcher, and linked-list metrics report.
* `injector.c` — Standalone CLI producer for live task injection.
* `tasks.txt` — 10-task staggered workload (~40-second simulation runtime).