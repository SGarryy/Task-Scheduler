# Multi-Level Priority Task Scheduler (C99)

A cycle-by-cycle Multi-Level Queue (MLQ) CPU Task Scheduler written in standard C99 for the BCA Semester III Data Structures & Algorithms PBL project. It ticks once per second (`t = 0, 1, 2...`), routes workloads across three priority tiers backed by distinct data structures, enforces strict top-down preemption, and supports live task injection from a second terminal via file-based IPC (`live_input.txt`).

## Overview

Single-queue schedulers suffer from convoy effects, poor interactive responsiveness, or starvation. This scheduler solves those problems using three isolated priority tiers:

| Tier | Priority Range | Policy | Data Structure | Behavior |
| :--- | :--- | :--- | :--- | :--- |
| **Tier 1: Real-Time** | `9 - 10` | Earliest Deadline First (EDF) | Binary Min-Heap (`deadline`) | Preempts Tiers 2 & 3 immediately |
| **Tier 2: Interactive** | `5 - 8` | Round Robin (`q = 2` ticks) | Circular Queue | Runs when Tier 1 is empty; yields after 2s |
| **Tier 3: Batch** | `1 - 4` | Shortest Remaining Time First (SRTF) | Binary Min-Heap (`rem_time`) | Runs when Tiers 1 & 2 are empty |
| **History Log** | Completed | Sequential Audit Log | Singly Linked List (`head` & `tail`) | Tracks Turnaround & Waiting Time |

## System Architecture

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

## Per-Tick Clock Loop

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

## Compilation

### Windows (MinGW / GCC)
```powershell
gcc -std=c99 -Wall -Wextra scheduler.c -o scheduler.exe
gcc -std=c99 -Wall -Wextra injector.c -o injector.exe
```

### Linux / macOS (POSIX)
```bash
gcc -std=c99 -Wall -Wextra scheduler.c -o scheduler
gcc -std=c99 -Wall -Wextra injector.c -o injector
```

## Dual-Terminal Live Demo

1. **Terminal 1 — Start the Scheduler:**
   ```powershell
   .\scheduler.exe
   ```
   The scheduler loads the 10-task baseline workload from `tasks.txt` and prints compact per-tick execution updates every second.

2. **Terminal 2 — Inject a Live Task Mid-Simulation:**
   Using fast CLI arguments:
   ```powershell
   .\injector.exe 999 EmergencyAlert 10 2 18
   ```
   Or using interactive prompts:
   ```powershell
   .\injector.exe
   ```
   On the next clock tick, Terminal 1 detects `live_input.txt`, prints a live banner, preempts any lower-priority task immediately, and dispatches the injected task.

3. **Clean Exit & Metrics:**
   Once all `tasks.txt` tasks arrive and all queues stay idle for 5 consecutive grace ticks, the scheduler prints the Turnaround Time (`Completion - Arrival`) and Waiting Time (`Turnaround - Burst`) summary table and frees all history nodes before exiting.
