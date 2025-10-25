/*
 * hello/sys_va_to_pa.c
 *
 * A syscall that returns the physical address corresponding to a user virtual address.
 *
 * Behavior:
 *  - Input: void __user *uva (user virtual address)
 *  - Return:
 *      0    : if the VA is not currently mapped (no backing physical page)
 *      non0 : the physical address (as unsigned long) corresponding to the VA
 *
 * Note:
 *  - This code targets kernels around 5.15 where APIs are:
 *      mmap_read_lock(mm) / mmap_read_unlock(mm)
 *      find_vma(mm, addr)
 *      follow_page(vma, addr, FOLL_GET)
 *      page_to_pfn(page)
 *
 *  - The syscall returns a long. User-space wrapper can cast it to (void *).
 */

#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/mm.h>
#include <linux/mm_types.h>
#include <linux/sched/mm.h>
#include <linux/uaccess.h>
#include <linux/highmem.h>
#include <linux/pgtable.h>
#include <linux/pagewalk.h> /* for follow_page */
#include <linux/errno.h>

SYSCALL_DEFINE1(my_get_physical_addresses, void __user *, uva)
{
    struct mm_struct *mm;
    struct vm_area_struct *vma;
    struct page *page = NULL;
    unsigned long addr;
    unsigned long pa = 0;
    unsigned long pfn;

    /* convert user pointer to numeric VA */
    addr = (unsigned long)uva;

    /* current->mm may be NULL in kernel threads */
    mm = current->mm;
    if (!mm)
        return 0;

    /* Lock the mm's mmap for reading */
    mmap_read_lock(mm);

    /* find the vma that covers addr (or the next vma) */
    vma = find_vma(mm, addr);
    if (!vma || addr < vma->vm_start) {
        /* not mapped */
        pa = 0;
        goto out_unlock;
    }

    /*
     * follow_page expects a vma and an address.
     * FOLL_GET will increment the page refcount so we must put_page() later.
     */
    page = follow_page(vma, addr, FOLL_GET);
    if (!page) {
        /* no backing page (could be lazy/unallocated) */
        pa = 0;
        goto out_unlock;
    }

    /* convert page -> pfn -> physical address and add offset within page */
    pfn = page_to_pfn(page);
    pa = (pfn << PAGE_SHIFT) | (addr & ~PAGE_MASK);

    /* drop the page reference obtained by FOLL_GET */
    put_page(page);

out_unlock:
    mmap_read_unlock(mm);

    /* optional debug print to kernel log; can be noisy, enabled for lab debugging */
    printk(KERN_INFO "my_get_physical_addresses: VA 0x%lx -> PA 0x%lx\n",
           addr, pa);

    /* return physical address as a long (0 if not mapped) */
    return (long)pa;
}

