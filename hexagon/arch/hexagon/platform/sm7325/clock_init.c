#include <linux/module.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/delay.h>
#include "clock_init.h"


struct hexagon_ss_register registers[] = {
    { .name = "PLL_MODE",                   .offset = 0x0 },
    { .name = "PLL_L_VAL",                  .offset = 0x4 },
    { .name = "PLL_CAL_L_VAL",              .offset = 0x8 },
    { .name = "PLL_USER_CTL",               .offset = 0xC },
    { .name = "PLL_USER_CTL_U",             .offset = 0x10 },
    { .name = "PLL_USER_CTL_U1",            .offset = 0x14 },
    { .name = "PLL_CONFIG_CTL",             .offset = 0x18 },
    { .name = "PLL_CONFIG_CTL_U",           .offset = 0x1C },
    { .name = "PLL_CONFIG_CTL_U1",          .offset = 0x20 },
    { .name = "PLL_TEST_CTL",               .offset = 0x24 },
    { .name = "PLL_TEST_CTL_U",             .offset = 0x28 },
    { .name = "PLL_TEST_CTL_U1",            .offset = 0x2C },
    { .name = "PLL_STATUS",                 .offset = 0x30 },
    { .name = "PLL_FREQ_CTL",               .offset = 0x34 },
    { .name = "PLL_OPMODE",                 .offset = 0x38 },
    { .name = "PLL_STATE",                  .offset = 0x3C },
    { .name = "PLL_ALPHA_VAL",              .offset = 0x40 },
    { .name = "PLL_SPARE",                  .offset = 0x44 },
    { .name = "PLL_SSC_DELTA_ALPHA",        .offset = 0x48 },
    { .name = "PLL_SSC_NUM_STEPS",          .offset = 0x4C },
    { .name = "PLL_SSC_UPDATE_RATE",        .offset = 0x50 },
    { .name = "CORE_CMD_RCGR",              .offset = 0x1020 },
    { .name = "CORE_CFG_RCGR",              .offset = 0x1024 },
    { .name = "CORE_CBCR",                  .offset = 0x1040 },
    { .name = "SLPGEN_CBCR",                .offset = 0x1060 },
    { .name = "L2MEM_SLPGEN_CBCR",          .offset = 0x1080 },
    { .name = "L2ITCM_SLPGEN_CBCR",         .offset = 0x10A0 },
    { .name = "L2VTCM_SLPGEN_CBCR",         .offset = 0x10C0 },
    { .name = "MON_DIV_CDIVR",              .offset = 0x10E0 },
    { .name = "MON_CBCR",                   .offset = 0x1100 },
    { .name = "DEBUG_DIV_CDIVR",            .offset = 0x1144 },
    { .name = "DEBUG_CBCR",                 .offset = 0x1148 },
    { .name = "DEBUG_MUX_MUXR",             .offset = 0x3004 }
};

static void volatile __iomem *mapped_q6_cc_reg;
#define ADDR(REG) (mapped_q6_cc_reg + registers[REG].offset)
#define OFFSET(REG) (registers[REG].offset)

static int __init juice_dsp_init(void)
{
    uint32_t reg_val;
    pr_info("juice_dsp: Juice the clocks\n");

    mapped_q6_cc_reg = ioremap(TURING_QDSP6SS_Q6_CC_REG , Q6_CC_REG_SIZE);
    if (!mapped_q6_cc_reg) {
        pr_err("juice_dsp: Failed to map TURING_QDSP6SS_Q6_CC_REG/0x%x\n",
               TURING_QDSP6SS_Q6_CC_REG);
        return -ENOMEM;
    }

// power-on default values

    writel(0x20485699,  ADDR(PLL_CONFIG_CTL));
    writel(0x00002261,  ADDR(PLL_CONFIG_CTL_U));
    writel(0x329A299C,  ADDR(PLL_CONFIG_CTL_U1));

    writel(0x0,   ADDR(PLL_USER_CTL));
    writel(0x805, ADDR(PLL_USER_CTL_U));
    writel(0x0,   ADDR(PLL_USER_CTL_U1));
    __asm__ __volatile__(BARRIER ::: "memory");

// Setting: Module: TURING_QDSP6SS_Q6_CC_REG | 0x0A340000
    writel(0x0, ADDR(PLL_TEST_CTL));
    writel(0x0, ADDR(PLL_TEST_CTL_U));
    writel(0x0, ADDR(PLL_TEST_CTL_U1));
    __asm__ __volatile__(BARRIER ::: "memory");

// START_PLL

    writel(0x31, ADDR(PLL_L_VAL));
    writel(0x44, ADDR(PLL_CAL_L_VAL));
    __asm__ __volatile__(BARRIER ::: "memory");
    writel(0x0, ADDR(PLL_ALPHA_VAL));

    clear_bits(mapped_q6_cc_reg, OFFSET(PLL_MODE), 0x1);
    clear_bits(mapped_q6_cc_reg, OFFSET(PLL_OPMODE), 0x7);
    set_bits(mapped_q6_cc_reg, OFFSET(PLL_MODE), 0x4);

    reg_val = readl(ADDR(PLL_OPMODE));
    reg_val |= 0x1;
    writel(reg_val, ADDR(PLL_OPMODE));
    __asm__ __volatile__(BARRIER ::: "memory");


    reg_val = readl(ADDR(PLL_MODE));

    u32 timeout = 1000000;
    do {
        udelay(100);
        reg_val = readl(ADDR(PLL_MODE));
    } while (!(reg_val & 0x80000000) && --timeout);

    if (!timeout) {
        printk("juice_dsp: Failed to lock PLL\n");
        goto bail;
    }
    printk("juice_dsp: pll 0x%x, timeout %d\n", reg_val, timeout);

    set_bits(mapped_q6_cc_reg, OFFSET(PLL_USER_CTL), 0x1);  // Enable output clock
    set_bits(mapped_q6_cc_reg, OFFSET(PLL_MODE), 0x1);  // Enable pll_out main

    reg_val = readl(ADDR(CORE_CFG_RCGR));
    reg_val &= ~0x71F;
    reg_val |= 0x201;
    writel(reg_val, ADDR(CORE_CFG_RCGR));
    __asm__ __volatile__(BARRIER ::: "memory");

    reg_val = readl(ADDR(CORE_CMD_RCGR));
    reg_val |= 0x1;
    writel(reg_val, ADDR(CORE_CMD_RCGR));
    __asm__ __volatile__(BARRIER ::: "memory");


bail:
    iounmap(mapped_q6_cc_reg);
    return 0;

}

static void __exit juice_dsp_exit(void)
{
    pr_info("juice_dsp: Exiting module\n");

    if (mapped_q6_cc_reg)
        iounmap(mapped_q6_cc_reg);
}

module_init(juice_dsp_init);
module_exit(juice_dsp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sid Manning");
MODULE_DESCRIPTION("[KODIAK] Juice the clocks Hexagon Linux");
