#include "tim-counter.h"
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include <linux/miscdevice.h>
#include <linux/cdev.h>
#include <linux/kdev_t.h>
#include <linux/device.h>

/* Definitions */
#define DRIVER_NAME "tim_counter"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Spyros Gourgaris");
MODULE_DESCRIPTION("Timer Input Capture Module");

/* Types */
typedef struct
{
    uint64_t count_ticks;
    bool edge_type;
    bool overflow;
    spinlock_t lock; 
}tim_info_t;

/* Variables */
static void __iomem *tim_base;
static int irq;
static tim_info_t tim_counter_info;

/* This are used to store the kernel module to a path */
static struct class* tim_class;
static struct device* tim_device;
static int tim_major = 0;

/* Function declarations */
/* Fops which is used to read and send data to userspace */
static ssize_t tim_read(struct file* file, char __user* buf, size_t count, loff_t* ppos);

static const struct file_operations tim_fops = {
    .read = tim_read,
};

/* ISR */
static irqreturn_t tim_isr(int irq, void *dev_id)
{
    unsigned long status;
    u32 tim_cnt_tmp_l = ioread32(tim_base + TIM_RESULT_L_OFFSET);
    u32 tim_cnt_tmp_h = ioread32(tim_base + TIM_RESULT_H_OFFSET);
    u32 tim_info = ioread32(tim_base + TIM_INFO_OFFSET);


    spin_lock_irqsave(&tim_counter_info.lock, status);
    tim_counter_info.count_ticks = (uint64_t)tim_cnt_tmp_l | ((uint64_t)tim_cnt_tmp_h << 32);
    tim_counter_info.edge_type = ((tim_info & TIM_EDGE_TYPE) == TIM_EDGE_TYPE) ? true : false;
    tim_counter_info.overflow = ((tim_info & TIM_OVERFLOW) == TIM_OVERFLOW) ? true : false;
    spin_unlock_irqrestore(&tim_counter_info.lock, status);
    /* Store the data */
    /* Handle the interrupt here. */
    iowrite32(0x1u, tim_base + TIM_ISR_CTRL_OFFSET);

    return IRQ_HANDLED;
}

/* Tim read function */
static ssize_t tim_read(struct file* file, char __user* buf, size_t count, loff_t* ppos)
{
    int n;
    char tmp[128];
    tim_info_t tmp_data;

    spin_lock(&tim_counter_info.lock);
    tmp_data.count_ticks = tim_counter_info.count_ticks;
    tmp_data.edge_type = tim_counter_info.edge_type;
    tmp_data.overflow = tim_counter_info.overflow;
    spin_unlock(&tim_counter_info.lock);

    n = snprintf(tmp, sizeof(tmp),
                     "Ticks=%llu, "
                     "Edge Type=%d, "
                     "Overflow=%d, ",
                     tmp_data.count_ticks,
                     tmp_data.edge_type,
                     tmp_data.overflow);
    if (*ppos != 0)
        return 0;

    if (copy_to_user(buf, &tmp, n))
    {
        return -EFAULT;
    }

    *ppos = n;
    return n;
}

static int __init tim_init(void)
{
    struct device_node *np;
    int ret;

    spin_lock_init(&tim_counter_info.lock);

    tim_major = register_chrdev(0, DRIVER_NAME, &tim_fops);
    if (tim_major < 0)
        return tim_major;

    tim_class = class_create("timer_input_capture");
    if (IS_ERR(tim_class))
        return PTR_ERR(tim_class);

    tim_device = device_create(tim_class, NULL, MKDEV(tim_major, 0), NULL, DRIVER_NAME);
    if (IS_ERR(tim_device))
        return PTR_ERR(tim_device);

    pr_info("Create device /dev/tim_counter\n");
    pr_info("Reading provides ticks, edge type (1 rising, 0 falling), overflow flag\n");
    /* Find the device using its Device Tree compatible string. */
    np = of_find_compatible_node(NULL, NULL, "xlnx,TimCnt-1-0-1.0");
    if (!np)
        return -ENODEV;

    /* Map the first register range from the Device Tree. */
    tim_base = of_iomap(np, 0);
    if (!tim_base) {
        of_node_put(np);
        return -ENOMEM;
    }

    /* Obtain the first IRQ from the Device Tree. */
    irq = irq_of_parse_and_map(np, 0);
    of_node_put(np);

    if (!irq) {
        iounmap(tim_base);
        return -EINVAL;
    }

    /* Register the ISR. */
    ret = request_irq(irq, tim_isr, 0, "timCnt_device", NULL);
    if (ret) {
        irq_dispose_mapping(irq);
        iounmap(tim_base);
        return ret;
    }

    pr_info("Device mapped and ISR registered; IRQ=%d\n", irq);

    /* Configure device registers here, if needed. */
    /* REset the tim cfg */
    uint32_t tim_base_cfg = 0;
    iowrite32(tim_base_cfg, tim_base + TIM_CFG_OFFSET);
    tim_base_cfg = ioread32(tim_base + TIM_CFG_OFFSET);
    if (tim_base_cfg != 0)
    {
        pr_err("Failed to clear the register\n");
        return -1;
    }
    
    /* Set prescaler 1 tick */
    iowrite32(1u, tim_base + TIM_PRESCALER_OFFSET);

    /* Set rising mode and isr enable */
    tim_base_cfg = TIM_RISING_MODE | TIM_ISR_EN;
    iowrite32(tim_base_cfg, tim_base + TIM_CFG_OFFSET);
    tim_base_cfg = ioread32(tim_base + TIM_CFG_OFFSET);
    if (tim_base_cfg != (TIM_RISING_MODE | TIM_ISR_EN))
    {
        pr_err("Cfg is not changed\n");
        return -1;
    }

    tim_base_cfg |= TIM_EN;
    iowrite32(tim_base_cfg, tim_base + TIM_CFG_OFFSET);
    if (tim_base_cfg != (TIM_RISING_MODE | TIM_ISR_EN | TIM_EN))
    {
        pr_err("Tim can't be started\n");
        return -1;
    }
    pr_info("Tim started we can do stuff here \n");

    return 0;
}

static void __exit tim_exit(void)
{
    /* Reset the tim */
    iowrite32(0, tim_base + TIM_CFG_OFFSET);
    free_irq(irq, NULL);
    irq_dispose_mapping(irq);
    iounmap(tim_base);

        /* Destroy device and class */
    if (tim_device)
        device_destroy(tim_class, MKDEV(tim_major, 0));

    if (tim_class)
        class_destroy(tim_class);

    /* Unregister char device */
    if (tim_major > 0)
        unregister_chrdev(tim_major, DRIVER_NAME);

    pr_info("Device unmapped and ISR released\n");
}

module_init(tim_init);
module_exit(tim_exit);

MODULE_LICENSE("GPL");