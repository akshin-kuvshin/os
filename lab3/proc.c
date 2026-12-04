// author: Danila "akshin_" Axyonov

#include "./include/proc.h"

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>
#include <linux/version.h>
#include <linux/errno.h>

typedef unsigned long long int ulli;

#define PROC_FILE_NAME      "tsulab"
#define PROC_FILE_MODE      (umode_t)0444
#define MAX_MESSAGE_LENGTH  (size_t)64

static ssize_t proc_file_read(
    struct file*,
    char* __user buffer,
    size_t       buffer_length,
    loff_t*      offset)
{
    if (!try_module_get(THIS_MODULE))
        return -ENODEV;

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

    module_put(THIS_MODULE);

    return bytes_to_copy;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = proc_file_read
};
#else
static const struct file_operations proc_file_ops = {
    .owner = THIS_MODULE,
    .read  = proc_file_read
};
#endif

static struct proc_dir_entry* proc_file;

int proc_file_create(void) {
    proc_file = proc_create(
        PROC_FILE_NAME,
        PROC_FILE_MODE,
        NULL,
        &proc_file_ops
    );
    return proc_file ? 0 : -ENOMEM;
}

void proc_file_remove(void) {
    proc_remove(proc_file);
}
