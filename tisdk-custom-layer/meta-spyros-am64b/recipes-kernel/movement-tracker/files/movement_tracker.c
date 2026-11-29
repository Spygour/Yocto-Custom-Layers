// SPDX-License-Identifier: GPL-2.0-only
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include <linux/miscdevice.h>
#include "movement_tracker.h"

typedef struct 
{
    u64 duration_between_timestamps;
    u64 last_timestamp_reference;
    u64 last_timestamp_ns;
    u32 moves_number;
    spinlock_t lock; 
}movement_info_t;


static u64 movement_start_time;
static movement_info_t movement_info;

static struct gpio_desc *movement_gpio;
static int movement_irq;

static irqreturn_t movement_irq_handler(int irq, void *dev_id)
{
    unsigned long flags;
    u64 now = ktime_get_ns();
    spin_lock_irqsave(&movement_info.lock, flags);
    movement_info.duration_between_timestamps = now - movement_info.last_timestamp_ns;
    movement_info.last_timestamp_ns = now;
    movement_info.last_timestamp_reference = movement_info.last_timestamp_ns - movement_start_time;
    movement_info.moves_number++;
    spin_unlock_irqrestore(&movement_info.lock, flags);
    return IRQ_HANDLED;
}

/* ---------- simple char device for read() ---------- */

static ssize_t movement_read(struct file *f, char __user *buf,
                             size_t len, loff_t *off)
{
    char tmp[128];
    int n;
    // kocal variables
    u64 local_last_ts;
    u64 local_ref_time;
    u64 local_duration;
    u32 local_moves;

    spin_lock(&movement_info.lock);
    local_last_ts = movement_info.last_timestamp_ns;
    local_ref_time = movement_info.last_timestamp_reference;
    local_duration = movement_info.duration_between_timestamps;
    local_moves = movement_info.moves_number;
    spin_unlock(&movement_info.lock);

    n = snprintf(tmp, sizeof(tmp),
                     "last timestamp=%llu, "
                     "moves number=%u, "
                     "reference time=%llu, "
                     "duration moves=%llu\n",
                     local_last_ts,
                     local_moves,
                     local_ref_time,
                     local_duration);

    if (*off != 0)
        return 0;

    if (copy_to_user(buf, tmp, n))
        return -EFAULT;

    *off = n;
    return n;
}

static const struct file_operations movement_fops = {
    .owner = THIS_MODULE,
    .read  = movement_read,
};

static struct miscdevice movement_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "movement-tracker",
    .fops = &movement_fops,
};

/* ---------- platform driver probe() ---------- */

static int movement_probe(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;

    pr_info("movement-tracker: probe()\n");

    spin_lock_init(&movement_info.lock);
    movement_info.duration_between_timestamps = 0;
    movement_info.last_timestamp_reference = 0;
    movement_info.last_timestamp_ns = 0;
    movement_info.moves_number = 0;

    /* get GPIO from DTS */
    movement_gpio = devm_gpiod_get(dev, NULL, GPIOD_IN);
    if (IS_ERR(movement_gpio)) {
        pr_err("movement-tracker: failed to get GPIO\n");
        return PTR_ERR(movement_gpio);
    }

    /* convert GPIO → IRQ */
    movement_irq = gpiod_to_irq(movement_gpio);
    if (movement_irq < 0) {
        pr_err("movement-tracker: gpiod_to_irq failed\n");
        return movement_irq;
    }
    movement_start_time = ktime_get_ns();
    /* request IRQ */
    if (request_irq(movement_irq, movement_irq_handler,
                    IRQF_TRIGGER_RISING,
                    "movement-tracker", dev)) {
        pr_err("movement-tracker: request_irq failed\n");
        return -EINVAL;
    }

    misc_register(&movement_miscdev);

    pr_info("movement-tracker: probe OK\n");
    return 0;
}

static int movement_remove(struct platform_device *pdev)
{
    misc_deregister(&movement_miscdev);
    free_irq(movement_irq, &pdev->dev);
    pr_info("movement-tracker: removed\n");
    return 0;
}

/* ---------- device-tree match table ---------- */

static const struct of_device_id movement_of_match[] = {
    { .compatible = "blek,movement-tracker" },
    { }
};
MODULE_DEVICE_TABLE(of, movement_of_match);

/* ---------- platform driver ---------- */

static struct platform_driver movement_driver = {
    .probe  = movement_probe,
    .remove = movement_remove,
    .driver = {
        .name = "movement-tracker",
        .of_match_table = movement_of_match,
    },
};

module_platform_driver(movement_driver);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Blek");
MODULE_DESCRIPTION("Movement tracker GPIO+IRQ test driver");
