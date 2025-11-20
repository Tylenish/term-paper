#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/types.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("IDT dumper x86_64");

struct idtr { unsigned short limit; unsigned long base; } __attribute__((packed));
static unsigned int dump_count = 32;
module_param(dump_count, uint, 0444);

static unsigned long get_idtr_base(void)
{
    struct idtr idtr;
    asm volatile("sidt %0" : "=m" (idtr));
    return idtr.base;
}

static void dump_idt(unsigned int n)
{
    unsigned long base = get_idtr_base();
    unsigned char *p = (unsigned char *)base;
    unsigned int i;
    pr_info("IDT base=0x%lx\n", base);
    for (i = 0; i < n; ++i) {
        unsigned char *e = p + i * 16;
        uint16_t off_lo = *(uint16_t *)(e + 0);
        uint16_t sel    = *(uint16_t *)(e + 2);
        uint16_t off_mid= *(uint16_t *)(e + 6);
        uint32_t off_hi = *(uint32_t *)(e + 8);
        uint64_t handler = ((uint64_t)off_lo) | ((uint64_t)off_mid << 16) | ((uint64_t)off_hi << 32);
        pr_info("IDT[%02u] handler=0x%016llx sel=0x%04x\n", i, (unsigned long long)handler, sel);
    }
}

static int __init mod_init(void)
{
    pr_info("idt_dump init\n");
    dump_idt(dump_count);
    return 0;
}
static void __exit mod_exit(void) { pr_info("idt_dump exit\n"); }
module_init(mod_init);
module_exit(mod_exit);
