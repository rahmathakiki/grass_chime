// SPDX-License-Identifier: GPL-2.0
/*
 * Export __alloc_pages() with the v5.15 4-argument signature.
 * Kept out of compat6x.c: 4.19 gfp.h has a 3-argument static inline with the same name.
 */
#include <linux/export.h>
#include <linux/nodemask.h>
#include <linux/types.h>

struct page;
struct page *__alloc_pages_nodemask(gfp_t gfp_mask, unsigned int order,
				   int preferred_nid, nodemask_t *nodemask);

struct page *__alloc_pages(gfp_t gfp, unsigned int order, int preferred_nid,
			   nodemask_t *nodemask)
{
	return __alloc_pages_nodemask(gfp, order, preferred_nid, nodemask);
}
EXPORT_SYMBOL(__alloc_pages);

/* 6.12 memory-profiling variant, same behavior as __alloc_pages */
struct page *__alloc_pages_noprof(gfp_t gfp, unsigned int order,
				  int preferred_nid, nodemask_t *nodemask)
{
	return __alloc_pages_nodemask(gfp, order, preferred_nid, nodemask);
}
EXPORT_SYMBOL(__alloc_pages_noprof);
