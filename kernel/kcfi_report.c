// SPDX-License-Identifier: GPL-2.0
/*
 * Backport of report_cfi_failure() from upstream v6.1 kernel/cfi.c.
 * Only the reporting path is included; kCFI trap handling is not.
 */
#include <linux/bug.h>
#include <linux/export.h>
#include <linux/printk.h>
#include <linux/types.h>

struct pt_regs;

enum bug_trap_type report_cfi_failure(struct pt_regs *regs, unsigned long addr,
				      unsigned long *target, u32 type)
{
	if (target)
		pr_err("CFI failure at %pS (target: %pS; expected type: 0x%08x)\n",
		       (void *)addr, (void *)*target, type);
	else
		pr_err("CFI failure at %pS (no target information)\n",
		       (void *)addr);

	return BUG_TRAP_TYPE_BUG;
}
EXPORT_SYMBOL_GPL(report_cfi_failure);
