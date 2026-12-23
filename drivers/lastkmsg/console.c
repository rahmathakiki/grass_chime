// SPDX-License-Identifier: GPL-2.0
/*
 * Persistent kernel log in a fixed reserved region.
 * Written on panic/restart/poweroff, read back at boot via /proc/console_dump.
 */
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kmsg_dump.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <asm/cacheflush.h>

#define CON_DUMP_PHYS	0x64300000UL
#define CON_DUMP_SIZE	0x100000UL
#define CON_DUMP_MAGIC	0x504d4b43U

struct con_dump_hdr {
	u32 magic;
	u32 len;
};

static void *con_buf;
static char *con_old;
static size_t con_old_len;
static struct kmsg_dumper con_dumper;

static void con_dump(struct kmsg_dumper *dumper, enum kmsg_dump_reason reason)
{
	struct con_dump_hdr *h = con_buf;
	char *data;
	size_t cap, len = 0;

	if (!con_buf)
		return;

	data = (char *)h + sizeof(*h);
	cap = CON_DUMP_SIZE - sizeof(*h);

	h->magic = 0;
	wmb();
	kmsg_dump_rewind(dumper);
	if (!kmsg_dump_get_buffer(dumper, true, data, cap, &len))
		return;

	h->len = len;
	__flush_dcache_area(con_buf, sizeof(*h) + len);
	wmb();
	h->magic = CON_DUMP_MAGIC;
	__flush_dcache_area(con_buf, sizeof(*h));
}

static int con_show(struct seq_file *m, void *v)
{
	if (con_old_len)
		seq_write(m, con_old, con_old_len);
	return 0;
}

static int con_open(struct inode *inode, struct file *file)
{
	return single_open(file, con_show, NULL);
}

static const struct file_operations con_fops = {
	.open = con_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int __init con_init(void)
{
	struct con_dump_hdr h;

	con_buf = memremap(CON_DUMP_PHYS, CON_DUMP_SIZE, MEMREMAP_WB);
	if (!con_buf) {
		pr_err("console dump: memremap failed\n");
		return 0;
	}

	memcpy(&h, con_buf, sizeof(h));
	if (h.magic == CON_DUMP_MAGIC && h.len <= CON_DUMP_SIZE - sizeof(h)) {
		con_old = vmalloc(h.len);
		if (con_old) {
			memcpy(con_old, (char *)con_buf + sizeof(h), h.len);
			con_old_len = h.len;
		}
	}
	pr_info("console dump: previous boot %zu bytes\n", con_old_len);

	{
		struct con_dump_hdr *hh = con_buf;
		char *d = (char *)hh + sizeof(*hh);
		static const char msg[] = "console_dump: boot marker\n";

		memcpy(d, msg, sizeof(msg) - 1);
		hh->len = sizeof(msg) - 1;
		hh->magic = CON_DUMP_MAGIC;
		__flush_dcache_area(con_buf, sizeof(*hh) + hh->len);
	}

	con_dumper.dump = con_dump;
	con_dumper.max_reason = KMSG_DUMP_POWEROFF;
	kmsg_dump_register(&con_dumper);

	proc_create("console_dump", 0444, NULL, &con_fops);
	return 0;
}
late_initcall(con_init);
