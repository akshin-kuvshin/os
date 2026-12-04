// author: Danila "akshin_" Axyonov

#include "./include/proc.h"

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/kstrtox.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/errno.h>
#include <linux/version.h>

#include "./include/workqueue.h"

#define PROC_FILE_NAME      "tsulab"
#define PROC_FILE_MODE      (umode_t)0666   // bad, but convenient
#define MAX_COMMAND_LENGTH  (size_t)64

static int proc_file_open(
    struct inode*,
    struct file*    file)
{
    if (!try_module_get(THIS_MODULE))
        return -ENODEV;

    struct proc_file_snapshot* snapshot = kmalloc(sizeof(struct proc_file_snapshot), GFP_KERNEL);
    if (!snapshot)
        return -ENOMEM;
    snapshot->data = kmalloc(PAGE_SIZE, GFP_KERNEL);
    if (!snapshot->data)
        return -ENOMEM;

    snapshot->length = scnprintf(
        snapshot->data,
        PAGE_SIZE,
        "ID\tSTATUS\t\tPROGRESS\n"
    );



    mutex_lock(&work_list_mutex);

    struct lab_work* job;
    list_for_each_entry(job, &work_list, list) {
        const char* status;
        if (job->status == PENDING)
            status = "pending\t";
        else if (job->status == RUNNING)
            status = "running\t";
        else if (job->status == COMPLETED)
            status = "completed";
        else // votafa...
            status = "votafa...";

        snapshot->length += scnprintf(
            snapshot->data + snapshot->length,
            PAGE_SIZE - snapshot->length,
            "%u\t%s\t%u/%u\n",
            job->id,
            status,
            job->completed,
            job->stages
        );
    }

    mutex_unlock(&work_list_mutex);



    file->private_data = snapshot;
    return 0;
}

static ssize_t proc_file_read(
    struct file*    file,
    char* __user    buffer,
    size_t          buffer_length,
    loff_t*         offset)
{
    struct proc_file_snapshot* snapshot = file->private_data;
    return simple_read_from_buffer(
        buffer,
        buffer_length,
        offset,
        snapshot->data,
        snapshot->length
    );
}

static ssize_t proc_file_write(
    struct file*,
    const char* __user  buffer,
    size_t              buffer_length,
    loff_t*)
{
    if (!buffer_length)
        return 0;
    if (MAX_COMMAND_LENGTH <= buffer_length)
        return -EINVAL;

    char* command = memdup_user_nul(buffer, buffer_length);
    if (IS_ERR(command))
        return PTR_ERR(command);
    command = strim(command);



    ssize_t result;
    ui stages;

    if (result = -EINVAL, strncmp(command, "start ", 6))
        goto otog;
    if (( result = kstrtouint(command + 6, 10, &stages) ))
        goto otog;
    if (result = -EINVAL, stages < MIN_STAGES || MAX_STAGES < stages)
        goto otog;
    if (( result = queue_lab_work(stages) ))
        goto otog;

    result = buffer_length;

otog:
    kfree(command);
    return result;
}

static int proc_file_release(
    struct inode*,
    struct file*    file)
{
    struct proc_file_snapshot* snapshot = file->private_data;
    kfree(snapshot->data);
    kfree(snapshot);

    module_put(THIS_MODULE);

    return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_open    = proc_file_open,
    .proc_read    = proc_file_read,
    .proc_write   = proc_file_write,
    .proc_release = proc_file_release,
    .proc_lseek   = default_llseek
};
#else
static const struct file_operations proc_file_ops = {
    .owner   = THIS_MODULE,
    .open    = proc_file_open,
    .read    = proc_file_read,
    .write   = proc_file_write,
    .release = proc_file_release,
    .llseek  = default_llseek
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
    if (!proc_file)
        return;

    proc_remove(proc_file);
    proc_file = NULL;
}
