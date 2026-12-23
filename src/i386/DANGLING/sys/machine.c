#include <stdint.h>

#define LDG_SYS_MACHINE_ORDER_PROBE 0x0102U
#define LDG_SYS_MACHINE_ORDER_LOW_BYTE 0x02U
#define LDG_SYS_MACHINE_LEAF_VENDOR 0U
#define LDG_SYS_MACHINE_LEAF_FEATURE 1U
#define LDG_SYS_MACHINE_LEAF_EXT_MAX 0x80000000U
#define LDG_SYS_MACHINE_LEAF_BRAND_FIRST 0x80000002U
#define LDG_SYS_MACHINE_LEAF_BRAND_LAST 0x80000004U
#define LDG_SYS_MACHINE_SUBLEAF_NONE 0U
#define LDG_SYS_MACHINE_REG_WIDTH 4U
#define LDG_SYS_MACHINE_LEAF_TXT_LEN 16U
#define LDG_SYS_MACHINE_VENDOR_LEN 12U
#define LDG_SYS_MACHINE_BRAND_LEN 48U
#define LDG_SYS_MACHINE_SIG_FIELD_MASK 0xFU
#define LDG_SYS_MACHINE_SIG_MODEL_SHIFT 4
#define LDG_SYS_MACHINE_SIG_LINEAGE_SHIFT 8
#define LDG_SYS_MACHINE_SIG_EXT_MODEL_SHIFT 16
#define LDG_SYS_MACHINE_SIG_EXT_LINEAGE_SHIFT 20
#define LDG_SYS_MACHINE_SIG_EXT_LINEAGE_MASK 0xFFU
#define LDG_SYS_MACHINE_LINEAGE_EXT 0xFU
#define LDG_SYS_MACHINE_LINEAGE_P6 6U
#define LDG_SYS_MACHINE_LINEAGE_386 3U
#define LDG_SYS_MACHINE_LINEAGE_486 4U
#define LDG_SYS_MACHINE_ROM_DATE_ADDR 0xFFFF5U
#define LDG_SYS_MACHINE_ROM_DATE_LEN 8U
#define LDG_SYS_MACHINE_ROM_PFORM_CLASS_ADDR 0xFFFFEU
#define LDG_SYS_MACHINE_ROM_COMPAQ_ADDR 0xFFFEAU
#define LDG_SYS_MACHINE_ROM_COMPAQ_TXT "COMPAQ"
#define LDG_SYS_MACHINE_ROM_COMPAQ_LEN 6U
#define LDG_SYS_MACHINE_ROM_SIG_CUNT 1U
#define LDG_SYS_MACHINE_ROM_SIG_MAX 16U
#define LDG_SYS_MACHINE_FEATURE_PSE LDG_BIT(3)
#define LDG_SYS_MACHINE_FEATURE_PAE LDG_BIT(6)
#define LDG_SYS_MACHINE_PG_DIR_SHIFT 22
#define LDG_SYS_MACHINE_PG_TABLE_SHIFT 12
#define LDG_SYS_MACHINE_PG_IDX_MASK 0x3FFU
#define LDG_SYS_MACHINE_PG_FRAME_MASK 0xFFFFF000U
#define LDG_SYS_MACHINE_PG_PRESENT LDG_BIT(0)
#define LDG_SYS_MACHINE_PG_SIZE LDG_BIT(7)
#define LDG_SYS_MACHINE_BYTE_WIDTH 1U
#define LDG_SYS_MACHINE_ROM_VIDEO_ADDR 0xC0000U
#define LDG_SYS_MACHINE_ROM_VIDEO_SIG_FIRST 0x55U
#define LDG_SYS_MACHINE_ROM_VIDEO_SIG_SECOND 0xAAU
#define LDG_SYS_MACHINE_ROM_VIDEO_SIG_SECOND_POS 1U
#define LDG_SYS_MACHINE_ROM_VIDEO_SCAN_FIRST 4U
#define LDG_SYS_MACHINE_ROM_VIDEO_SCAN_LEN 256U
#define LDG_SYS_MACHINE_ROM_VIDEO_TXT_RUN_MIN 8U
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_PTR_POS 0x18U
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_TXT "PCIR"
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_TXT_LEN 4U
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_MAKER_POS 4U
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_DEV_POS 6U
#define LDG_SYS_MACHINE_ROM_VIDEO_PCI_LEN 8U
#define LDG_SYS_MACHINE_BDA_MODE_ADDR 0x449U
#define LDG_SYS_MACHINE_BDA_COLS_ADDR 0x44AU
#define LDG_SYS_MACHINE_BDA_ROWS_ADDR 0x484U
#define LDG_SYS_MACHINE_BDA_VIDEO_LEN 0x3CU
#define LDG_SYS_MACHINE_BDA_ROWS_DEFAULT 25U
#define LDG_SYS_MACHINE_BDA_ROWS_BIAS 1U
#define LDG_SYS_MACHINE_VGA_MODE_MASK 0x7FU
#define LDG_SYS_MACHINE_VGA_MODE_TXT_LAST 0x03U
#define LDG_SYS_MACHINE_VGA_MODE_TXT_MONO 0x07U
#define LDG_SYS_MACHINE_VGA_MODE_CGA_COLOR 0x04U
#define LDG_SYS_MACHINE_VGA_MODE_CGA_GRAY 0x05U
#define LDG_SYS_MACHINE_VGA_MODE_CGA_MONO 0x06U
#define LDG_SYS_MACHINE_VGA_MODE_EGA_LOW 0x0DU
#define LDG_SYS_MACHINE_VGA_MODE_EGA_MID 0x0EU
#define LDG_SYS_MACHINE_VGA_MODE_EGA_MONO 0x0FU
#define LDG_SYS_MACHINE_VGA_MODE_EGA_HIGH 0x10U
#define LDG_SYS_MACHINE_VGA_MODE_VGA_MONO 0x11U
#define LDG_SYS_MACHINE_VGA_MODE_VGA_HIGH 0x12U
#define LDG_SYS_MACHINE_VGA_MODE_VGA_PALETTE 0x13U
#define LDG_SYS_MACHINE_VGA_MODE_CUNT 10U
#define LDG_SYS_MACHINE_VGA_WIDTH_LOW 320U
#define LDG_SYS_MACHINE_VGA_WIDTH_HIGH 640U
#define LDG_SYS_MACHINE_VGA_HEIGHT_CGA 200U
#define LDG_SYS_MACHINE_VGA_HEIGHT_EGA 350U
#define LDG_SYS_MACHINE_VGA_HEIGHT_VGA 480U
#define LDG_SYS_MACHINE_VGA_DEPTH_MONO 1U
#define LDG_SYS_MACHINE_VGA_DEPTH_CGA 2U
#define LDG_SYS_MACHINE_VGA_DEPTH_PLANAR 4U
#define LDG_SYS_MACHINE_VGA_DEPTH_PALETTE 8U
#define LDG_SYS_MACHINE_VGA_PITCH_PLANAR_LOW 40U
#define LDG_SYS_MACHINE_VGA_PITCH_HIGH 80U
#define LDG_SYS_MACHINE_VGA_PITCH_PALETTE 320U
#define LDG_SYS_MACHINE_VGA_TXT_CELL_DEPTH 16U
#define LDG_SYS_MACHINE_VGA_TXT_CELL_WIDTH 2U
#define LDG_SYS_MACHINE_FBO_TXT_COLOR 0xB8000U
#define LDG_SYS_MACHINE_FBO_TXT_MONO 0xB0000U
#define LDG_SYS_MACHINE_FBO_CGA 0xB8000U
#define LDG_SYS_MACHINE_FBO_EGA 0xA0000U

