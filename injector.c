#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int id, prio, burst, deadline;
    char name[32];
    FILE *fp;

    if (argc == 6) {
        id = atoi(argv[1]);
        snprintf(name, sizeof(name), "%s", argv[2]);
        prio = atoi(argv[3]);
        burst = atoi(argv[4]);
        deadline = atoi(argv[5]);
    } else if (argc == 1) {
        printf("--- Live Task Injector ---\n");
        printf("Enter Task ID: ");
        if (scanf("%d", &id) != 1) return 1;
        printf("Enter Task Name (no spaces): ");
        if (scanf("%31s", name) != 1) return 1;
        printf("Enter Priority (1-10): ");
        if (scanf("%d", &prio) != 1) return 1;
        printf("Enter Burst Time (sec): ");
        if (scanf("%d", &burst) != 1) return 1;
        printf("Enter Deadline (sec): ");
        if (scanf("%d", &deadline) != 1) return 1;
    } else {
        printf("Usage: %s <id> <name> <priority> <burst> <deadline>\n", argv[0]);
        return 1;
    }

    fp = fopen("live_input.txt", "w");
    if (fp == NULL) {
        printf("Error: could not write live_input.txt\n");
        return 1;
    }

    fprintf(fp, "%d,%s,%d,%d,%d\n", id, name, prio, burst, deadline);
    fclose(fp);
    printf("Injected task [%d] %s (Prio %d, Burst %ds, Deadline %ds)\n",
           id, name, prio, burst, deadline);
    return 0;
}
