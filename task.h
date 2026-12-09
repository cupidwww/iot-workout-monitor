#ifndef TASK_H
#define TASK_H

struct Task {
    void (*exec)(); // func pointer of the task
    unsigned long period; // time period between two run
    unsigned long lastExec; // last execution time
};

#endif //TASK_H
