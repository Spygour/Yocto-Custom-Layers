#include "pedalboard.h"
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
#include <linux/delay.h>

/* Definitions */
#define PEDALBOAD_CFG1_REG 0x0
#define PEDALBOAD_CFG2_REG 0x4
#define PEDALBOAD_CFG3_REG 0x8
#define PEDALBOAD_CFG4_REG 0xC

#define DRIVER_NAME "pedalboard"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Spyros Gourgaris");
MODULE_DESCRIPTION("Multi effects pedal using codec");

/* Types */
typedef struct
{
	uint32_t EN0:1;
	uint32_t mode:2;
	uint32_t gain:6;
	uint32_t threshold_high:24;
}Pedalboard_cfg1_Bits;

typedef struct 
{
	uint32_t threshold_low:24;
	uint32_t high_pass:4;
	uint32_t low_pass:4;
}Pedalboard_cfg2_Bits;

typedef struct 
{
	uint32_t qubic:7;
	uint32_t compressor:24;
	uint32_t none:1;
}Pedalboard_cfg3_Bits;

typedef struct 
{
	uint32_t normalizer:5;
	uint32_t phase_en:1;
	uint32_t phaseInc:2;
	uint32_t phaseMaxShift:3;
	uint32_t phaseTime:3;
	uint32_t high_pass_1:4;
	uint32_t low_pass_1:4;
	uint32_t none:10;
}Pedalboard_cfg4_Bits;

typedef union
{
	unsigned int U;
	Pedalboard_cfg1_Bits B;
}PedalBoard_CFG1;

typedef union
{
	unsigned int U;
	Pedalboard_cfg2_Bits B;
}PedalBoard_CFG2;

typedef union
{
	unsigned int U;
	Pedalboard_cfg3_Bits B;
}PedalBoard_CFG3;

typedef union
{
	unsigned int U;
	Pedalboard_cfg4_Bits B;
}PedalBoard_CFG4;

/* Variables */
/* Pedalboard configuration variables */
static PedalBoard_CFG1 PedalBoard_Cfg1Reg;
static PedalBoard_CFG2 PedalBoard_Cfg2Reg;
static PedalBoard_CFG3 PedalBoard_Cfg3Reg;
static PedalBoard_CFG4 PedalBoard_Cfg4Reg;
PedalBoard_Cfg_t PedalBoard_Cfg = {
	.isStart = false,
	.normalizer = 8,
	.mode = RAW_OUTPUT,
	.threshold_high = 0x7FFFFF,
	.threshold_low = -0x7FFFFF,
	.shift_qubic = 2,
	.gain = 4,
	.compressor = 0x4000, /* quite high for now */
	.highpass = 2,
	.lowpass = 9, 
	.phaseCfg.enable = false,
	.phaseCfg.inc = 1u,
	.phaseCfg.max_time = 1u,
	.phaseCfg.max_value = 4u,
	.highpass_1 = 2,
	.lowpass_1 = 5
};
static void __iomem *pedalboard_base;

/* This are used to store the kernel module to a path */
static struct class* pedalboard_class;
static struct device* pedalboard_device;
static int pedalboard_major = 0;

/* Function declarations */
static long pedalboard_ioctl(struct file *file, unsigned int cmd, unsigned long arg);

static void PedalBoard_SetNormalization(uint32_t normalization)
{
	if (normalization > 15)
	{
		normalization = 15;
	}
	PedalBoard_Cfg4Reg.B.normalizer = (uint32_t)(normalization & 0x1F);
}

static void PedalBoard_SetHighThreshold(int32_t threshold)
{
	if (threshold > 0x7FFFFF)
	{
		threshold = 0x7FFFFF;
	}
	else if (threshold < -0x800000)
	{
		threshold = -0x800000;
	}
	PedalBoard_Cfg1Reg.B.threshold_high = (uint32_t)(threshold & 0xFFFFFF);
}

static void PedalBoard_SetLowThreshold(int32_t threshold)
{
	if (threshold > 0x7FFFFF)
	{
		threshold = 0x7FFFFF;
	}
	else if (threshold < -0x800000)
	{
		threshold = -0x800000;
	}
	PedalBoard_Cfg2Reg.B.threshold_low = (uint32_t)(threshold & 0xFFFFFF);
}

