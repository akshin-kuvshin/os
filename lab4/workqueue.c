// author: Danila "akshin_" Axyonov

#include "./include/workqueue.h"

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/delay.h>
#include <linux/errno.h>

typedef unsigned int ui;

#define WORKQUEUE_NAME      "tsulab_queue"
#define MAX_ACTIVE_WORKS    4
#define STAGE_DURATION_NS   (ui)1000

LIST_HEAD(work_list);
static ui work_count;
static ui next_id = 1;
DEFINE_MUTEX(work_list_mutex);

void work_list_remove(void) {
    mutex_lock(&work_list_mutex);

    struct lab_work* job;
    struct lab_work* tmp;
    list_for_each_entry_safe(job, tmp, &work_list, list) {
        pr_info("[tsulab]: work %u finished\n", job->id);
        list_del(&job->list);
        kfree(job);
    }

    work_count = 0;

    mutex_unlock(&work_list_mutex);
}

static void lab_work_handler(struct work_struct* work) {
    struct lab_work* job = container_of(work, struct lab_work, work);

    mutex_lock(&work_list_mutex);
    job->status = RUNNING;
    mutex_unlock(&work_list_mutex);

    pr_info("[tsulab]: work %u | started\n", job->id);

    for (ui stage = 1; stage <= job->stages; ++stage) {
        pr_info("[tsulab]: work %u | stage %u/%u started\n", job->id, stage, job->stages);

        msleep(STAGE_DURATION_NS);

        mutex_lock(&work_list_mutex);
        job->completed = stage;
        mutex_unlock(&work_list_mutex);

        pr_info("[tsulab]: work %u | stage %u/%u completed\n", job->id, stage, job->stages);
    }

    mutex_lock(&work_list_mutex);
    job->status = COMPLETED;
    mutex_unlock(&work_list_mutex);

    pr_info("[tsulab]: work %u | completed\n", job->id);

    module_put(THIS_MODULE);
}

static struct workqueue_struct* workqueue;

int workqueue_create(void) {
    workqueue = alloc_workqueue(
        WORKQUEUE_NAME,
        WQ_UNBOUND,
        MAX_ACTIVE_WORKS
    );
    return workqueue ? 0 : -ENOMEM;
}

int queue_lab_work(ui stages) {
    struct lab_work* job = kmalloc(sizeof(*job), GFP_KERNEL);
    if (!job)
        return -ENOMEM;

    if (!try_module_get(THIS_MODULE)) {
        kfree(job);
        return -ENODEV;
    }

    INIT_WORK(&job->work, lab_work_handler);
    job->stages = stages;
    job->completed = 0;
    job->status = PENDING;

    mutex_lock(&work_list_mutex);

    list_add_tail(&job->list, &work_list);
    ++work_count;
    job->id = next_id++;

    if (!queue_work(workqueue, &job->work)) {
        module_put(THIS_MODULE);

        list_del(&job->list);
        --work_count;
        --next_id;

        mutex_unlock(&work_list_mutex);
        kfree(job);

        return -EBUSY;
    }

    mutex_unlock(&work_list_mutex);

    pr_info("[tsulab]: work %u was queued (%u stages)\n", job->id, job->stages);
    return 0;
}

void workqueue_remove(void) {
    if (!workqueue)
        return;

    flush_workqueue(workqueue);
    destroy_workqueue(workqueue);
    workqueue = NULL;
}
