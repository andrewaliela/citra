#include "task.h"

namespace Task {

static const int MAX_TASKS = 16;

struct TaskEntry {
    int pid;
    State state;
    char name[32];
    TaskFunction func;
};

static TaskEntry tasks[MAX_TASKS];
static int nextPid = 1;
static int currentTaskIndex = -1;
static bool scheduling = false;

static char *my_strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i]; i++)
        dest[i] = src[i];
    for (; i < n; i++)
        dest[i] = '\0';
    return dest;
}

void init() {
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].pid = 0;
        tasks[i].state = TERMINATED;
        tasks[i].name[0] = '\0';
        tasks[i].func = nullptr;
    }
    nextPid = 1;
    currentTaskIndex = -1;
}

static int findEmptySlot() {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TERMINATED)
            return i;
    }
    return -1;
}

int create(const char *name, TaskFunction func) {
    int slot = findEmptySlot();
    if (slot == -1)
        return -1;

    tasks[slot].pid = nextPid++;
    tasks[slot].state = READY;
    my_strncpy(tasks[slot].name, name, 31);
    tasks[slot].name[31] = '\0';
    tasks[slot].func = func;

    return tasks[slot].pid;
}

bool kill(int pid) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].pid == pid && tasks[i].state != TERMINATED) {
            tasks[i].state = TERMINATED;
            return true;
        }
    }
    return false;
}

void yield() {
    schedule();
}

static int findNextTask() {
    if (MAX_TASKS == 0)
        return -1;

    int start = (currentTaskIndex + 1) % MAX_TASKS;
    for (int i = 0; i < MAX_TASKS; i++) {
        int idx = (start + i) % MAX_TASKS;
        if (tasks[idx].state == READY || tasks[idx].state == RUNNING)
            return idx;
    }
    return -1;
}

void schedule() {
    if (scheduling)
        return;

    scheduling = true;

    int nextIndex = findNextTask();
    if (nextIndex == -1) {
        scheduling = false;
        return;
    }

    currentTaskIndex = nextIndex;
    tasks[nextIndex].state = RUNNING;

    if (tasks[nextIndex].func != nullptr) {

        tasks[nextIndex].func();
    }

    if (tasks[nextIndex].state == RUNNING) {
        tasks[nextIndex].state = READY;
    }

    scheduling = false;
}

bool getTaskInfo(int pid, TaskInfo &info) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].pid == pid && tasks[i].state != TERMINATED) {
            info.pid = tasks[i].pid;
            info.state = tasks[i].state;
            info.name = tasks[i].name;
            info.func = tasks[i].func;
            return true;
        }
    }
    return false;
}

int getAllTasks(TaskInfo *buffer, int maxTasks) {
    int count = 0;
    for (int i = 0; i < MAX_TASKS && count < maxTasks; i++) {
        if (tasks[i].state != TERMINATED) {
            buffer[count].pid = tasks[i].pid;
            buffer[count].state = tasks[i].state;
            buffer[count].name = tasks[i].name;
            buffer[count].func = tasks[i].func;
            count++;
        }
    }
    return count;
}

int getCurrentPID() {
    if (currentTaskIndex >= 0 && currentTaskIndex < MAX_TASKS) {
        return tasks[currentTaskIndex].pid;
    }
    return -1;
}

const char *getCurrentTaskName() {
    if (currentTaskIndex >= 0 && currentTaskIndex < MAX_TASKS) {
        return tasks[currentTaskIndex].name;
    }
    return "none";
}

} // namespace Task
