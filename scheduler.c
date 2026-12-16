#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

static int heapKey(MinHeap *h, int idx) {
    return (h->mode == 1) ? h->data[idx].deadline : h->data[idx].rem_time;
}

void heapifyUp(MinHeap *h, int i) {
    int p = (i - 1) / 2;
    while (i > 0 && heapKey(h, i) < heapKey(h, p)) {
        Task tmp = h->data[i]; h->data[i] = h->data[p]; h->data[p] = tmp;
        i = p; p = (i - 1) / 2;
    }
}

void heapifyDown(MinHeap *h, int i) {
    while (1) {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < h->size && heapKey(h, l) < heapKey(h, smallest)) smallest = l;
        if (r < h->size && heapKey(h, r) < heapKey(h, smallest)) smallest = r;
        if (smallest == i) break;
        Task tmp = h->data[i]; h->data[i] = h->data[smallest]; h->data[smallest] = tmp;
        i = smallest;
    }
}

void insertHeap(MinHeap *h, Task t) {
    if (h->size >= MAX_TASKS) return;
    h->data[h->size] = t;
    heapifyUp(h, h->size); // bubble up min-heap
    h->size++;
}

Task deleteMin(MinHeap *h) {
    Task top = h->data[0];
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        heapifyDown(h, 0);
    }
    return top;
}

void enqueue(CircularQueue *q, Task t) {
    if (q->count == MAX_TASKS) return;
    if (q->count == 0) {
        q->front = 0;
        q->rear = 0;
    } else {
        q->rear = (q->rear + 1) % MAX_TASKS;
    }
    q->data[q->rear] = t;
    q->count++;
}

Task dequeue(CircularQueue *q) {
    Task item = q->data[q->front];
    if (q->count == 0) return item;
    if (q->count == 1) {
        q->front = 0;
        q->rear = -1;
    } else {
        q->front = (q->front + 1) % MAX_TASKS;
    }
    q->count--;
    return item;
}

void addHistory(HistoryNode **head, HistoryNode **tail, Task t) {
    HistoryNode *newNode = (HistoryNode *)malloc(sizeof(HistoryNode));
    if (newNode == NULL) return;
    newNode->task = t;
    newNode->next = NULL;

    // append in O(1) using tail pointer
    if (*head == NULL) {
        *head = newNode;
        *tail = newNode;
    } else {
        (*tail)->next = newNode;
        *tail = newNode;
    }
}

void freeHistory(HistoryNode *head) {
    HistoryNode *curr = head;
    while (curr != NULL) {
        HistoryNode *nextNode = curr->next;
        free(curr);
        curr = nextNode;
    }
}

int loadTasks(const char *filename, Task list[]) {
    FILE *fp = fopen(filename, "r");
    char line[128];
    int count = 0;
    if (fp == NULL) {
        printf("Could not open %s\n", filename);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL && count < MAX_TASKS) {
        Task t;
        if (sscanf(line, "%d,%31[^,],%d,%d,%d,%d", &t.id, t.name, &t.priority,
                   &t.burst_time, &t.deadline, &t.arrival_time) == 6) {
            t.rem_time = t.burst_time;
            t.completion_time = 0;
            list[count++] = t;
        }
    }
    fclose(fp);
    return count;
}

int checkLiveInput(Task *t) {
    FILE *fp = fopen("live_input.txt", "r");
    char line[128];
    int found = 0;
    if (fp == NULL) return 0; // check live input file

    if (fgets(line, sizeof(line), fp) != NULL &&
        sscanf(line, "%d,%31[^,],%d,%d,%d", &t->id, t->name, &t->priority,
               &t->burst_time, &t->deadline) == 5) {
        t->rem_time = t->burst_time;
        t->completion_time = 0;
        found = 1;
    }
    fclose(fp);
    remove("live_input.txt");
    return found;
}

static void routeTask(Task t, MinHeap *t1, CircularQueue *t2, MinHeap *t3) {
    if (t.priority >= 9) insertHeap(t1, t);
    else if (t.priority >= 5) enqueue(t2, t);
    else insertHeap(t3, t);
}

