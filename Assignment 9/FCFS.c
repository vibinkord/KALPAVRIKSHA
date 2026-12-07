
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 100
#define MAX_KILL_EVENTS 1000

typedef enum {
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct PCB {
    int pid;
    char name[50];

    int burstTime;
    int remainingTime;
    int executedTime;

    int ioStartTime;
    int ioDuration;
    int ioRemaining;
    int ioCompleted;
    int actualIOTime;

    int arrivalTime;
    int completionTime;
    int turnaroundTime;
    int waitingTime;

    int isKilled;

    ProcessState state;
} PCB;

typedef struct HashNode {
    int key;
    PCB *process;
    struct HashNode *next;
} HashNode;

HashNode *hashTable[SIZE] = {NULL};

typedef struct QueueNode {
    PCB *process;
    struct QueueNode *next;
} QueueNode;

typedef struct Queue {
    QueueNode *front;
    QueueNode *rear;
} Queue;

typedef struct KillEvent {
    int pid;
    int killTime;
    int processed;
} KillEvent;

KillEvent killEvents[MAX_KILL_EVENTS];

int killEventCount = 0;

Queue readyQueue = {NULL, NULL};
Queue waitingQueue = {NULL, NULL};
Queue terminatedQueue = {NULL, NULL};

PCB *runningProcess = NULL;

int currentTime = 0;

PCB *createProcess(const char *name, int pid,
                   int burstTime, int ioStartTime,
                   int ioDuration) {

    PCB *process = malloc(sizeof(PCB));

    if (process == NULL) {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    snprintf(process->name, sizeof(process->name),
             "%s", name);

    process->pid = pid;

    process->burstTime = burstTime;
    process->remainingTime = burstTime;
    process->executedTime = 0;

    process->ioStartTime = ioStartTime;
    process->ioDuration = ioDuration;
    process->ioRemaining = ioDuration;
    process->ioCompleted = (ioDuration == 0);
    process->actualIOTime = 0;

    process->arrivalTime = 0;
    process->completionTime = -1;
    process->turnaroundTime = 0;
    process->waitingTime = 0;

    process->isKilled = 0;
    process->state = READY;

    return process;
}

QueueNode *CreateNode(PCB *process) {

    QueueNode *newNode = malloc(sizeof(QueueNode));

    if (newNode == NULL) {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    newNode->process = process;
    newNode->next = NULL;

    return newNode;
}

void enqueue(Queue *q, PCB *process) {

    QueueNode *newNode = CreateNode(process);

    if (q->rear == NULL) {
        q->front = newNode;
        q->rear = newNode;
    } else {
        q->rear->next = newNode;
        q->rear = newNode;
    }
}

PCB *dequeue(Queue *q) {

    if (q->front == NULL) {
        return NULL;
    }

    QueueNode *temp = q->front;

    PCB *process = temp->process;

    q->front = q->front->next;

    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);

    return process;
}

PCB *removeByPID(Queue *q, int pid) {

    if (q->front == NULL) {
        return NULL;
    }

    if (q->front->process->pid == pid) {
        return dequeue(q);
    }

    QueueNode *prev = q->front;
    QueueNode *curr = q->front->next;

    while (curr != NULL) {

        if (curr->process->pid == pid) {

            PCB *process = curr->process;

            prev->next = curr->next;

            if (curr == q->rear) {
                q->rear = prev;
            }

            free(curr);

            return process;
        }

        prev = curr;
        curr = curr->next;
    }

    return NULL;
}

void displayQueue(Queue *q) {

    QueueNode *temp = q->front;

    while (temp != NULL) {

        printf("[%d - %s] -> ",
               temp->process->pid,
               temp->process->name);

        temp = temp->next;
    }

    printf("NULL\n");
}

void freeQueue(Queue *q) {

    while (q->front != NULL) {
        dequeue(q);
    }
}

int hash(int pid) {
    return ((pid % SIZE) + SIZE) % SIZE;
}

HashNode *createHashNode(PCB *process) {

    HashNode *newNode = malloc(sizeof(HashNode));

    if (newNode == NULL) {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    newNode->key = process->pid;
    newNode->process = process;
    newNode->next = NULL;

    return newNode;
}

void inserttoHash(PCB *process) {

    int idx = hash(process->pid);

    HashNode *newNode = createHashNode(process);

    newNode->next = hashTable[idx];

    hashTable[idx] = newNode;
}

PCB *searchHash(int pid) {

    int idx = hash(pid);

    HashNode *temp = hashTable[idx];

    while (temp != NULL) {

        if (temp->key == pid) {
            return temp->process;
        }

        temp = temp->next;
    }

    return NULL;
}

void displayHashMap(void) {

    printf("\n========== HASH MAP ==========\n");

    for (int i = 0; i < SIZE; i++) {

        HashNode *temp = hashTable[i];

        if (temp != NULL) {

            printf("Index %d: ", i);

            while (temp != NULL) {

                printf("[%d - %s] -> ",
                       temp->key,
                       temp->process->name);

                temp = temp->next;
            }

            printf("NULL\n");
        }
    }
}

void freeHashMap(void) {

    for (int i = 0; i < SIZE; i++) {

        HashNode *temp = hashTable[i];

        while (temp != NULL) {

            HashNode *toFree = temp;

            temp = temp->next;

            free(toFree->process);
            free(toFree);
        }

        hashTable[i] = NULL;
    }
}

void addProcess(const char *name, int pid,
                int burstTime, int ioStartTime,
                int ioDuration) {

    if (pid <= 0 || burstTime <= 0) {
        printf("Invalid PID or burst time.\n");
        return;
    }

    if (ioDuration < 0 || ioStartTime < 0) {
        printf("Invalid I/O parameters.\n");
        return;
    }

    if (ioDuration > 0 &&
        (ioStartTime == 0 || ioStartTime >= burstTime)) {

        printf("Invalid I/O parameters for PID %d\n",
               pid);

        return;
    }

    if (searchHash(pid) != NULL) {

        printf("Process with PID %d already exists.\n",
               pid);

        return;
    }

    PCB *newProcess = createProcess(
        name,
        pid,
        burstTime,
        ioStartTime,
        ioDuration
    );

    inserttoHash(newProcess);

    enqueue(&readyQueue, newProcess);

    printf("[Time %d] Created: %s (PID %d)\n",
           currentTime, name, pid);
}

void dispatchProcess(void) {

    if (runningProcess != NULL) {
        return;
    }

    if (readyQueue.front == NULL) {
        return;
    }

    runningProcess = dequeue(&readyQueue);

    runningProcess->state = RUNNING;

    printf("[Time %d] Dispatched: %s (PID %d)\n",
           currentTime,
           runningProcess->name,
           runningProcess->pid);
}

void executeCPU(void) {

    if (runningProcess == NULL) {

        printf("[Time %d] CPU is IDLE\n",
               currentTime);

        return;
    }

    if (runningProcess->remainingTime > 0) {

        runningProcess->remainingTime--;
        runningProcess->executedTime++;

        printf(
            "[Time %d] Executing: %s (PID %d)"
            " | Executed: %d | Remaining: %d\n",
            currentTime,
            runningProcess->name,
            runningProcess->pid,
            runningProcess->executedTime,
            runningProcess->remainingTime
        );
    }
}

void terminateProcess(PCB *process,
                      int completionTime,
                      int isKilled) {

    if (process == NULL ||
        process->state == TERMINATED) {

        return;
    }

    process->state = TERMINATED;

    process->isKilled = isKilled;

    process->completionTime = completionTime;

    process->turnaroundTime =
        process->completionTime -
        process->arrivalTime;

    process->waitingTime =
        process->turnaroundTime -
        process->executedTime -
        process->actualIOTime;

    enqueue(&terminatedQueue, process);

    if (runningProcess == process) {
        runningProcess = NULL;
    }

    printf("[Time %d] %s: %s (PID %d)\n",
           completionTime,
           isKilled ? "KILLED" : "COMPLETED",
           process->name,
           process->pid);
}

void moveToWaiting(void) {

    if (runningProcess == NULL) {
        return;
    }

    runningProcess->state = WAITING;

    enqueue(&waitingQueue, runningProcess);

    printf(
        "[Time %d] I/O started: %s (PID %d)"
        " | Duration: %d\n",
        currentTime + 1,
        runningProcess->name,
        runningProcess->pid,
        runningProcess->ioRemaining
    );

    runningProcess = NULL;
}

void processIO(void) {

    QueueNode *curr = waitingQueue.front;
    QueueNode *prev = NULL;

    while (curr != NULL) {

        PCB *process = curr->process;

        QueueNode *next = curr->next;

        if (process->ioRemaining > 0) {

            process->ioRemaining--;
            process->actualIOTime++;

            printf(
                "[Time %d] I/O executing: %s (PID %d)"
                " | I/O Remaining: %d\n",
                currentTime,
                process->name,
                process->pid,
                process->ioRemaining
            );
        }

        if (process->ioRemaining == 0) {

            process->ioCompleted = 1;
            process->state = READY;

            if (prev == NULL) {
                waitingQueue.front = next;
            } else {
                prev->next = next;
            }

            if (curr == waitingQueue.rear) {
                waitingQueue.rear = prev;
            }

            free(curr);

            enqueue(&readyQueue, process);

            printf(
                "[Time %d] I/O completed: %s (PID %d)"
                " -> READY\n",
                currentTime + 1,
                process->name,
                process->pid
            );

        } else {

            prev = curr;
        }

        curr = next;
    }
}

void checkRunningProcess(void) {

    if (runningProcess == NULL) {
        return;
    }

    if (runningProcess->remainingTime == 0) {

        terminateProcess(
            runningProcess,
            currentTime + 1,
            0
        );

        return;
    }

    if (!runningProcess->ioCompleted &&
        runningProcess->ioDuration > 0 &&
        runningProcess->executedTime ==
        runningProcess->ioStartTime) {

        moveToWaiting();
    }
}

void killProcess(int pid) {

    PCB *process = searchHash(pid);

    if (process == NULL) {

        printf(
            "[Time %d] KILL failed: PID %d not found\n",
            currentTime, pid
        );

        return;
    }

    if (process->state == TERMINATED) {

        printf(
            "[Time %d] KILL ignored:"
            " PID %d already terminated\n",
            currentTime, pid
        );

        return;
    }

    switch (process->state) {

        case READY:
            removeByPID(&readyQueue, pid);
            break;

        case WAITING:
            removeByPID(&waitingQueue, pid);
            break;

        case RUNNING:
            break;

        default:
            return;
    }

    terminateProcess(process, currentTime, 1);
}

void addKillEvent(int pid, int killTime) {

    if (pid <= 0 || killTime < 0) {

        printf("Invalid KILL event.\n");
        return;
    }

    if (killEventCount >= MAX_KILL_EVENTS) {

        printf("Maximum KILL events reached.\n");
        return;
    }

    killEvents[killEventCount].pid = pid;

    killEvents[killEventCount].killTime = killTime;

    killEvents[killEventCount].processed = 0;

    killEventCount++;
}

void handleKillEvents(void) {

    for (int i = 0; i < killEventCount; i++) {

        if (!killEvents[i].processed &&
            killEvents[i].killTime == currentTime) {

            killProcess(killEvents[i].pid);

            killEvents[i].processed = 1;
        }
    }
}

int hasActiveProcesses(void) {

    return runningProcess != NULL ||
           readyQueue.front != NULL ||
           waitingQueue.front != NULL;
}

void displaySystemState(void) {

    printf("\n========== TIME %d ==========\n",
           currentTime);

    printf("CPU: ");

    if (runningProcess != NULL) {

        printf("%s (PID %d)\n",
               runningProcess->name,
               runningProcess->pid);

    } else {
        printf("IDLE\n");
    }

    printf("Ready Queue      : ");
    displayQueue(&readyQueue);

    printf("Waiting Queue    : ");
    displayQueue(&waitingQueue);

    printf("Terminated Queue : ");
    displayQueue(&terminatedQueue);

    printf("============================\n");
}

void runScheduler(void) {

    printf("\n========== SIMULATION STARTED ==========\n");

    while (hasActiveProcesses()) {

        handleKillEvents();

        if (!hasActiveProcesses()) {
            break;
        }

        dispatchProcess();

        displaySystemState();

        executeCPU();

        processIO();

        checkRunningProcess();

        currentTime++;
    }

    printf(
        "\n========== SIMULATION COMPLETED ==========\n"
    );

    printf("Total simulation time: %d units\n",
           currentTime);
}

void displayStatistics(void) {

    QueueNode *temp = terminatedQueue.front;

    int processCount = 0;
    int completedCount = 0;
    int killedCount = 0;

    double totalTurnaround = 0;
    double totalWaiting = 0;

    printf("\n================ FINAL REPORT ================\n\n");

    printf(
        "%-6s %-15s %-7s %-8s %-7s %-7s "
        "%-7s %-7s %-12s\n",
        "PID",
        "Name",
        "Burst",
        "CPU Used",
        "I/O",
        "CT",
        "TAT",
        "WT",
        "Status"
    );

    printf(
        "------------------------------------------------"
        "-------------------------------------\n"
    );

    while (temp != NULL) {

        PCB *process = temp->process;

        printf(
            "%-6d %-15s %-7d %-8d %-7d %-7d "
            "%-7d %-7d %-12s\n",
            process->pid,
            process->name,
            process->burstTime,
            process->executedTime,
            process->actualIOTime,
            process->completionTime,
            process->turnaroundTime,
            process->waitingTime,
            process->isKilled ? "KILLED" : "COMPLETED"
        );

        totalTurnaround += process->turnaroundTime;
        totalWaiting += process->waitingTime;

        processCount++;

        if (process->isKilled) {
            killedCount++;
        } else {
            completedCount++;
        }

        temp = temp->next;
    }

    printf("\nTotal processes     : %d\n", processCount);
    printf("Completed processes : %d\n", completedCount);
    printf("Killed processes    : %d\n", killedCount);

    if (processCount > 0) {

        printf(
            "Average Turnaround Time: %.2f\n",
            totalTurnaround / processCount
        );

        printf(
            "Average Waiting Time   : %.2f\n",
            totalWaiting / processCount
        );
    }

    printf("Total Simulation Time  : %d\n", currentTime);
}

void readInput(void) {

    char line[256];
    char name[50];
    char extra;

    int pid;
    int burstTime;
    int ioStartTime;
    int ioDuration;
    int killTime;

    printf("Enter processes in the following format:\n");

    printf("name pid burst_time io_start_time io_duration\n");

    printf("\nKILL event format:\n");

    printf("KILL pid kill_time\n");

    printf("\nEnter END to start simulation.\n\n");

    while (fgets(line, sizeof(line), stdin) != NULL) {

        if (sscanf(line, "%49s", name) != 1) {
            continue;
        }

        if (strcmp(name, "END") == 0) {
            break;
        }

        if (strcmp(name, "KILL") == 0) {

            if (sscanf(line, "%49s %d %d %c",
                       name, &pid, &killTime, &extra) == 3) {

                addKillEvent(pid, killTime);

            } else {

                printf("Invalid KILL command.\n");
            }

        } else {

            if (sscanf(line, "%49s %d %d %d %d %c",
                       name,
                       &pid,
                       &burstTime,
                       &ioStartTime,
                       &ioDuration,
                       &extra) == 5) {

                addProcess(
                    name,
                    pid,
                    burstTime,
                    ioStartTime,
                    ioDuration
                );

            } else {

                printf("Invalid process input.\n");
            }
        }
    }
}

void cleanup(void) {

    freeQueue(&readyQueue);
    freeQueue(&waitingQueue);
    freeQueue(&terminatedQueue);

    runningProcess = NULL;

    freeHashMap();

    printf("\nMemory cleanup completed.\n");
}

int main(void) {

    readInput();

    displayHashMap();

    runScheduler();

    displayStatistics();

    cleanup();

    return 0;
}
