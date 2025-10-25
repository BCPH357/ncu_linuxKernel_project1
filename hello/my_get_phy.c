// my_get_phy.c
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_GET_PHY 449   // 你的 syscall number

// Python 用 ctypes 呼叫這個函數
unsigned long my_get_physical_addresses(void *virtual_addr) {
    return (unsigned long)syscall(SYS_GET_PHY, virtual_addr);
}

