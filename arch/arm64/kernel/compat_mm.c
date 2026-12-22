// SPDX-License-Identifier: GPL-2.0
/*
 * arm64 mm variables from v5.4, derived from the 4.19 layout at late init.
 */
#include <linux/export.h>
#include <linux/init.h>
#include <linux/mm.h>
#include <linux/types.h>
#include <asm/memory.h>
#include <asm/page.h>

/* 4.19 defines vmemmap as a macro; v5.4 exports it as a variable */
#undef vmemmap

s64 physvirt_offset;
EXPORT_SYMBOL(physvirt_offset);

u64 vabits_actual;
EXPORT_SYMBOL(vabits_actual);

struct page *vmemmap;
EXPORT_SYMBOL(vmemmap);

static int __init compat_mm_init(void)
{
	vabits_actual = VA_BITS;
	physvirt_offset = PHYS_OFFSET - PAGE_OFFSET;
	vmemmap = (struct page *)VMEMMAP_START - (memstart_addr >> PAGE_SHIFT);
	return 0;
}
late_initcall(compat_mm_init);

/* not in mainline 5.10: KPTI non-global mappings disabled */
bool arm64_use_ng_mappings;
EXPORT_SYMBOL(arm64_use_ng_mappings);

#include <asm/cacheflush.h>
#include <linux/memblock.h>
#include <linux/pfn.h>

/* v5.10 asm helper: clean D-cache to PoU and invalidate I-cache */
void caches_clean_inval_pou(unsigned long start, unsigned long end)
{
	flush_icache_range(start, end);
}
EXPORT_SYMBOL(caches_clean_inval_pou);

/* v5.10 pfn_is_map_memory() */
bool pfn_is_map_memory(unsigned long pfn)
{
	return memblock_is_map_memory(PFN_PHYS(pfn));
}
EXPORT_SYMBOL(pfn_is_map_memory);
