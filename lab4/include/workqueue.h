// author: Danila "akshin_" Axyonov

#ifndef WORKQUEUE_H
#define WORKQUEUE_H



#include <linux/workqueue.h>
#include <linux/list.h>
#include <linux/mutex.h>

typedef unsigned int ui;

#define MIN_STAGES          (ui)1
#define MAX_STAGES          (ui)25

enum work_status {
    PENDING,
    RUNNING,
    COMPLETED
};

struct lab_work {
    struct work_struct  work;
    struct list_head    list;

    ui                  id;
    ui                  stages;
    ui                  completed;

    enum work_status    status;
};

extern struct list_head work_list;
extern struct mutex work_list_mutex;

void work_list_remove(void);
int workqueue_create(void);
int queue_lab_work(ui stages);
void workqueue_remove(void);



#endif