int main(void) {
    Task tasks[MAX_TASKS], current, liveTask;
    MinHeap t1, t3;
    CircularQueue t2;
    HistoryNode *histHead = NULL, *histTail = NULL, *curr;
    int totalTasks, arrived = 0, t = 0, graceTicks = 0;
    int hasRunning = 0, curTier = 0, qUsed = 0, i, doneCount = 0;
    double totalTat = 0, totalWt = 0;

    t1.size = 0; t1.mode = 1;
    t2.front = 0; t2.rear = -1; t2.count = 0;
    t3.size = 0; t3.mode = 3;

    totalTasks = loadTasks("tasks.txt", tasks);
    printf("Loaded %d tasks from tasks.txt. Starting clock...\n", totalTasks);

    while (1) {
        if (checkLiveInput(&liveTask)) {
            liveTask.arrival_time = t;
            printf("==================================================\n");
            printf(">>> NEW TASK ADDED LIVE: [%d] %s (Prio %d, Burst %ds) <<<\n",
                   liveTask.id, liveTask.name, liveTask.priority, liveTask.burst_time);
            printf("==================================================\n");
            routeTask(liveTask, &t1, &t2, &t3);
        }

        for (i = 0; i < totalTasks; i++) {
            if (tasks[i].arrival_time == t) {
                routeTask(tasks[i], &t1, &t2, &t3);
                arrived++;
            }
        }

        if (hasRunning) {
            int preempt = 0;
            if (curTier > 1 && t1.size > 0) preempt = 1;
            else if (curTier == 3 && t2.count > 0) preempt = 1;
            else if (curTier == 1 && t1.size > 0 && t1.data[0].deadline < current.deadline) preempt = 1;
            else if (curTier == 3 && t3.size > 0 && t3.data[0].rem_time < current.rem_time) preempt = 1;

            if (preempt) {
                printf("[t=%02d] PREEMPT: [%d] %s (Tier %d, Rem %ds) back to queue\n",
                       t, current.id, current.name, curTier, current.rem_time);
                routeTask(current, &t1, &t2, &t3);
                hasRunning = 0;
                qUsed = 0;
            }
        }

        if (!hasRunning) {
            if (t1.size > 0) { current = deleteMin(&t1); curTier = 1; hasRunning = 1; qUsed = 0; }
            else if (t2.count > 0) { current = dequeue(&t2); curTier = 2; hasRunning = 1; qUsed = 0; }
            else if (t3.size > 0) { current = deleteMin(&t3); curTier = 3; hasRunning = 1; qUsed = 0; }
        }

        if (hasRunning) {
            graceTicks = 0;
            current.rem_time--;
            qUsed++;
            printf("[t=%02d] Running [%d] %-12s | Tier %d | Rem: %ds\n",
                   t, current.id, current.name, curTier, current.rem_time);

            if (current.rem_time == 0) {
                current.completion_time = t + 1;
                addHistory(&histHead, &histTail, current);
                printf("       -> Completed [%d] %s at t=%d | Queues T1:%d T2:%d T3:%d\n",
                       current.id, current.name, current.completion_time, t1.size, t2.count, t3.size);
                hasRunning = 0; qUsed = 0;
            } else if (curTier == 2 && qUsed == QUANTUM) {
                enqueue(&t2, current);
                printf("       -> Quantum expired (q=%d), yielding | Queues T1:%d T2:%d T3:%d\n",
                       QUANTUM, t1.size, t2.count, t3.size);
                hasRunning = 0; qUsed = 0;
            } else {
                printf("       -> Queues T1(EDF):%d | T2(RR):%d | T3(SRTF):%d\n",
                       t1.size, t2.count, t3.size);
            }
        } else {
            graceTicks = (arrived == totalTasks && t1.size == 0 && t2.count == 0 && t3.size == 0) ? graceTicks + 1 : 0;
            printf("[t=%02d] CPU IDLE (grace %d/5) | Queues T1:%d T2:%d T3:%d\n",
                   t, graceTicks, t1.size, t2.count, t3.size);
            if (graceTicks >= 5) break;
        }

        SLEEP_SEC();
        t++;
    }

    printf("\n=== Execution Summary ===\n");
    printf("%-4s %-13s %-4s %-5s %-5s %-5s %-5s %-5s\n", "ID", "Name", "Prio", "Arr", "Burst", "Comp", "TAT", "WT");
    for (curr = histHead; curr != NULL; curr = curr->next) {
        Task tk = curr->task;
        int tat = tk.completion_time - tk.arrival_time;
        int wt = tat - tk.burst_time;
        totalTat += tat; totalWt += wt; doneCount++;
        printf("%-4d %-13s %-4d %-5d %-5d %-5d %-5d %-5d\n",
               tk.id, tk.name, tk.priority, tk.arrival_time, tk.burst_time, tk.completion_time, tat, wt);
    }

    if (doneCount > 0)
        printf("Average Turnaround Time: %.2fs | Average Waiting Time: %.2fs\n", totalTat / doneCount, totalWt / doneCount);

    freeHistory(histHead);
    return 0;
}