static void PedalBoard_SetHighPass(int8_t highpass)
{
	if (highpass > 0x7)
	{
		highpass = 0x7;
	}
	else if (highpass < -8)
	{
		highpass = -8;
	}
	PedalBoard_Cfg2Reg.B.high_pass = (uint32_t)highpass & 0xF;
}

static void PedalBoard_SetLowPass(int8_t lowpass)
{
	if (lowpass > 0x7)
	{
		lowpass = 0x7;
	}
	else if (lowpass < -8)
	{
		lowpass = -8;
	}
	PedalBoard_Cfg2Reg.B.low_pass = (uint32_t)lowpass & 0xF;
}

static void PedalBoard_SetHighPass_1(int8_t highpass)
{
	if (highpass > 0x7)
	{
		highpass = 0x7;
	}
	else if (highpass < -8)
	{
		highpass = -8;
	}
	PedalBoard_Cfg4Reg.B.high_pass_1 = (uint32_t)highpass & 0xF;
}

static void PedalBoard_SetLowPass_1(int8_t lowpass)
{
	if (lowpass > 0x7)
	{
		lowpass = 0x7;
	}
	else if (lowpass < -8)
	{
		lowpass = -8;
	}
	PedalBoard_Cfg4Reg.B.low_pass_1 = (uint32_t)lowpass & 0xF;
}

static void PedalBoard_SetGain(int8_t gain)
{
	if (gain > 127)
	{
		gain = 127;
	}
	else if (gain < -128)
	{
		gain = -128;
	}
	PedalBoard_Cfg1Reg.B.gain = (uint32_t)(gain & 0x3F);
}

static void PedalBoard_SetPhase(phase_cfg_t *phasecfg)
{
	PedalBoard_Cfg4Reg.B.phase_en = phasecfg->enable;
	PedalBoard_Cfg4Reg.B.phaseInc = (uint32_t)(phasecfg->inc & 0x7);
	PedalBoard_Cfg4Reg.B.phaseMaxShift = (uint32_t)(phasecfg->max_value & 0x7);
	PedalBoard_Cfg4Reg.B.phaseTime = (uint32_t)(phasecfg->max_time & 0x7);
}

static void PedalBoard_SetMode(PedalBoard_DistMode_t mode)
{
	PedalBoard_Cfg1Reg.B.mode = (uint32_t)mode;
}

static void PedalBoard_SetDistortionShift(uint8_t qubic)
{
	PedalBoard_Cfg3Reg.B.qubic = (qubic & 0x7F);
}

static void PedalBoard_SetCompressor(uint32_t compressor)
{
	PedalBoard_Cfg3Reg.B.compressor = (compressor & 0x7FFFFF); /* 23 BITS cause its signed in the hardware */
}

static void PedalBoard_Enable(void)
{
	PedalBoard_Cfg1Reg.B.EN0 = 1U;
}

static void PedalBoard_Disable(void)
{
	PedalBoard_Cfg1Reg.B.EN0 = 0U;
}

static void PedalBoard_IpInit(bool enable)
{
	if (enable)
	{
		PedalBoard_Enable();
	}
	else 
	{
		PedalBoard_Disable();
	}
}

static void Pedalboard_init_registers(void)
{
	iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG1_REG);
	iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG2_REG);
	msleep(100);
	PedalBoard_SetMode(PedalBoard_Cfg.mode);
	PedalBoard_SetNormalization(PedalBoard_Cfg.normalizer);
	PedalBoard_SetHighThreshold(PedalBoard_Cfg.threshold_high);
	PedalBoard_SetLowThreshold(PedalBoard_Cfg.threshold_low);
	PedalBoard_SetGain(PedalBoard_Cfg.gain);
	PedalBoard_SetDistortionShift(PedalBoard_Cfg.shift_qubic);
	PedalBoard_SetCompressor(PedalBoard_Cfg.compressor);
	PedalBoard_SetHighPass(PedalBoard_Cfg.highpass);
	PedalBoard_SetLowPass(PedalBoard_Cfg.lowpass);
	PedalBoard_SetPhase(&PedalBoard_Cfg.phaseCfg);
	PedalBoard_SetHighPass_1(PedalBoard_Cfg.highpass);
	PedalBoard_SetLowPass_1(PedalBoard_Cfg.lowpass);
	PedalBoard_Cfg.isStart = true;
	PedalBoard_IpInit(PedalBoard_Cfg.isStart);
	iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);
	iowrite32(PedalBoard_Cfg2Reg.U, pedalboard_base + PEDALBOAD_CFG2_REG);
	iowrite32(PedalBoard_Cfg3Reg.U, pedalboard_base + PEDALBOAD_CFG3_REG);
	iowrite32(PedalBoard_Cfg4Reg.U, pedalboard_base + PEDALBOAD_CFG4_REG);

	/* Test the change of thresholds to avoid noise on distortion, fpga errata */
	PedalBoard_Cfg.threshold_high = 0x7FFFC0;
	PedalBoard_Cfg.threshold_low = -0x7FFFC0;
	PedalBoard_SetHighThreshold(PedalBoard_Cfg.threshold_high);
	PedalBoard_SetLowThreshold(PedalBoard_Cfg.threshold_low);
	iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);
	iowrite32(PedalBoard_Cfg2Reg.U, pedalboard_base + PEDALBOAD_CFG2_REG);
}

