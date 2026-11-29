// author: Danila "akshin_" Axyonov
// !!! MAD BERSERK MODE ENABLED !!!

#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>

#include "./include/workqueue.h"
#include "./include/proc.h"

#define OLD_INIT_MESSAGE    "Welcome to the Tomsk State University"
#define OLD_EXIT_MESSAGE    "Tomsk State University forever!"
#define MODULE_LICENSE_     "GPL"
#define MODULE_DESCRIPTION_ "os/lab4 - a Linux kernel module that manages long-running tasks using a workqueue and provides their management via /proc/tsulab"

static int __init tsulab_init(void) {
    int error = workqueue_create();
    if (error)
        return error;

    error = proc_file_create();
    if (error) {
        workqueue_remove();
        return error;
    }

    pr_info("[tsulab]: module loaded\n");
    pr_info("[tsulab]: %s\n", OLD_INIT_MESSAGE);
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_file_remove();
    workqueue_remove();
    work_list_remove();

    pr_info("[tsulab]: %s\n", OLD_EXIT_MESSAGE);
    pr_info("[tsulab]: module unloaded\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE(MODULE_LICENSE_);
MODULE_DESCRIPTION(MODULE_DESCRIPTION_);
