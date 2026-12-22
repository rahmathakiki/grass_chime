// SPDX-License-Identifier: GPL-2.0
/*
 * Compat symbols required by vendor modules built against newer headers.
 * Wrappers and stubs only; default behavior is unchanged.
 */
#include <linux/export.h>
#include <linux/gfp.h>
#include <linux/jump_label.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/refcount.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <linux/sched.h>
#include <linux/fdtable.h>
#include <linux/cpumask.h>
#include <linux/cpuhotplug.h>
#include <linux/workqueue.h>
#include <stdarg.h>
#include <linux/kernel.h>

/* memory allocation *_noprof wrappers (6.10+) */
unsigned long get_free_pages_noprof(gfp_t gfp_mask, unsigned int order)
{
	return __get_free_pages(gfp_mask, order);
}
EXPORT_SYMBOL(get_free_pages_noprof);

void *vmalloc_noprof(unsigned long size)
{
	return vmalloc(size);
}
EXPORT_SYMBOL(vmalloc_noprof);

void *vzalloc_noprof(unsigned long size)
{
	return vzalloc(size);
}
EXPORT_SYMBOL(vzalloc_noprof);

void *krealloc_noprof(const void *p, size_t new_size, gfp_t flags)
{
	return krealloc(p, new_size, flags);
}
EXPORT_SYMBOL(krealloc_noprof);

/* string */
ssize_t sized_strscpy(char *dest, const char *src, size_t count)
{
	return strscpy(dest, src, count);
}
EXPORT_SYMBOL(sized_strscpy);

/* fd */
int close_fd(unsigned int fd)
{
	return __close_fd(current->files, fd);
}
EXPORT_SYMBOL(close_fd);

/* refcount: warn only, saturation is already handled by refcount_t */
enum refcount_saturation_type {
	REFCOUNT_ADD_NOT_ZERO_OVF,
	REFCOUNT_ADD_OVF,
	REFCOUNT_ADD_UAF,
	REFCOUNT_SUB_UAF,
	REFCOUNT_DEC_LEAK,
};

void refcount_warn_saturate(refcount_t *r, enum refcount_saturation_type t)
{
	static const char * const msg[] = {
		"addition on 0; use-after-free",
		"addition overflow",
		"addition on 0; use-after-free",
		"subtraction on 0; use-after-free",
		"decrement hit 0; leaking memory",
	};

	WARN_ONCE(1, "refcount_t: %s\n", msg[t]);
}
EXPORT_SYMBOL(refcount_warn_saturate);

#ifdef CONFIG_ARM64
#include <asm/alternative.h>
#include <asm/insn.h>
#include <asm/cacheflush.h>

void alt_cb_patch_nops(struct alt_instr *alt, __le32 *origptr,
		       __le32 *updptr, int nr_inst)
{
	int i;

	for (i = 0; i < nr_inst; i++)
		updptr[i] = cpu_to_le32(aarch64_insn_gen_nop());
}
EXPORT_SYMBOL(alt_cb_patch_nops);
#endif

/* static keys: enabled on request */
DEFINE_STATIC_KEY_TRUE(gic_nonsecure_priorities);
EXPORT_SYMBOL(gic_nonsecure_priorities);

DEFINE_STATIC_KEY_TRUE(kasan_flag_enabled);
EXPORT_SYMBOL(kasan_flag_enabled);

DEFINE_STATIC_KEY_TRUE(mem_alloc_profiling_key);
EXPORT_SYMBOL(mem_alloc_profiling_key);


/* _printk: varargs wrapper over vprintk (5.15 export) */
__printf(1, 2) int _printk(const char *fmt, ...)
{
	va_list args;
	int r;

	va_start(args, fmt);
	r = vprintk(fmt, args);
	va_end(args);
	return r;
}
EXPORT_SYMBOL(_printk);

/* CFI failure: abort, same as upstream non-permissive mode */
struct cfi_check_fail_data;
void __ubsan_handle_cfi_check_fail_abort(struct cfi_check_fail_data *data,
					 void *vtable, void *ptr)
{
	panic("CFI failure (target: %pS)", ptr);
}
EXPORT_SYMBOL(__ubsan_handle_cfi_check_fail_abort);

/* kmalloc_trace (6.x) over kmem_cache_alloc_trace (4.19) */
void *kmalloc_trace(struct kmem_cache *s, gfp_t flags, size_t size)
{
	return kmem_cache_alloc_trace(s, flags, size);
}
EXPORT_SYMBOL(kmalloc_trace);

/* __copy_overflow (6.x): report and continue */
void __copy_overflow(int size, unsigned long count)
{
	WARN(1, "Buffer overflow detected (%d < %lu)!\n", size, count);
}
EXPORT_SYMBOL(__copy_overflow);

#ifdef CONFIG_ARM64
/*
 * v6.6 capability bitmap: 97 capabilities -> 2 longs.
 * Left clear on purpose: capability numbering differs from 4.19 cpu_hwcaps,
 * so modules take their fallback paths instead of reading wrong bits.
 */
#include <linux/types.h>
DECLARE_BITMAP(system_cpucaps, 97);
EXPORT_SYMBOL(system_cpucaps);
#endif

/* 6.12 memory-profiling *_noprof allocators, over 4.19 equivalents */
#include <linux/mm.h>

void *__kmalloc_noprof(size_t size, gfp_t flags)
{
	return __kmalloc(size, flags);
}
EXPORT_SYMBOL(__kmalloc_noprof);

void *__kmalloc_cache_noprof(struct kmem_cache *s, gfp_t gfpflags, size_t size)
{
	return kmem_cache_alloc_trace(s, gfpflags, size);
}
EXPORT_SYMBOL(__kmalloc_cache_noprof);

void *__kvmalloc_node_noprof(size_t size, gfp_t flags, int node)
{
	return kvmalloc_node(size, flags, node);
}
EXPORT_SYMBOL(__kvmalloc_node_noprof);

/* FORTIFY_SOURCE failure: report and stop, same as 6.12 */
void __noreturn __fortify_panic(const u8 reason, const size_t avail, const size_t size)
{
	pr_emerg("detected buffer overflow: reason %u (avail %zu, size %zu)\n",
		 reason, avail, size);
	BUG();
}
EXPORT_SYMBOL(__fortify_panic);

/* v5.4 online-CPU counter, kept in sync through cpuhp callbacks */
atomic_t __num_online_cpus;
EXPORT_SYMBOL(__num_online_cpus);

static int compat_cpu_online(unsigned int cpu)
{
	atomic_inc(&__num_online_cpus);
	return 0;
}

static int compat_cpu_offline(unsigned int cpu)
{
	atomic_dec(&__num_online_cpus);
	return 0;
}

static int __init compat_num_online_init(void)
{
	atomic_set(&__num_online_cpus, num_online_cpus());
	cpuhp_setup_state_nocalls(CPUHP_AP_ONLINE_DYN, "compat/num_online_cpus",
				  compat_cpu_online, compat_cpu_offline);
	return 0;
}
late_initcall(compat_num_online_init);

/* v5.4 alloc_workqueue() is a function; 4.19 only has a macro */
#undef alloc_workqueue
struct workqueue_struct *alloc_workqueue(const char *fmt, unsigned int flags,
					 int max_active, ...)
{
	char name[WQ_NAME_LEN];
	va_list args;

	va_start(args, max_active);
	vsnprintf(name, sizeof(name), fmt, args);
	va_end(args);

	return __alloc_workqueue_key("%s", flags, max_active, NULL, NULL, name);
}
EXPORT_SYMBOL_GPL(alloc_workqueue);
