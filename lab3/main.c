// author: Danila "akshin_" Axyonov

#include <linux/module.h>
#include <linux/init.h>
#include <linux/proc_fs.h>

#include "./include/proc.h"

#define INIT_MESSAGE        "Welcome to the Tomsk State University\n"
#define EXIT_MESSAGE        "Tomsk State University forever!\n"
#define MODULE_LICENSE_     "GPL"
#define MODULE_DESCRIPTION_ "os/lab3 - a simple Linux kernel module that reports system uptime (in seconds; including suspend and hibernation time) via /proc/tsulab"

static int __init tsulab_init(void) {
    int error = proc_file_create();
    if (error)
        return error;

    pr_info(INIT_MESSAGE);
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_file_remove();
    pr_info("/proc/tsulab removed\n");
    pr_info(EXIT_MESSAGE);
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE(MODULE_LICENSE_);
MODULE_DESCRIPTION(MODULE_DESCRIPTION_);
