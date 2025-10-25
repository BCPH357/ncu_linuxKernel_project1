#include <linux/kernel.h>
#include <linux/syscalls.h>

SYSCALL_DEFINE0(hello){
    printk(KERN_INFO "Hello world!\n");
    return 0;
}

