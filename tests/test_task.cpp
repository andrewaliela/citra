#include "task/task.h"

#include <gtest/gtest.h>

namespace {

void noop() {}
void other() {}

class TaskTest : public ::testing::Test {
  protected:
    void SetUp() override { Task::init(); }
};

TEST_F(TaskTest, RegisterDispatchAndKill) {
    int first = Task::create("one", noop);
    int second = Task::create("two", other);
    ASSERT_GT(first, 0);
    ASSERT_GT(second, 0);
    EXPECT_EQ(Task::dispatch(), 2);
    EXPECT_TRUE(Task::kill(first));
    EXPECT_FALSE(Task::kill(first));
    Task::TaskInfo info{};
    EXPECT_FALSE(Task::getTaskInfo(first, info));
    EXPECT_TRUE(Task::getTaskInfo(second, info));
    EXPECT_EQ(Task::dispatch(), 1);
}

TEST_F(TaskTest, TableIsBoundedAndPidReuseAfterTermination) {
    for (int i = 0; i < 16; i++) {
        ASSERT_GT(Task::create("slot", noop), 0);
    }
    EXPECT_EQ(Task::create("overflow", noop), -1);
    Task::TaskInfo tasks[32];
    int count = Task::getAllTasks(tasks, 32);
    EXPECT_EQ(count, 16);
    EXPECT_TRUE(Task::kill(tasks[0].pid));
    EXPECT_GT(Task::create("reused", noop), 0);
}

} // namespace
