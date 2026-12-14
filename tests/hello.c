#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>

int main (void)
{
    unsigned char line_number;
    unsigned char screen_width, screen_height;

    printf ("Hello from cc65 on a PET 2001!\n");
    printf ("Mixed Case: ABC xyz %d %u 0x%04X\n", -42, 65535u, 0xBEEFu);
    printf ("isupper('A')=%d islower('a')=%d\n", isupper ('A') != 0, islower ('a') != 0);
    printf ("toupper('q')=%c tolower('Q')=%c\n", toupper ('q'), tolower ('Q'));
    screensize (&screen_width, &screen_height);
    printf ("screensize: %u x %u\n", screen_width, screen_height);
    for (line_number = 1; line_number <= 24; ++line_number) {
        printf ("scroll line %u\n", line_number);
    }
    printf ("Last line, Done.\n");
    return 0;
}
