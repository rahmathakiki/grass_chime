// SPDX-License-Identifier: GPL-2.0
/*
 * Port of v5.15 mm/mmap_lock.c to 4.19.
 * local_lock replaced by preempt_disable (local_lock is not in 4.19).
 */
#define CREATE_TRACE_POINTS
#include <trace/events/mmap_lock.h>

#include <linux/cgroup.h>
#include <linux/export.h>
#include <linux/memcontrol.h>
#include <linux/mm_types.h>
#include <linux/percpu.h>
#include <linux/preempt.h>

EXPORT_TRACEPOINT_SYMBOL(mmap_lock_start_locking);
EXPORT_TRACEPOINT_SYMBOL(mmap_lock_acquire_returned);
EXPORT_TRACEPOINT_SYMBOL(mmap_lock_released);

#define MEMCG_PATH_BUF_SIZE 256

struct memcg_path_buf {
	char buf[MEMCG_PATH_BUF_SIZE];
};
static DEFINE_PER_CPU(struct memcg_path_buf, memcg_path_buf);

int trace_mmap_lock_reg(void)
{
	return 0;
}

void trace_mmap_lock_unreg(void)
{
}

#ifdef CONFIG_MEMCG
static const char *get_mm_memcg_path(struct mm_struct *mm)
{
	struct mem_cgroup *memcg = get_mem_cgroup_from_mm(mm);
	char *buf = NULL;

	if (!memcg)
		return NULL;
	if (unlikely(!memcg->css.cgroup))
		goto out_put;

	buf = this_cpu_ptr(&memcg_path_buf)->buf;
	cgroup_path(memcg->css.cgroup, buf, MEMCG_PATH_BUF_SIZE);

out_put:
	css_put(&memcg->css);
	return buf;
}
#else
static const char *get_mm_memcg_path(struct mm_struct *mm)
{
	return NULL;
}
#endif

#define TRACE_MMAP_LOCK_EVENT(type, mm, ...)				\
	do {								\
		const char *memcg_path;					\
		preempt_disable();					\
		memcg_path = get_mm_memcg_path(mm);			\
		trace_mmap_lock_##type(mm,				\
				       memcg_path ? memcg_path : "",	\
				       ##__VA_ARGS__);			\
		preempt_enable();					\
	} while (0)

void __mmap_lock_do_trace_start_locking(struct mm_struct *mm, bool write)
{
	TRACE_MMAP_LOCK_EVENT(start_locking, mm, write);
}
EXPORT_SYMBOL(__mmap_lock_do_trace_start_locking);

void __mmap_lock_do_trace_acquire_returned(struct mm_struct *mm, bool write,
					   bool success)
{
	TRACE_MMAP_LOCK_EVENT(acquire_returned, mm, write, success);
}
EXPORT_SYMBOL(__mmap_lock_do_trace_acquire_returned);

void __mmap_lock_do_trace_released(struct mm_struct *mm, bool write)
{
	TRACE_MMAP_LOCK_EVENT(released, mm, write);
}
EXPORT_SYMBOL(__mmap_lock_do_trace_released);
