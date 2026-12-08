#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Task {

enum State { READY, RUNNING, TERMINATED };

typedef void (*TaskFunction)();

struct TaskInfo {
    int pid;
    State state;
    const char *name;
    TaskFunction func;
};

void init();

int create(const char *name, TaskFunction func);

bool kill(int pid);

void yield();

void schedule();

bool getTaskInfo(int pid, TaskInfo &info);

int getAllTasks(TaskInfo *buffer, int maxTasks);

int getCurrentPID();
const char *getCurrentTaskName();

} // namespace Task