/* Fops which is used to read and send data to userspace */
static const struct file_operations pedalboard_fops = {
    .unlocked_ioctl = pedalboard_ioctl,
};

static long pedalboard_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch(cmd) {
		case WR_MODE:
		{
			if( copy_from_user(&PedalBoard_Cfg.mode, (PedalBoard_DistMode_t*) arg, sizeof(PedalBoard_Cfg.mode)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetMode(PedalBoard_Cfg.mode);
			iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);
		}
		break;

		case WR_NORMALIZATION:
		{
			if( copy_from_user(&PedalBoard_Cfg.normalizer, (uint32_t*) arg, sizeof(PedalBoard_Cfg.normalizer)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetNormalization(PedalBoard_Cfg.normalizer);
			iowrite32(PedalBoard_Cfg4Reg.U, pedalboard_base + PEDALBOAD_CFG4_REG);
		}
		break;

		case WR_HIGH_THRESHOLD:
		{
			if( copy_from_user(&PedalBoard_Cfg.threshold_high, (int32_t*) arg, sizeof(PedalBoard_Cfg.threshold_high)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetHighThreshold(PedalBoard_Cfg.threshold_high);
			iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);
		}
		break;

		case WR_LOW_THRESHOLD:
		{
			if( copy_from_user(&PedalBoard_Cfg.threshold_low, (int32_t*) arg, sizeof(PedalBoard_Cfg.threshold_low)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetLowThreshold(PedalBoard_Cfg.threshold_low);
			iowrite32(PedalBoard_Cfg2Reg.U, pedalboard_base + PEDALBOAD_CFG2_REG);
		}
		break;

		case WR_GAIN:
		{
			if( copy_from_user(&PedalBoard_Cfg.gain, (int8_t*) arg, sizeof(PedalBoard_Cfg.gain)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetGain(PedalBoard_Cfg.gain);
			iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);
		}
		break;

		case WR_DISTORTION_SHIFT:
		{
			if( copy_from_user(&PedalBoard_Cfg.shift_qubic, (int8_t*) arg, sizeof(PedalBoard_Cfg.shift_qubic)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetDistortionShift(PedalBoard_Cfg.shift_qubic);
			iowrite32(PedalBoard_Cfg3Reg.U, pedalboard_base + PEDALBOAD_CFG3_REG);
		}
		break;

		case WR_COMPRESSOR:
		{
			if( copy_from_user(&PedalBoard_Cfg.compressor, (uint32_t*) arg, sizeof(PedalBoard_Cfg.compressor)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetCompressor(PedalBoard_Cfg.compressor);
			iowrite32(PedalBoard_Cfg3Reg.U, pedalboard_base + PEDALBOAD_CFG3_REG);
		}
		break;

		case WR_HIGH_PASS:
		{
			if( copy_from_user(&PedalBoard_Cfg.highpass, (int8_t*) arg, sizeof(PedalBoard_Cfg.highpass)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetHighPass(PedalBoard_Cfg.highpass);
			iowrite32(PedalBoard_Cfg2Reg.U, pedalboard_base + PEDALBOAD_CFG2_REG);
		}
		break;

		case WR_LOW_PASS:
		{
			if( copy_from_user(&PedalBoard_Cfg.lowpass, (int8_t*) arg, sizeof(PedalBoard_Cfg.lowpass)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetLowPass(PedalBoard_Cfg.lowpass);
			iowrite32(PedalBoard_Cfg2Reg.U, pedalboard_base + PEDALBOAD_CFG2_REG);
		}
		break;

		case WR_HIGH_PASS_1:
		{
			if( copy_from_user(&PedalBoard_Cfg.highpass_1, (int8_t*) arg, sizeof(PedalBoard_Cfg.highpass_1)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetHighPass(PedalBoard_Cfg.highpass);
			iowrite32(PedalBoard_Cfg4Reg.U, pedalboard_base + PEDALBOAD_CFG4_REG);
		}
		break;

		case WR_LOW_PASS_1:
		{
			if( copy_from_user(&PedalBoard_Cfg.lowpass_1, (int8_t*) arg, sizeof(PedalBoard_Cfg.lowpass_1)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetLowPass(PedalBoard_Cfg.lowpass_1);
			iowrite32(PedalBoard_Cfg4Reg.U, pedalboard_base + PEDALBOAD_CFG4_REG);
		}
		break;

		case WR_PHASE:
		{
			if( copy_from_user(&PedalBoard_Cfg.phaseCfg, (phase_cfg_t*) arg, sizeof(PedalBoard_Cfg.phaseCfg)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_SetPhase(&PedalBoard_Cfg.phaseCfg);
			iowrite32(PedalBoard_Cfg4Reg.U, pedalboard_base + PEDALBOAD_CFG4_REG);
		}
		break;

		case WR_ENABLE:
		{
			if( copy_from_user(&PedalBoard_Cfg.isStart, (bool*)arg, sizeof(PedalBoard_Cfg.isStart)) )
        	{
        	    pr_err("Data Write : Err!\n");
				return -EFAULT;
        	}
			PedalBoard_IpInit(PedalBoard_Cfg.isStart);
			iowrite32(PedalBoard_Cfg1Reg.U, pedalboard_base + PEDALBOAD_CFG1_REG);			
		}
		break;

		default:
			pr_info("Wrong command\n");
			return -ENOTTY;
			break;
	}

    return 0;
}

static int __init pedalboard_init(void)
{
    struct device_node *np;

    pedalboard_major = register_chrdev(0, DRIVER_NAME, &pedalboard_fops);
    if (pedalboard_major < 0)
        return pedalboard_major;

    pedalboard_class = class_create("pedalboard");
    if (IS_ERR(pedalboard_class))
        return PTR_ERR(pedalboard_class);

    pedalboard_device = device_create(pedalboard_class, NULL, MKDEV(pedalboard_major, 0), NULL, DRIVER_NAME);
    if (IS_ERR(pedalboard_device))
        return PTR_ERR(pedalboard_device);

    pr_info("Create device /dev/pedalboard\n");
    /* Find the device using its Device Tree compatible string. */
    np = of_find_compatible_node(NULL, NULL, "xlnx,GuitarPresets-1.0");
    if (!np)
        return -ENODEV;

    /* Map the first register range from the Device Tree. */
    pedalboard_base = of_iomap(np, 0);
    if (!pedalboard_base) {
        of_node_put(np);
        return -ENOMEM;
    }

    pr_info("Pedalboard started connect your guitar\n");

    /* Initialize all the ip's registers */
    Pedalboard_init_registers();
    return 0;
}

static void __exit pedalboard_exit(void)
{
    /* Reset all the registers */
    iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG1_REG);
	iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG2_REG);
    iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG3_REG);
	iowrite32(0x0, pedalboard_base + PEDALBOAD_CFG4_REG);
    /* Reset the pedalboard */
    iounmap(pedalboard_base);

    /* Destroy device and class */
    if (pedalboard_device)
        device_destroy(pedalboard_class, MKDEV(pedalboard_major, 0));

    if (pedalboard_class)
        class_destroy(pedalboard_class);

    /* Unregister char device */
    if (pedalboard_major > 0)
        unregister_chrdev(pedalboard_major, DRIVER_NAME);

    pr_info("Device unmapped, remove your guitar\n");
}

module_init(pedalboard_init);
module_exit(pedalboard_exit);

MODULE_LICENSE("GPL");