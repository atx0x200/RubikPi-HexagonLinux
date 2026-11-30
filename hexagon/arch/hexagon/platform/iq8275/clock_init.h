
#define TURING_QDSP6SS_Q6_CC_REG  0x0A340000U
#define Q6_CC_REG_SIZE               0x10000U

enum {
    PLL_MODE,
    PLL_L_VAL,
    PLL_CAL_L_VAL,
    PLL_USER_CTL,
    PLL_USER_CTL_U,
    PLL_USER_CTL_U1,
    PLL_CONFIG_CTL,
    PLL_CONFIG_CTL_U,
    PLL_CONFIG_CTL_U1,
    PLL_TEST_CTL,
    PLL_TEST_CTL_U,
    PLL_TEST_CTL_U1,
    PLL_STATUS,
    PLL_FREQ_CTL,
    PLL_OPMODE,
    PLL_STATE,
    PLL_ALPHA_VAL,
    PLL_SPARE,
    PLL_SSC_DELTA_ALPHA,
    PLL_SSC_NUM_STEPS,
    PLL_SSC_UPDATE_RATE,
    CORE_CMD_RCGR,
    CORE_CFG_RCGR,
    CORE_CBCR,
    SLPGEN_CBCR,
    L2MEM_SLPGEN_CBCR,
    L2ITCM_SLPGEN_CBCR,
    L2VTCM_SLPGEN_CBCR,
    MON_DIV_CDIVR,
    MON_CBCR,
    DEBUG_DIV_CDIVR,
    DEBUG_CBCR,
    DEBUG_MUX_MUXR
};

#ifdef __hexagon__
#define BARRIER "barrier"
#else
#define BARRIER "dsb ish"
#endif

struct hexagon_ss_register {
	const char *name;
	u32 offset;
};

static inline void clear_bits(volatile void __iomem *base,
                              uint32_t offset, uint32_t val_mask)
{
    uint32_t reg_val = readl(base + offset);
    reg_val &= ~val_mask;
    writel(reg_val, base + offset);
    __asm__ __volatile__(BARRIER ::: "memory");
}

static inline void set_bits(volatile void __iomem *base,
                            uint32_t offset, uint32_t val_mask)
{
    uint32_t reg_val = readl(base + offset);
    reg_val |= val_mask;
    writel(reg_val, base + offset);
    __asm__ __volatile__(BARRIER ::: "memory");
}

static inline void set_pll_opmode(volatile void __iomem *base)
{
    uint32_t offset = 0x38;
    uint32_t reg_val = readl(base + offset);
    reg_val |= 0x1;
    writel(reg_val, base + offset);
    __asm__ __volatile__(BARRIER ::: "memory");
}
