#ifndef SCHEDULER_H
#define SCHEDULER_H

#ifdef _WIN32
#include <windows.h>
#define SLEEP_SEC() Sleep(1000)
#else
#include <unistd.h>
#define SLEEP_SEC() sleep(1)
#endif

#define MAX_TASKS 64
#define QUANTUM 2

typedef struct {
    int id, priority, burst_time, rem_time;
    int deadline, arrival_time, completion_time;
    char name[32];
} Task;

typedef struct {
    Task data[MAX_TASKS];
    int size, mode;
} MinHeap;

typedef struct {
    Task data[MAX_TASKS];
    int front, rear, count;
} CircularQueue;

typedef struct HistoryNode {
    Task task;
    struct HistoryNode *next;
} HistoryNode;

void heapifyUp(MinHeap *h, int i);
void heapifyDown(MinHeap *h, int i);
void insertHeap(MinHeap *h, Task t);
Task deleteMin(MinHeap *h);
void enqueue(CircularQueue *q, Task t);
Task dequeue(CircularQueue *q);
void addHistory(HistoryNode **head, HistoryNode **tail, Task t);
void freeHistory(HistoryNode *head);
int loadTasks(const char *filename, Task list[]);
int checkLiveInput(Task *t);
#endif