#include <dangling/sys/machine.h>
#include <dangling/arch/i386/cpuid.h>
#include <dangling/arch/i386/cpu.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>
#include <dangling/str/str.h>

typedef struct ldg_sys_machine_rom_sig
{
    char txt[LDG_SYS_MACHINE_ROM_SIG_MAX];
    uint32_t addr;
    uint32_t len;
} ldg_sys_machine_rom_sig_t;

typedef struct ldg_sys_machine_vga_mode
{
    uint32_t mode;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t pitch;
    uint32_t fbo_addr;
} ldg_sys_machine_vga_mode_t;

static ldg_sys_machine_byte_order_t sys_machine_byte_order_get(void)
{
    uint16_t probe = LDG_SYS_MACHINE_ORDER_PROBE;
    const uint8_t *first = (const uint8_t *)(const void *)&probe;

    if (*first == LDG_SYS_MACHINE_ORDER_LOW_BYTE) { return LDG_SYS_MACHINE_BYTE_ORDER_LITTLE; }

    return LDG_SYS_MACHINE_BYTE_ORDER_BIG;
}

static void sys_machine_sig_rd(ldg_sys_machine_cpu_t *out)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint32_t toggled = 0;
    uint32_t lineage = 0;
    uint32_t model = 0;

    out->lineage = UINT32_MAX;
    out->model = UINT32_MAX;
    out->stepping = UINT32_MAX;

    if (ldg_cpuid_eflags_probe(&toggled) != LDG_ERR_AOK) { return; }

    if ((toggled & LDG_CPUID_EFLAGS_AC) == 0)
    {
        out->lineage = LDG_SYS_MACHINE_LINEAGE_386;
        return;
    }

    if ((toggled & LDG_CPUID_EFLAGS_ID) == 0)
    {
        out->lineage = LDG_SYS_MACHINE_LINEAGE_486;
        return;
    }

    if (ldg_cpuid(LDG_SYS_MACHINE_LEAF_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs) != LDG_ERR_AOK) { return; }

    lineage = (regs.eax >> LDG_SYS_MACHINE_SIG_LINEAGE_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK;
    model = (regs.eax >> LDG_SYS_MACHINE_SIG_MODEL_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK;

    if (lineage == LDG_SYS_MACHINE_LINEAGE_EXT || lineage == LDG_SYS_MACHINE_LINEAGE_P6) { model |= ((regs.eax >> LDG_SYS_MACHINE_SIG_EXT_MODEL_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK) << LDG_SYS_MACHINE_SIG_MODEL_SHIFT; }

    if (lineage == LDG_SYS_MACHINE_LINEAGE_EXT) { lineage += (regs.eax >> LDG_SYS_MACHINE_SIG_EXT_LINEAGE_SHIFT) & LDG_SYS_MACHINE_SIG_EXT_LINEAGE_MASK; }

    out->lineage = lineage;
    out->model = model;
    out->stepping = regs.eax & LDG_SYS_MACHINE_SIG_FIELD_MASK;
}

static uint32_t sys_machine_regs_st(char *dst, const ldg_cpuid_regs_t *regs)
{
    uint32_t ret = 0;

    ret = ldg_mem_cpy(&dst[0], &regs->eax, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(&dst[LDG_SYS_MACHINE_REG_WIDTH], &regs->ebx, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(&dst[LDG_SYS_MACHINE_REG_WIDTH + LDG_SYS_MACHINE_REG_WIDTH], &regs->ecx, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_mem_cpy(&dst[LDG_SYS_MACHINE_REG_WIDTH + LDG_SYS_MACHINE_REG_WIDTH + LDG_SYS_MACHINE_REG_WIDTH], &regs->edx, LDG_SYS_MACHINE_REG_WIDTH);
}

static uint32_t sys_machine_cpuid_txt_rd(ldg_sys_machine_cpu_t *out)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    ldg_cpuid_regs_t vendor = LDG_STRUCT_ZERO_INIT;
    uint32_t leaf = 0;
    uint32_t pos = 0;
    uint32_t ret = 0;

    ret = ldg_cpuid(LDG_SYS_MACHINE_LEAF_VENDOR, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
    if (ret != LDG_ERR_AOK) { return ret; }

    vendor.eax = regs.ebx;
    vendor.ebx = regs.edx;
    vendor.ecx = regs.ecx;

    ret = sys_machine_regs_st(out->vendor, &vendor);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->vendor[LDG_SYS_MACHINE_VENDOR_LEN] = LDG_STR_TERM;

    ret = ldg_cpuid(LDG_SYS_MACHINE_LEAF_EXT_MAX, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (regs.eax < LDG_SYS_MACHINE_LEAF_BRAND_LAST) { return LDG_ERR_AOK; }

    for (leaf = LDG_SYS_MACHINE_LEAF_BRAND_FIRST; leaf <= LDG_SYS_MACHINE_LEAF_BRAND_LAST; leaf++)
    {
        ret = ldg_cpuid(leaf, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
        if (ret != LDG_ERR_AOK) { return ret; }

        ret = sys_machine_regs_st(&out->brand[pos], &regs);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        pos += LDG_SYS_MACHINE_LEAF_TXT_LEN;
    }

    out->brand[LDG_SYS_MACHINE_BRAND_LEN] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_pg_ext_get(uint32_t *out)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint32_t toggled = 0;
    uint32_t ret = 0;

    *out = 0;

    ret = ldg_cpuid_eflags_probe(&toggled);
    if (ret != LDG_ERR_AOK) { return ret; }

    if ((toggled & LDG_CPUID_EFLAGS_ID) == 0) { return LDG_ERR_AOK; }

    ret = ldg_cpuid(LDG_SYS_MACHINE_LEAF_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
    if (ret != LDG_ERR_AOK) { return ret; }

    if ((regs.edx & (LDG_SYS_MACHINE_FEATURE_PSE | LDG_SYS_MACHINE_FEATURE_PAE)) == 0) { return LDG_ERR_AOK; }

    ret = ldg_cpu_cr4_get(out);
    if (ret != LDG_ERR_AOK)
    {
        *out = 0;
        return ret;
    }

    *out &= (LDG_CPU_CR4_PSE | LDG_CPU_CR4_PAE);

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_page_ck(uint32_t addr, uint32_t cr3, uint32_t ext)
{
    const volatile uint32_t *dir = (const volatile uint32_t *)(uintptr_t)(cr3 & LDG_SYS_MACHINE_PG_FRAME_MASK);
    const volatile uint32_t *table = 0x0;
    uint32_t pde = 0;
    uint32_t pte = 0;

    pde = dir[(addr >> LDG_SYS_MACHINE_PG_DIR_SHIFT) & LDG_SYS_MACHINE_PG_IDX_MASK];
    if ((pde & LDG_SYS_MACHINE_PG_PRESENT) == 0) { return LDG_ERR_NOT_FOUND; }

    if ((pde & LDG_SYS_MACHINE_PG_SIZE) != 0 && (ext & LDG_CPU_CR4_PSE) != 0) { return LDG_ERR_AOK; }

    table = (const volatile uint32_t *)(uintptr_t)(pde & LDG_SYS_MACHINE_PG_FRAME_MASK);

    pte = table[(addr >> LDG_SYS_MACHINE_PG_TABLE_SHIFT) & LDG_SYS_MACHINE_PG_IDX_MASK];
    if ((pte & LDG_SYS_MACHINE_PG_PRESENT) == 0) { return LDG_ERR_NOT_FOUND; }

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_range_ck(uint32_t addr, uint32_t len)
{
    uint32_t cr0 = 0;
    uint32_t cr3 = 0;
    uint32_t ext = 0;
    uint32_t ret = 0;

    if (len == 0) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_cpu_cr0_get(&cr0);
    if (ret != LDG_ERR_AOK) { return ret; }

    if ((cr0 & LDG_CPU_CR0_PG) == 0) { return LDG_ERR_AOK; }

    ret = ldg_cpu_cr3_get(&cr3);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = sys_machine_pg_ext_get(&ext);
    if (ret != LDG_ERR_AOK) { return ret; }

    if ((ext & LDG_CPU_CR4_PAE) != 0) { return LDG_ERR_UNSUPPORTED; }

    ret = sys_machine_page_ck(addr, cr3, ext);
    if (ret != LDG_ERR_AOK) { return ret; }

    return sys_machine_page_ck(addr + len - LDG_SYS_MACHINE_BYTE_WIDTH, cr3, ext);
}

static void sys_machine_rom_txt_cpy(char *dst, uint32_t cap, uint32_t addr, uint32_t len)
{
    const volatile uint8_t *rom = (const volatile uint8_t *)(uintptr_t)addr;
    uint32_t idx = 0;
    uint8_t byte = 0;

    for (idx = 0; idx < len && idx + LDG_STR_TERM_SIZE < cap; idx++)
    {
        byte = rom[idx];
        dst[idx] = (byte >= LDG_ASCII_PRINTABLE_MIN && byte <= LDG_ASCII_PRINTABLE_MAX) ? (char)byte : LDG_ASCII_NONPRINTABLE_CHAR;
    }

    dst[idx] = LDG_STR_TERM;
}

static uint8_t sys_machine_rom_sig_match_is(const ldg_sys_machine_rom_sig_t *sig)
{
    const volatile uint8_t *rom = (const volatile uint8_t *)(uintptr_t)sig->addr;
    uint32_t idx = 0;

    for (idx = 0; idx < sig->len; idx++) { if (rom[idx] != (uint8_t)sig->txt[idx]) { return LDG_TRUTH_FALSE; } }

    return LDG_TRUTH_TRUE;
}

static void sys_machine_board_rd(ldg_sys_machine_board_t *out)
{
    ldg_sys_machine_rom_sig_t sig[LDG_SYS_MACHINE_ROM_SIG_CUNT] = { { LDG_SYS_MACHINE_ROM_COMPAQ_TXT, LDG_SYS_MACHINE_ROM_COMPAQ_ADDR, LDG_SYS_MACHINE_ROM_COMPAQ_LEN } };
    char date[LDG_SYS_MACHINE_ROM_DATE_LEN + LDG_STR_TERM_SIZE] = LDG_ARR_ZERO_INIT;
    const volatile uint8_t *pform_class = (const volatile uint8_t *)(uintptr_t)LDG_SYS_MACHINE_ROM_PFORM_CLASS_ADDR;
    uint32_t idx = 0;

    out->pform_class = UINT8_MAX;
    out->firmware_date = UINT32_MAX;

    if (sys_machine_range_ck(LDG_SYS_MACHINE_ROM_PFORM_CLASS_ADDR, LDG_SYS_MACHINE_BYTE_WIDTH) == LDG_ERR_AOK) { out->pform_class = *pform_class; }

    if (sys_machine_range_ck(LDG_SYS_MACHINE_ROM_DATE_ADDR, LDG_SYS_MACHINE_ROM_DATE_LEN) == LDG_ERR_AOK)
    {
        sys_machine_rom_txt_cpy(date, (uint32_t)sizeof(date), LDG_SYS_MACHINE_ROM_DATE_ADDR, LDG_SYS_MACHINE_ROM_DATE_LEN);

        if (ldg_sys_machine_firmware_date_parse(date, LDG_SYS_MACHINE_ROM_DATE_LEN, &out->firmware_date) != LDG_ERR_AOK) { out->firmware_date = UINT32_MAX; }
    }

    for (idx = 0; idx < LDG_SYS_MACHINE_ROM_SIG_CUNT; idx++)
    {
        if (sys_machine_range_ck(sig[idx].addr, sig[idx].len) != LDG_ERR_AOK) { continue; }

        if (sys_machine_rom_sig_match_is(&sig[idx]) != LDG_TRUTH_TRUE) { continue; }

        sys_machine_rom_txt_cpy(out->maker, LDG_SYS_MACHINE_TXT_MAX, sig[idx].addr, sig[idx].len);
        break;
    }
}

static uint16_t sys_machine_mem_word_get(uint32_t addr)
{
    const volatile uint8_t *rom = (const volatile uint8_t *)(uintptr_t)addr;

    return (uint16_t)((uint16_t)rom[0] | (uint16_t)((uint16_t)rom[LDG_SYS_MACHINE_BYTE_WIDTH] << LDG_BYTE_BITS));
}

static void sys_machine_video_rom_pci_rd(ldg_sys_machine_video_t *out)
{
    ldg_sys_machine_rom_sig_t sig = LDG_STRUCT_ZERO_INIT;
    uint32_t pci = 0;

    pci = LDG_SYS_MACHINE_ROM_VIDEO_ADDR + (uint32_t)sys_machine_mem_word_get(LDG_SYS_MACHINE_ROM_VIDEO_ADDR + LDG_SYS_MACHINE_ROM_VIDEO_PCI_PTR_POS);
    if (sys_machine_range_ck(pci, LDG_SYS_MACHINE_ROM_VIDEO_PCI_LEN) != LDG_ERR_AOK) { return; }

    if (ldg_str_rbrcpy(sig.txt, LDG_SYS_MACHINE_ROM_VIDEO_PCI_TXT, LDG_SYS_MACHINE_ROM_SIG_MAX) != LDG_ERR_AOK) { return; }

    sig.addr = pci;
    sig.len = LDG_SYS_MACHINE_ROM_VIDEO_PCI_TXT_LEN;

    if (sys_machine_rom_sig_match_is(&sig) != LDG_TRUTH_TRUE) { return; }

    out->maker_id = (uint32_t)sys_machine_mem_word_get(pci + LDG_SYS_MACHINE_ROM_VIDEO_PCI_MAKER_POS);
    out->dev_id = (uint32_t)sys_machine_mem_word_get(pci + LDG_SYS_MACHINE_ROM_VIDEO_PCI_DEV_POS);

    if (ldg_sys_machine_video_maker_get(out->maker_id, out->maker, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->maker[0] = LDG_STR_TERM; }
}

static void sys_machine_video_rom_txt_rd(ldg_sys_machine_video_t *out)
{
    const volatile uint8_t *rom = (const volatile uint8_t *)(uintptr_t)LDG_SYS_MACHINE_ROM_VIDEO_ADDR;
    uint32_t idx = 0;
    uint32_t start = 0;
    uint32_t run = 0;
    uint8_t byte = 0;

    for (idx = LDG_SYS_MACHINE_ROM_VIDEO_SCAN_FIRST; idx < LDG_SYS_MACHINE_ROM_VIDEO_SCAN_LEN; idx++)
    {
        byte = rom[idx];

        if (byte < LDG_ASCII_PRINTABLE_MIN || byte > LDG_ASCII_PRINTABLE_MAX)
        {
            if (run >= LDG_SYS_MACHINE_ROM_VIDEO_TXT_RUN_MIN) { break; }

            run = 0;
            continue;
        }

        if (run == 0 && byte == LDG_ASCII_SPACE) { continue; }

        if (run == 0) { start = idx; }

        run++;
    }

    if (run < LDG_SYS_MACHINE_ROM_VIDEO_TXT_RUN_MIN) { return; }

    sys_machine_rom_txt_cpy(out->model, LDG_SYS_MACHINE_TXT_MAX, LDG_SYS_MACHINE_ROM_VIDEO_ADDR + start, run);
}

static void sys_machine_video_adapter_rd(ldg_sys_machine_video_t *out)
{
    const volatile uint8_t *rom = (const volatile uint8_t *)(uintptr_t)LDG_SYS_MACHINE_ROM_VIDEO_ADDR;

    if (sys_machine_range_ck(LDG_SYS_MACHINE_ROM_VIDEO_ADDR, LDG_SYS_MACHINE_ROM_VIDEO_SCAN_LEN) != LDG_ERR_AOK) { return; }

    if (rom[0] != LDG_SYS_MACHINE_ROM_VIDEO_SIG_FIRST || rom[LDG_SYS_MACHINE_ROM_VIDEO_SIG_SECOND_POS] != LDG_SYS_MACHINE_ROM_VIDEO_SIG_SECOND) { return; }

    sys_machine_video_rom_pci_rd(out);
    sys_machine_video_rom_txt_rd(out);
}

static void sys_machine_video_mode_rd(ldg_sys_machine_video_t *out)
{
    ldg_sys_machine_vga_mode_t table[LDG_SYS_MACHINE_VGA_MODE_CUNT] = {
        { LDG_SYS_MACHINE_VGA_MODE_CGA_COLOR, LDG_SYS_MACHINE_VGA_WIDTH_LOW, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_CGA, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_CGA },
        { LDG_SYS_MACHINE_VGA_MODE_CGA_GRAY, LDG_SYS_MACHINE_VGA_WIDTH_LOW, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_CGA, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_CGA },
        { LDG_SYS_MACHINE_VGA_MODE_CGA_MONO, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_MONO, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_CGA },
        { LDG_SYS_MACHINE_VGA_MODE_EGA_LOW, LDG_SYS_MACHINE_VGA_WIDTH_LOW, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_PLANAR, LDG_SYS_MACHINE_VGA_PITCH_PLANAR_LOW, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_EGA_MID, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_PLANAR, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_EGA_MONO, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_EGA, LDG_SYS_MACHINE_VGA_DEPTH_MONO, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_EGA_HIGH, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_EGA, LDG_SYS_MACHINE_VGA_DEPTH_PLANAR, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_VGA_MONO, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_VGA, LDG_SYS_MACHINE_VGA_DEPTH_MONO, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_VGA_HIGH, LDG_SYS_MACHINE_VGA_WIDTH_HIGH, LDG_SYS_MACHINE_VGA_HEIGHT_VGA, LDG_SYS_MACHINE_VGA_DEPTH_PLANAR, LDG_SYS_MACHINE_VGA_PITCH_HIGH, LDG_SYS_MACHINE_FBO_EGA },
        { LDG_SYS_MACHINE_VGA_MODE_VGA_PALETTE, LDG_SYS_MACHINE_VGA_WIDTH_LOW, LDG_SYS_MACHINE_VGA_HEIGHT_CGA, LDG_SYS_MACHINE_VGA_DEPTH_PALETTE, LDG_SYS_MACHINE_VGA_PITCH_PALETTE, LDG_SYS_MACHINE_FBO_EGA }
    };
    const volatile uint8_t *mode = (const volatile uint8_t *)(uintptr_t)LDG_SYS_MACHINE_BDA_MODE_ADDR;
    const volatile uint8_t *rows = (const volatile uint8_t *)(uintptr_t)LDG_SYS_MACHINE_BDA_ROWS_ADDR;
    uint32_t curr = 0;
    uint32_t cols = 0;
    uint32_t idx = 0;

    if (sys_machine_range_ck(LDG_SYS_MACHINE_BDA_MODE_ADDR, LDG_SYS_MACHINE_BDA_VIDEO_LEN) != LDG_ERR_AOK) { return; }

    curr = (uint32_t)*mode & LDG_SYS_MACHINE_VGA_MODE_MASK;

    if (curr <= LDG_SYS_MACHINE_VGA_MODE_TXT_LAST || curr == LDG_SYS_MACHINE_VGA_MODE_TXT_MONO)
    {
        cols = (uint32_t)sys_machine_mem_word_get(LDG_SYS_MACHINE_BDA_COLS_ADDR);

        out->mode = LDG_SYS_MACHINE_VIDEO_MODE_TXT;
        out->mode_width = cols;
        out->mode_height = (*rows != 0) ? (uint32_t)*rows + LDG_SYS_MACHINE_BDA_ROWS_BIAS : LDG_SYS_MACHINE_BDA_ROWS_DEFAULT;
        out->mode_depth = LDG_SYS_MACHINE_VGA_TXT_CELL_DEPTH;
        out->mode_pitch = cols * LDG_SYS_MACHINE_VGA_TXT_CELL_WIDTH;
        out->fbo_addr = (curr == LDG_SYS_MACHINE_VGA_MODE_TXT_MONO) ? LDG_SYS_MACHINE_FBO_TXT_MONO : LDG_SYS_MACHINE_FBO_TXT_COLOR;
        return;
    }

    for (idx = 0; idx < LDG_SYS_MACHINE_VGA_MODE_CUNT; idx++)
    {
        if (table[idx].mode != curr) { continue; }

        out->mode = LDG_SYS_MACHINE_VIDEO_MODE_PXL;
        out->mode_width = table[idx].width;
        out->mode_height = table[idx].height;
        out->mode_depth = table[idx].depth;
        out->mode_pitch = table[idx].pitch;
        out->fbo_addr = table[idx].fbo_addr;
        return;
    }
}

uint32_t ldg_sys_machine_cpu_get(ldg_sys_machine_cpu_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_cpu_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->arch = LDG_SYS_MACHINE_ARCH_I386;
    out->tsc_freq = UINT64_MAX;
    out->cache_l1_width = UINT64_MAX;
    out->cache_l2_width = UINT64_MAX;
    out->cache_l3_width = UINT64_MAX;
    out->cache_ln_width = UINT64_MAX;
    out->logical_cunt = UINT32_MAX;
    out->core_cunt = UINT32_MAX;
    out->tsc_invariant = LDG_TRUTH_INDETERMINATE;
    out->hypervisor = LDG_TRUTH_INDETERMINATE;

    sys_machine_sig_rd(out);

    if (sys_machine_cpuid_txt_rd(out) != LDG_ERR_AOK)
    {
        out->vendor[0] = LDG_STR_TERM;
        out->brand[0] = LDG_STR_TERM;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_machine_get(ldg_sys_machine_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_sys_machine_cpu_get(&out->cpu);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->mem.total = UINT64_MAX;
    out->mem.avail = UINT64_MAX;
    out->mem.page_size = UINT64_MAX;
    out->mem.page_huge_size = UINT64_MAX;
    out->layer.kind = LDG_SYS_MACHINE_LAYER_BARE;
    out->layer.container = LDG_TRUTH_FALSE;
    out->io.serial_cunt = UINT32_MAX;
    out->io.hid_cunt = UINT32_MAX;
    out->io.midi_in_cunt = UINT32_MAX;
    out->io.midi_out_cunt = UINT32_MAX;
    out->io.kb_cunt = UINT32_MAX;
    out->io.net_interface_cunt = UINT32_MAX;
    out->time.epoch = UINT64_MAX;
    out->time.monotonic = UINT64_MAX;
    out->time.uptime = UINT64_MAX;
    out->time.boot_epoch = UINT64_MAX;
    out->time.utc_offset = UINT64_MAX;

    sys_machine_board_rd(&out->board);

    ret = ldg_sys_machine_video_rst(&out->video);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sys_machine_video_adapter_rd(&out->video);
    sys_machine_video_mode_rd(&out->video);

    out->firmware = (out->board.firmware_date != UINT32_MAX) ? (uint32_t)LDG_SYS_MACHINE_FIRMWARE_BIOS : (uint32_t)LDG_SYS_MACHINE_FIRMWARE_INDETERMINATE;
    out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE;
    out->battery_lvl = UINT8_MAX;
    out->elevated = LDG_TRUTH_INDETERMINATE;
    out->rev = LDG_SYS_MACHINE_REV;
    out->ptr_width = (uint32_t)(sizeof(void *) * LDG_BYTE_BITS);
    out->byte_order = (uint32_t)sys_machine_byte_order_get();

    return LDG_ERR_AOK;
}
