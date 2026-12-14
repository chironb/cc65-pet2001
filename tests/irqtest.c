#include <stdio.h>
#include <6502.h>
#include <cbm.h>

static volatile unsigned int interrupt_count;
static unsigned char interrupt_stack[128];

static unsigned char count_interrupts (void)
{
    ++interrupt_count;
    return IRQ_NOT_HANDLED;          /* let the ROM handler run too */
}

int main (void)
{
    unsigned char frame;
    set_irq (&count_interrupts, interrupt_stack, sizeof interrupt_stack);
    for (frame = 0; frame < 20; ++frame) {
        waitvsync ();
    }
    while (interrupt_count < 60) {
    }
    reset_irq ();
    printf ("C IRQ handler ran %u times\n", interrupt_count);
    printf ("waitvsync returned 20 times\n");
    return 0;
}
