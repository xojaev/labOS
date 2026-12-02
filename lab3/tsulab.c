// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/jiffies.h>
#include <linux/version.h>

#define PROC_NAME "tsulab"

/* Вычислимое значение: секунды с момента загрузки системы */
static int tsulab_show(struct seq_file *m, void *v)
{
    u64 secs = get_jiffies_64() / HZ;
    seq_printf(m, "Uptime: %llu seconds\n", (unsigned long long)secs);
    return 0;
}

static int tsulab_open(struct inode *inode, struct file *file)
{
    return single_open(file, tsulab_show, NULL);
}

/* Новые ядра (>= 5.6) используют proc_ops, старые — file_operations */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops tsulab_fops = {
    .proc_open    = tsulab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};
#else
static const struct file_operations tsulab_fops = {
    .owner   = THIS_MODULE,
    .open    = tsulab_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};
#endif

static int __init tsulab_init(void)
{
    pr_info("Welcome to the Tomsk State University\n");

    if (!proc_create(PROC_NAME, 0444, NULL, &tsulab_fops)) {
        pr_err("tsulab: cannot create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }

    pr_info("tsulab: loaded, /proc/%s created\n", PROC_NAME);
    return 0;
}

static void __exit tsulab_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Saidburkhon");
MODULE_DESCRIPTION("TSU lab: /proc/tsulab reporting system uptime");
MODULE_VERSION("1.0");