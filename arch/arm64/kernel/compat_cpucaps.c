// SPDX-License-Identifier: GPL-2.0
/*
 * Sync 4.19 cpu_hwcaps into the v6.6-numbered system_cpucaps, by capability name.
 * Only capabilities that exist in both versions are mapped (25 of 97).
 * The rest stay clear, so modules take their fallback paths.
 */
#include <linux/bitmap.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <asm/cpufeature.h>

extern DECLARE_BITMAP(system_cpucaps, 97);

struct cap_map {
	unsigned int new_bit;	/* v6.6 numbering */
	unsigned int old_bit;	/* 4.19 numbering */
};

static const struct cap_map cap_map[] = {
	{  11,  28 },	/* ARM64_HAS_CACHE_DIC */
	{  12,  27 },	/* ARM64_HAS_CACHE_IDC */
	{  16,  21 },	/* ARM64_HAS_DCPOP */
	{  33,   5 },	/* ARM64_HAS_LSE_ATOMICS */
	{  36,  16 },	/* ARM64_HAS_NO_FPSIMD */
	{  37,   8 },	/* ARM64_HAS_NO_HW_PREFETCH */
	{  38,   4 },	/* ARM64_HAS_PAN */
	{  40,  25 },	/* ARM64_HAS_RAS_EXTN */
	{  43,  32 },	/* ARM64_HAS_STAGE2_FWB */
	{  47,  11 },	/* ARM64_HAS_VIRT_HOST_EXTN */
	{  49,  29 },	/* ARM64_HW_DBM */
	{  52,  31 },	/* ARM64_MISMATCHED_CACHE_TYPE */
	{  63,  22 },	/* ARM64_SVE */
	{  64,  23 },	/* ARM64_UNMAP_KERNEL_AT_EL0 */
	{  65,   7 },	/* ARM64_WORKAROUND_834220 */
	{  66,  26 },	/* ARM64_WORKAROUND_843419 */
	{  67,   2 },	/* ARM64_WORKAROUND_845719 */
	{  68,  19 },	/* ARM64_WORKAROUND_858921 */
	{  86,   6 },	/* ARM64_WORKAROUND_CAVIUM_23154 */
	{  87,  12 },	/* ARM64_WORKAROUND_CAVIUM_27456 */
	{  88,  20 },	/* ARM64_WORKAROUND_CAVIUM_30115 */
	{  91,   0 },	/* ARM64_WORKAROUND_CLEAN_CACHE */
	{  92,   1 },	/* ARM64_WORKAROUND_DEVICE_LOAD_ACQUIRE */
	{  94,  18 },	/* ARM64_WORKAROUND_QCOM_FALKOR_E1003 */
	{  95,  17 },	/* ARM64_WORKAROUND_REPEAT_TLBI */
};

static int __init compat_cpucaps_init(void)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(cap_map); i++)
		if (cpus_have_cap(cap_map[i].old_bit))
			__set_bit(cap_map[i].new_bit, system_cpucaps);
	return 0;
}
late_initcall(compat_cpucaps_init);
