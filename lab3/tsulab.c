// author: Danila "akshin_" Axyonov

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/init.h>

#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>
#include <linux/version.h>

#define PROC_FILE_NAME      "tsulab"
#define PROC_FILE_MODE      (umode_t)0444
#define INIT_MESSAGE        "Welcome to the Tomsk State University\n"
#define EXIT_MESSAGE        "Tomsk State University forever!\n"
#define MODULE_DESCRIPTION_ "os/lab3 - a simple Linux kernel module that reports system uptime (in seconds; including suspend and hibernation time) via /proc/tsulab"
#define MAX_MESSAGE_LENGTH  (size_t)64

typedef unsigned long long int ulli;

static ssize_t procfile_read(
    struct file* file,
    char* __user buffer,
    size_t       buffer_length,
    loff_t*      offset)
{
    if (*offset < 0)
        return -EINVAL;

    char message[MAX_MESSAGE_LENGTH];
    size_t length = scnprintf(
        message,
        MAX_MESSAGE_LENGTH,
        "System uptime: %llu seconds\n",
        (ulli)ktime_get_boottime_seconds()
    );

    size_t position = (size_t)*offset;
    if (length <= position)
        return 0;

    size_t bytes_to_copy = min(length - position, buffer_length);
    if (copy_to_user(buffer, message + position, bytes_to_copy))
        return -EFAULT;

    *offset += bytes_to_copy;
    return bytes_to_copy;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .owner = THIS_MODULE,
    .read = procfile_read,
};
#endif

static struct proc_dir_entry* proc_file;

static int __init tsulab_init(void) {
    proc_file = proc_create(
        PROC_FILE_NAME,
        PROC_FILE_MODE,
        NULL,
        &proc_file_ops
    );
    if (!proc_file)
        return -ENOMEM;

    pr_info(INIT_MESSAGE);
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_remove(proc_file);

    pr_info("/proc/tsulab removed\n");
    pr_info(EXIT_MESSAGE);
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION(MODULE_DESCRIPTION_);
