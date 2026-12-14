#include <stdio.h>
#include <conio.h>
#include <time.h>
#include <cbm.h>
#include <string.h>
#include <stdlib.h>

int main (int argument_count, char* argument_values[])
{
    clock_t start_ticks;
    char typed_key;
    unsigned char argument_index;
    char line_buffer[20];

    clrscr ();
    revers (1);
    cputsxy (2, 1, "Reverse Title");
    revers (0);
    gotoxy (0, 3);
    cprintf ("argc=%d", argument_count);
    for (argument_index = 0; argument_index < argument_count; ++argument_index) {
        cprintf (" [%s]", argument_values[argument_index]);
    }
    gotoxy (0, 4);
    cprintf ("kbrepeat=%02X", kbrepeat (KBREPEAT_ALL));
    start_ticks = clock ();
    while (clock () - start_ticks < 30) {
    }
    gotoxy (0, 5);
    cprintf ("clock ok, %lu ticks", (unsigned long) (clock () - start_ticks));
    gotoxy (0, 6);
    cputs ("Press a key:");
    cursor (1);
    typed_key = cgetc ();
    cprintf (" got '%c' kbhit=%d", typed_key, kbhit ());
    gotoxy (0, 8);
    cputs ("Type a line: ");
    fgets (line_buffer, sizeof line_buffer, stdin);
    line_buffer[strcspn (line_buffer, "\n")] = '\0';
    printf ("\nfgets got \"%s\" (%u chars)\n", line_buffer, (unsigned) strlen (line_buffer));
    return 7;
}
