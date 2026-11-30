#include <linux/module.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/delay.h>
#include "clock_init.h"


static int __init juice_dsp_init(void)
{
    uint32_t reg_val;
    pr_info("You like-a the juice? No thanks, IQ8275 seems to be fine\n");
    return 0;
}

static void __exit juice_dsp_exit(void)
{
    pr_info("juice_dsp: Exiting module\n");
}

module_init(juice_dsp_init);
module_exit(juice_dsp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sid Manning");
MODULE_DESCRIPTION("[IQ8275] Juice the clocks Hexagon Linux");
