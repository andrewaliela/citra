#pragma once

#include <stddef.h>
#include <stdint.h>

// Callback task registry.
//
// This is deliberately not a scheduler and not multitasking. There are no
// per-task stacks and no context switch. A registered callback runs to
// completion on the kernel stack when dispatch() is called, and the shell
// calls dispatch() after each command. A callback may register or kill tasks.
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

// Register a callback. Returns the new pid, or -1 when the table is full.
int create(const char *name, TaskFunction func);

// Remove a callback from the registry.
bool kill(int pid);

// Run every READY callback once, in table order. Returns how many callbacks
// ran. A nested call from inside a callback returns 0 without running anything.
int dispatch();

bool getTaskInfo(int pid, TaskInfo &info);

int getAllTasks(TaskInfo *buffer, int maxTasks);

// Valid only while a callback is running; -1 or "none" otherwise.
int getCurrentPID();
const char *getCurrentTaskName();

} // namespace Task
