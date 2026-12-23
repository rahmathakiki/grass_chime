// SPDX-License-Identifier: GPL-2.0
/*
 * Diagnostic: write a known pattern into the pstore reserved region at boot,
 * and check it on the next boot before ramoops touches it.
 */
#include <linux/init.h>
#include <asm/cacheflush.h>
#include <linux/io.h>
#include <linux/printk.h>
#include <linux/types.h>

#define CANARY_PHYS	0x643f0000UL
#define CANARY_SIZE	0x1000UL
#define CANARY_MAGIC	0xCA11AB1EU

struct canary_hdr {
	u32 magic;
	u32 seq;
};

static u8 pattern(size_t i, u32 seq)
{
	return (u8)(i * 31 + seq);
}

static int __init canary_init(void)
{
	struct canary_hdr h;
	u8 *base, *data;
	size_t i, bad = 0;
	u32 seq = 0;

	base = memremap(CANARY_PHYS, CANARY_SIZE, MEMREMAP_WB);
	if (!base) {
		pr_err("canary: memremap failed\n");
		return 0;
	}

	memcpy(&h, base, sizeof(h));
	data = base + sizeof(h);
	if (h.magic == CANARY_MAGIC) {
		for (i = 0; i < CANARY_SIZE - sizeof(h); i++)
			if (data[i] != pattern(i, h.seq))
				bad++;
		pr_info("canary: previous boot seq %u, %zu/%lu bytes corrupted\n",
			h.seq, bad, CANARY_SIZE - sizeof(h));
		seq = h.seq + 1;
	} else {
		pr_info("canary: no valid canary (magic 0x%08x)\n", h.magic);
	}

	for (i = 0; i < CANARY_SIZE - sizeof(h); i++)
		data[i] = pattern(i, seq);
	h.magic = CANARY_MAGIC;
	h.seq = seq;
	memcpy(base, &h, sizeof(h));
	__flush_dcache_area(base, CANARY_SIZE);
	memunmap(base);
	return 0;
}
early_initcall(canary_init);
