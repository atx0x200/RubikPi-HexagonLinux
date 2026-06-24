/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/device.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/rwsem.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <asm/hmx.h>
#include <asm/hexagon_vm.h>
#include <asm/notify.h>
#include <asm/traps.h>
#include <uapi/asm/registers.h>

#define DRIVER_NAME "hexagon_hmx"

struct rw_semaphore drv_enabled;

atomic_t hmx_refcount = ATOMIC_INIT(0);

static unsigned long hmx_debug;

static struct extbits {
	int xe2;
};

DEFINE_PER_CPU(struct extbits, hmx_extbits_cached);

static void set_hardware(int xe2)
{
	preempt_disable();
	if (this_cpu_ptr(&hmx_extbits_cached)->xe2 != xe2) {
		this_cpu_ptr(&hmx_extbits_cached)->xe2 = xe2;
		__vmhwconfig(HWCONFIG_HMXBITS, 0, this_cpu_ptr(&hmx_extbits_cached)->xe2, 0);
	}
	preempt_enable();
}

static void smp_set_hardware(void *info)
{
	struct extbits *extbits = (struct extbits *)info;

	set_hardware(extbits->xe2);
}

static int fault_coproc(struct thread_info *ti)
{
	if (!down_read_trylock(&drv_enabled)) {
		goto out_ok;
	}
	atomic_inc(&coproc_notify_cnt);

	if (!ti->extensions.hmx) {
		atomic_inc(&hmx_refcount);
		ti->extensions.hmx = kmalloc(sizeof(struct hmx_threadinfo), GFP_KERNEL);

		if (!current_thread_info()->extensions.hmx)
			goto out_err;

		goto out_up;  // success

		kfree(ti->extensions.hmx);
out_err:
		atomic_dec(&hmx_refcount);
		force_sig(SIGFPE, current);
	}
out_up:
	up_read(&drv_enabled);
out_ok:
	return NOTIFY_OK;
}

static int hmx_restore_all(struct thread_info *ti)
{
	if (user_mode(ti->regs) && ti->extensions.hmx) {
		set_hardware(1);
	}
	else {
		set_hardware(0);
	}  /* returning thread doesn't use HMX */
	return NOTIFY_OK;
}

static void thread_event_release(struct thread_info *ti)
{
	if (ti->extensions.hmx) {
		kfree(ti->extensions.hmx);
		ti->extensions.hmx = NULL;
		atomic_dec(&hmx_refcount);
	}
}

static int atomic_notify(struct notifier_block *nb, unsigned long action, void *arg)
{
	int ret = NOTIFY_DONE;

	switch (action) {
	case THREAD_EVENT_ENTRY:
		break;
	case THREAD_EVENT_RELEASE:
		{
			struct thread_info *ti = arg;
			thread_event_release(ti);
			break;
		}
	case THREAD_EVENT_SWITCH:
		break;
	case THREAD_EVENT_RESTOREALL:
		ret = hmx_restore_all((struct thread_info *)arg);
		break;
	case THREAD_EVENT_FAULT_COPROC:
		ret = fault_coproc((struct thread_info *)arg);
		break;
	default:
		break;
	}
	return ret;
}

static struct notifier_block atomic_nb = {
	.notifier_call = atomic_notify,
};

/*  interrupts are on  */
static int blocking_notify(struct notifier_block *nb, unsigned long action, void *arg)
{
	switch (action) {
	case THREAD_EVENT_DOWORK:
		break;
	default:
		return NOTIFY_DONE;
	}
	return NOTIFY_OK;
}

static struct notifier_block blocking_nb = {
	.notifier_call = blocking_notify,
};

static int hmx_probe(struct platform_device *pdev)
{
	//struct device_node *node = pdev->dev.of_node;
	int i;
	int ret;
	struct extbits ext;

	for_each_possible_cpu(i) {
		per_cpu(hmx_extbits_cached, i).xe2 = 1;
	}

	ext.xe2 = 0;
	on_each_cpu(smp_set_hardware, &ext, 1);

	//blocking_thread_register_notify(&blocking_nb);
	atomic_thread_register_notify(&atomic_nb);

	init_rwsem(&drv_enabled);

	ret = 0;
	goto out;

out:
	return ret;
}

static int hmx_remove(struct platform_device *pdev)
{
	struct extbits ext;
	int ret;

	if (!down_write_trylock(&drv_enabled)) {
		ret = -EBUSY;
		goto out;
	}

	if (atomic_read(&hmx_refcount) > 0) {
		ret = -EBUSY;
		goto out_upwrite;
	}

	/*
	 * With refcount == 0, nobody should have actively been using HMX at that point.
	 * fault_coproc would be the only point where a thread could add the hmx pointer,
	 * and that should be blocked by &drv_enabled (and it's supposed to be non-blocking).
	 */
	blocking_thread_unregister_notify(&blocking_nb);
	atomic_thread_unregister_notify(&atomic_nb);

	ext.xe2 = 0;
	smp_wmb();
	on_each_cpu(smp_set_hardware, &ext, 1);

	ret = 0;
	goto out;

out_upwrite:
	up_write(&drv_enabled);
out:
	return ret;

}

/* driver Stuff */
static const struct of_device_id hmx_device_id[] = {
	{
		.compatible = "qcom,hexagon-hmx",
	},
	{ }

};
MODULE_DEVICE_TABLE(of, hmx_device_id);

static struct platform_driver hmx_driver = {
	.probe = hmx_probe,
	.remove = hmx_remove,
	.driver = {
		.name = DRIVER_NAME,
		.of_match_table = of_match_ptr(hmx_device_id),
	},
};

static struct attribute *hmx_attrs[] = {
        NULL,
};
ATTRIBUTE_GROUPS(hmx);

static ssize_t refcount_show(struct class *class, struct class_attribute *attr,
                            char *buf)
{
        return sprintf(buf, "%d\n", atomic_read(&hmx_refcount));
}

static ssize_t release_store(struct class *class,
			   struct class_attribute *attr,
                                        const char *buf,
                                        size_t count)
{
	thread_event_release(current_thread_info());
        return count;
}

static ssize_t debug_store(struct class *class,
			   struct class_attribute *attr,
                                        const char *buf,
                                        size_t count)
{
        if (sscanf(buf, "%lu", &hmx_debug) == 1) {
                return count;
        }

        return -EINVAL;
}

static ssize_t debug_show(struct class *class, struct class_attribute *attr,
                            char *buf)
{
        return sprintf(buf, "%lu\n", hmx_debug);
}

static struct class_attribute hmx_class_attrs[] = {
	__ATTR_RW(debug),
	/*  This can/should actually be world writable, but that is against the rules.  */
	__ATTR_WO(release),
	__ATTR_RO(refcount),
        __ATTR_NULL,
};

static struct class hmx_class = {
        .name = "hmx",
        .dev_groups = hmx_groups,
        .class_attrs = hmx_class_attrs
};

static int __init hmx_driver_init(void)
{
	int ret;

	ret = class_register(&hmx_class);
	platform_driver_register(&hmx_driver);
}
module_init(hmx_driver_init);

static void __exit hmx_driver_exit(void)
{
	class_unregister(&hmx_class);
	platform_driver_unregister(&hmx_driver);
}
module_exit(hmx_driver_exit);

MODULE_DESCRIPTION("Hexagon HMX Module");
MODULE_LICENSE("GPL v2");
