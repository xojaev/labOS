
/*
 * Лабораторная работа: длительные работы в workqueue
 * Имитация многоэтапного процесса в контексте kernel worker thread.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/random.h>
#include <linux/delay.h>
#include <linux/list.h>
#include <linux/mutex.h>

#define DRV_NAME      "lab_workqueue"
#define QUEUE_NAME    "tsulab_queue"
#define MAX_ACTIVE    3          
#define N_JOBS        4        
#define MAX_STAGES    5         


struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
    struct list_head node;       
};

static struct workqueue_struct *lab_queue;
static LIST_HEAD(lab_works);
static DEFINE_MUTEX(lab_lock);   
static unsigned int next_id;


static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item = container_of(work, struct lab_work, work);
    unsigned int stage;

    pr_info(DRV_NAME ": work %u started (stages=%u)\n",
            item->id, item->stages);

    for (stage = 0; stage < item->stages; ++stage) {
        pr_info(DRV_NAME ": work %u: stage %u/%u\n",
                item->id, stage + 1, item->stages);
       
        msleep(1000);
        item->completed = stage + 1;
    }

    pr_info(DRV_NAME ": work %u finished (%u/%u)\n",
            item->id, item->completed, item->stages);

  
    mutex_lock(&lab_lock);
    list_del(&item->node);
    mutex_unlock(&lab_lock);
    kfree(item);
}


static int schedule_job(unsigned int id, unsigned int stages)
{
    struct lab_work *item;

    item = kmalloc(sizeof(*item), GFP_KERNEL);
    if (!item)
        return -ENOMEM;

    INIT_WORK(&item->work, lab_work_handler);
    item->id        = id;
    item->stages    = stages;
    item->completed = 0;
    INIT_LIST_HEAD(&item->node);

    mutex_lock(&lab_lock);
    list_add_tail(&item->node, &lab_works);
    mutex_unlock(&lab_lock);

    if (!queue_work(lab_queue, &item->work)) {
        /* Работа уже в очереди — теоретически не бывает при нашем
         * использовании, но обработаем корректно. */
        pr_warn(DRV_NAME ": work %u not queued (already pending)\n", id);
        mutex_lock(&lab_lock);
        list_del(&item->node);
        mutex_unlock(&lab_lock);
        kfree(item);
        return -EBUSY;
    }
    return 0;
}


static int __init lab_init(void)
{
    int i;

    pr_info(DRV_NAME ": init, loading module\n");

   
    lab_queue = alloc_workqueue(QUEUE_NAME, WQ_UNBOUND, MAX_ACTIVE);
    if (!lab_queue) {
        pr_err(DRV_NAME ": failed to alloc workqueue\n");
        return -ENOMEM;
    }

  
    
    for (i = 0; i < N_JOBS; ++i) {
        unsigned int stages = 1 + get_random_u32_below(MAX_STAGES);
        unsigned int id     = next_id++;
        if (schedule_job(id, stages))
            pr_warn(DRV_NAME ": failed to schedule job %u\n", id);
    }

    pr_info(DRV_NAME ": %d jobs queued, module load done\n", N_JOBS);
    return 0;
}


static void __exit lab_exit(void)
{
    struct lab_work *item, *tmp;

    pr_info(DRV_NAME ": exit, draining workqueue\n");

    
    
    flush_workqueue(lab_queue);

  
     
    mutex_lock(&lab_lock);
    list_for_each_entry_safe(item, tmp, &lab_works, node) {
        pr_info(DRV_NAME ": cancelling leftover work %u\n", item->id);
        cancel_work_sync(&item->work);
        list_del(&item->node);
        kfree(item);
    }
    mutex_unlock(&lab_lock);

    destroy_workqueue(lab_queue);

    pr_info(DRV_NAME ": all works done/cancelled, queue destroyed, exit\n");
}

module_init(lab_init);
module_exit(lab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Lab: long jobs in kernel workqueue");
MODULE_VERSION("1.0");