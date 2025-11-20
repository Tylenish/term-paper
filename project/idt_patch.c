// DEMO: patch one IDT entry and restore (x86_64). Use in VM only.
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/types.h>
#include <linux/string.h>
#include <linux/spinlock.h>
#include <asm/processor.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("IDT patch demo x86_64");

struct idtr { unsigned short limit; unsigned long base; } __attribute__((packed));
static unsigned int vec = 0x80;
module_param(vec, uint, 0444);

static unsigned long get_idtr_base(void)
{
    struct idtr idtr;
    asm volatile("sidt %0" : "=m" (idtr));
    return idtr.base;
}

static void make_entry(unsigned char *b, void *h, uint16_t sel, uint8_t ist, uint8_t attr)
{
    uint64_t addr = (uint64_t)h;
    memset(b, 0, 16);
    *(uint16_t *)(b + 0) = (uint16_t)(addr & 0xffff);
    *(uint16_t *)(b + 2) = sel;
    *(uint8_t  *)(b + 4) = ist & 0x7;
    *(uint8_t  *)(b + 5) = attr;
    *(uint16_t *)(b + 6) = (uint16_t)((addr >> 16) & 0xffff);
    *(uint32_t *)(b + 8) = (uint32_t)((addr >> 32) & 0xffffffff);
}

extern void my_stub(void);
static unsigned char backup[16];
static spinlock_t lock;

static int patch_entry(unsigned int v, void *new_h)
{
    unsigned long base = get_idtr_base();
    unsigned char *entry = (unsigned char *)(base + v * 16);
    unsigned long cr0;
    spin_lock(&lock);
    memcpy(backup, entry, 16);
    cr0 = read_cr0();
    write_cr0(cr0 & ~X86_CR0_WP);
    {
        unsigned char tmp[16];
        make_entry(tmp, new_h, 0x08, 0, 0x8E);
        memcpy(entry, tmp, 16);
        asm volatile("mfence":::"memory");
    }
    write_cr0(cr0);
    spin_unlock(&lock);
    return 0;
}

static void restore_entry(unsigned int v)
{
    unsigned long base = get_idtr_base();
    unsigned char *entry = (unsigned char *)(base + v * 16);
    unsigned long cr0;
    spin_lock(&lock);
    cr0 = read_cr0();
    write_cr0(cr0 & ~X86_CR0_WP);
    memcpy(entry, backup, 16);
    asm volatile("mfence":::"memory");
    write_cr0(cr0);
    spin_unlock(&lock);
}

static int __init mod_init(void)
{
    spin_lock_init(&lock);
    pr_info("idt_patch init vec=0x%x\n", vec);
    patch_entry(vec, (void *)my_stub);
    pr_info("patched IDT[0x%x]\n", vec);
    return 0;
}

static void __exit mod_exit(void)
{
    restore_entry(vec);
    pr_info("restored IDT[0x%x]\n", vec);
}

module_init(mod_init);
module_exit(mod_exit);

/* minimal asm stub */
asm(
".global my_stub\n"
"my_stub:\n"
"    push %rax\n"
"    push %rbx\n"
"    push %rcx\n"
"    /* do nothing */\n"
"    pop %rcx\n"
"    pop %rbx\n"
"    pop %rax\n"
"    iretq\n"
);
