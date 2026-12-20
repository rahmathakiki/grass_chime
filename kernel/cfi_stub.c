// SPDX-License-Identifier: GPL-2.0
/*
 * Symbol stub untuk modul yang dibangun dengan clang CFI.
 * Hanya aktif saat CONFIG_CFI_CLANG mati; tidak menjalankan pemeriksaan CFI.
 */
#include <linux/types.h>
#include <linux/export.h>

#ifndef CONFIG_CFI_CLANG
void __cfi_slowpath_diag(uint64_t id, void *ptr, void *diag)
{
}
EXPORT_SYMBOL(__cfi_slowpath_diag);

void __cfi_slowpath(uint64_t id, void *ptr)
{
}
EXPORT_SYMBOL(__cfi_slowpath);
#endif
