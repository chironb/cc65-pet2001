/* 

Builds with cc65 for the pet2001 target:  cl65 -t pet2001 -O petsynth-v1.09.c -o petsynth-v1.09.prg

// (6,347 bytes)
.\cl65 -W -pointer-sign -t pet .\petsynth-v1.08.c -o .\petsynth-v1.08.prg 

.\cl65 -W -pointer-sign -t pet .\petsynth-v1.08.c -o .\petsynth-v1.08.prg 

// (5,391 bytes) saved 956 bytes! but it throws the timing off!
.\cl65 -t pet -Os -Oi -Or .\petsynth-v1.08.c -o .\petsynth-v1.08.prg   

*/

/**********

PetSynth 

A program that turns a Commodore PET 4032 series computer into a 
keyboard playable synthesizer.

-----

PetSynth v0.08
by Chiron Bramberger
Copyright 2008-2024

Updates:
- Supports the PET 2001-8N on a modified cc65 compiler!
- Squeezed into less than 7k of memory so it works on 8k machines!
- Adds key release note length by default!
- Pressing + toggles key release vs. note length.
- Pressing CLR/HOME clears out the last displayed message.
- Cleaned up the code a tiny little bit.
- Updated the opening title screen.
- Updated the version numbering.

Notes: 
I'm calling the 007 version the defacto v1.0 version.
That's basically what it has become to the rest of the world. 
This version is a very simple update to allow this to 
work on a stock PET 2001-8N machine with 8K and early ROMs.

Licence: GNU General Public License, version 2 (two)

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; version 2 of the License.
    
    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along
    with this program; if not, write to the Free Software Foundation, Inc.,
    51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
    
    More information about GNU can be found at the following website:
    http://www.gnu.org/
    
**********/

#include <time.h>
#include <pet.h>
#include <6502.h> /* For the _sys function used to call the kernal scroll screen rountine. */

#include <stdio.h>
#include <conio.h>
#include <stdint.h> /* PET 2001-8N - For uint8_t */ /* Generic - For intptr_t */


#define POKE(addr,val)     (*(unsigned char*) (addr) = (val))
#define POKEW(addr,val)    (*(unsigned*) (addr) = (val))
#define PEEK(addr)         (*(unsigned char*) (addr))
#define PEEKW(addr)        (*(unsigned*) (addr))

#define loop() while(1)
#define MAX_STRING_LENGTH 255
#define KEY_RETURN 0x0D
#define KEY_ESC    0x03

#define SIZE_OF_SCREEN 0x03E7
#define END_OF_SCREEN 0x8000+SIZE_OF_SCREEN
#define SCREEN_LINE_WIDTH  40
#define SCREEN_LAST_COLUMN 39
#define SCREEN_LINE_HEIGHT 25
#define SCREEN_LAST_LINE   24


/* PET 2001-8N - Show Character */
void show_char(unsigned char val) {

    struct regs kernal_screenscreen_routine; // this is needed for doing a sys() command, like rebooting
    kernal_screenscreen_routine.pc = 0xE559;

    if (PEEKW(0xE0)!=0x83c0 && val=='\n'){ // if char is newline and we are not on the last line of the screen do this:
        cputc('\n');
        cputc('\r');
    } else if (PEEKW(0xE0)==0x83c0 && val=='\n'){
        goto SCROLL_THE_SCREEN;
    } else {
        cputc(val); // drop teh char
    }/*end-if*/ 

    // then check if we are at a position off the edge of the screen and move 
    if (PEEKW(0xE0)==0x83e8 && PEEK(0xE2)==0x00){ // should be 27 or even 26 but only 25 works consistently. wtf???

        // the kernal routine to start scrolling the screen in the PET 2001-8N is at 0xE559            
        // Doing it this way saves us 110 bytes! It's also way faster than the code below because the code below is using an int (16-bits) in the for loop and I'm sure the kernal routine uses two zero page variables for x and y all of which should be way faster. 
        SCROLL_THE_SCREEN: ;
        _sys(&kernal_screenscreen_routine);
   
        // For some reason I still need to do this even after calling the kernal routine. 
        POKEW(0xE0,0x83C0);
        POKE(0xF5,0x18);
        POKE(0xE2,0x00);
            
    }/*end-if*/

}/*end-func*/


#define show_char_newline() show_char('\n')


void show_string( char * str ) {
    unsigned char i;
    for(i=0; str[i]!='\0'; i++) show_char(str[i]);
};//end-func


unsigned char console_print_buffer[MAX_STRING_LENGTH];
#define show_stringf(f_, ...)                           \
    sprintf(console_print_buffer, (f_), ##__VA_ARGS__); \
    show_string(console_print_buffer)
/*end-func*/


#define RUN_STOP 3

#define true 1
#define TRUE 1
#define false 0
#define FALSE 0

#define PET_2001_8N_LAST_KEY_DOWN 0x0203 // PET 2001-8N --> 0x0203 == 255 --> all keys up (no keys down)!!!!! address in memory (system specific) for reading if a key is down = PEEK(0x97); --> 255 --> this is the value of key_address when all keys are up (except the shift key)
#define PET_4032_LAST_KEY_DOWN    0x97

#define PET_LAST_KEY_DOWN PET_2001_8N_LAST_KEY_DOWN // Use this for now. Everything else is handled by the cc65 compiler. 

int main (void)
{
	/* VARS */
	char counter = 0;
	char MAX_COUNTER = 250;
	char key_hit;
	char current_octave = 15;
	char distortion_set = 0; // 0 is off
	char distortion_set_2 = 0; // 0 is off
	char distortion_count = 0 ; // used to track what to do and stuff
	char distortion_count_2 = 0 ; // used to track what to do and stuff
	char distortion_2_value = 1;
	char vibrato_set = 0;
	char vibrato_value = 1;
	char vibrato_counter = 0;
	char last_note;
	char key_up_release = true;
	
	clrscr();

	show_char_newline();
    show_string("   ¦¦¦           ¦¦                  \n");
    show_string("   ¦  ¦         ¦  ¦                ¦\n");
    show_string("   ¦  ¦ ¦¦¦ ¦¦¦ ¦    ¦ ¦ ¦  ¦ ¦¦¦ ¦ ¦\n");
    show_string("   ¦¦¦  ¦    ¦   ¦   ¦ ¦ ¦¦ ¦  ¦  ¦ ¦\n");
    show_string("   ¦    ¦¦   ¦    ¦   ¦  ¦ ¦¦  ¦  ¦¦¦\n");
    show_string("   ¦    ¦    ¦     ¦  ¦  ¦  ¦  ¦  ¦ ¦\n");
    show_string("   ¦    ¦¦¦  ¦  ¦  ¦  ¦  ¦  ¦  ¦  ¦ ¦\n");
    show_string("   ¦             ¦¦                 ¦\n");
	show_char_newline();
	show_string("   --== PetSynth 2001-8N Edition ==--\n");
	show_string("   v1.08         by Chiron Bramberger\n");
	show_string("   (c)2008-2024            GNU GPL v2\n");	
	show_string("   --==     www.petsynth.org     ==--\n");
	show_char_newline();

	POKE( 0xE84B, 0x10 );
	POKE( 0xE84A, current_octave); // octave 15
	POKE( 0xE848, 0x0 ); // freq off`
	
	// main event loop
	for(;;){
			
		if (kbhit()) {
			
			key_hit = cgetc();

			POKE( 0xE848, 0x00); // quick silence???

			switch (key_hit) {
			    case 'Z': last_note = 0xEE; break;
			    case 'S': last_note = 0xE0; break;
			    case 'X': last_note = 0xD2; break;
			    case 'D': last_note = 0xC7; break;
			    case 'C': last_note = 0xBC; break;
			    case 'V': last_note = 0xB1; break;
			    case 'G': last_note = 0xA8; break;
			    case 'B': last_note = 0x9E; break;
			    case 'H': last_note = 0x95; break;
			    case 'N': last_note = 0x8C; break;
			    case 'J': last_note = 0x85; break;
			    case 'M': last_note = 0x7D; break;
			    case ',': last_note = 0x76; break;
			    case 'L': last_note = 0x6E; break;
			    case ';': last_note = 0x68; break;
			    case ':': last_note = 0x63; break;
			    case '?': last_note = 0x5D; break; // upper piano keyboard
			    case '@': last_note = 0x85; break;
			    case  18: last_note = 0x7D; break; // OFF_RVS
			    case 'Q': last_note = 0x76; break;
			    case '"': last_note = 0x6E; break;
			    case 'W': last_note = 0x68; break;
			    case '#': last_note = 0x63; break;
			    case 'E': last_note = 0x5D; break;
			    case 'R': last_note = 0x58; break;
			    case '%': last_note = 0x53; break;
			    case 'T': last_note = 0x4E; break; // } else if (key_hit == 't') {				last_note =  0x4E;
			    case '\'':last_note = 0x4A; break; // check this
			    case 'Y': last_note = 0x45; break;
			    case '&': last_note = 0x41; break;
			    case 'U': last_note = 0x3D; break;
			    case 'I': last_note = 0x39; break;
			    case '(': last_note = 0x36; break;
			    case 'O': last_note = 0x33; break;
			    case ')': last_note = 0x30; break;
			    case 'P': last_note = 0x2D; break;

			    case 148: // pressing CLR/HOME clears the last printed change message
			        gotoy(20);
			        show_stringf("                                        \n", current_octave);
			        /*            ------------%---------------------------\n */
			    break;

			    case RUN_STOP:
			    	gotoxy(0,19);
			        show_string("RUN STOP pressed. Exiting PetSynth.    \n");
			        show_string("Thanks for playing!                    \n");
			        /*           ---------------------------------------\n */
			        return 0;
			    break;

			    case '1':
			        current_octave--;
			        POKE(0xE84A, current_octave); // oct down
			        gotoy(20);
			        show_stringf("Octave: %i                              \n", current_octave);
			        /*            ------------%---------------------------\n */
			    break;
			    
			    case '2':
			        current_octave = 15;
			        POKE(0xE84A, current_octave); // oct reset
			        gotoy(20);
			        show_stringf("Octave: %i                              \n", current_octave);
			        /*            ------------%---------------------------\n */
			    break;
			    
			    case '3':
			        current_octave++;
			        POKE(0xE84A, current_octave); // oct up
			        gotoy(20);
			        show_stringf("Octave: %i                              \n", current_octave);
			        /*            ------------%---------------------------\n */
			    break;

			    case '4':
			        MAX_COUNTER -= 10; // adjust note length
			        gotoy(20);
			        show_stringf("Length: %i                              \n", MAX_COUNTER);
			        /*            ------------%---------------------------\n */
			    break;
			    
			    case '5':
			        MAX_COUNTER = 250;
			        gotoy(20);
			        show_stringf("Length: %i                              \n", MAX_COUNTER);
			        /*            ------------%---------------------------\n */
			    break;
			    
			    case '6':
			        MAX_COUNTER += 10;
			        gotoy(20);
			        show_stringf("Length: %i                              \n", MAX_COUNTER);
			        /*            ------------%---------------------------\n */
			    break;

			    case '=':
			        distortion_set = (distortion_set == 0) ? 1 : 0; // set distortion 1 mode
					gotoy(20);
			        show_stringf("Distortion: %i                          \n", distortion_set); 
			        /*            ------------%---------------------------\n */
			    break;

			    case '8':
			        distortion_set_2 = (distortion_set_2 == 0) ? 1 : 0; // set distortion mode 2
					gotoy(20);
					show_stringf("Distortion 2 Changed to: %i             \n", distortion_set_2);
					/*            ------------%---------------------------\n */
			    break;

			    case '7':
					if (distortion_2_value > 1) {
						distortion_2_value--;
					}//end if
					gotoy(20);
					show_stringf("Distortion 2 value Changed to: %i       \n", distortion_2_value);
					/*            ------------%---------------------------\n */
			    break;

			    case '9':
					distortion_2_value++;
					gotoy(20);
					show_stringf("Distortion 2 value Changed to: %i       \n", distortion_2_value);
					/*            ------------%---------------------------\n */
			    break;

			    case '.':  // vibrato
					vibrato_set = (vibrato_set == 0) ? 1 : 0;
					vibrato_value = 1;
					gotoy(20);
					show_stringf("Vibrato set: %i                         \n", vibrato_set);
					/*            ------------%---------------------------\n */
			    break;

			    case '0':  // vibrato
					// if (vibrato_value > 1) {
						vibrato_value--;
					// }//end if
					gotoy(20);
					show_stringf("Vibrato Value Changed to: %i            \n", vibrato_value);
					/*            ------------%---------------------------\n */
			    break;

			    case '-':  // vibrato
					vibrato_value++;
					gotoy(20);
					show_stringf("Vibrato Value Changed to: %i            \n", vibrato_value);
					/*            ------------%---------------------------\n */
			    break;

			    case '+':  // key up release note functionality
					key_up_release = (key_up_release == 0) ? 1 : 0;
					gotoy(20);
					show_stringf("Key Release Value Changed to: %i            \n", key_up_release);
					/*            ------------%---------------------------\n */
			    break;

			    default:

			        last_note = 0; // not notes, do nothing

			    break;

			}/*end-switch*/

			// START COUNTER!!!!
			counter = 1;
			POKE( 0xE848, last_note); // freq ON (note on)!
				
		}//end if (kbhit)

		if (key_up_release==true && PEEK(PET_2001_8N_LAST_KEY_DOWN)==255) { 
			
			POKE( 0xE848, 0x0 ); // freq off

		}//end if

		if (counter == MAX_COUNTER) {
			if (key_up_release==false) POKE(0xE848,0x0); // freq off
			counter = 0;			
		}//end if
				
		if (counter > 0) {
			counter++;
		} //end if

		if (distortion_set == 1 && counter != 0) {
			if (current_octave < 255) {
				current_octave++;
			} else { 
				current_octave = 0;
			}//end if
			POKE( 0xE84A, current_octave); // octave 15
		}//end if
		
		if (distortion_set_2 == 1 && counter != 0 ) {
			
			if (distortion_count_2 == 0) {
				POKE( 0xE848, 0x0 ); // freq off
				POKE( 0xE848, last_note ); // freq back on
				distortion_count_2++;
			} else if (distortion_count_2 < distortion_2_value) {
				distortion_count_2++;
			} else if (distortion_count_2 == distortion_2_value) { 
				distortion_count_2 = 0;
			}//end if
			
		}//end if
		
		if (vibrato_set==1) {

			if ( (key_up_release==true && PEEK(PET_2001_8N_LAST_KEY_DOWN)!=255) || (key_up_release==false && counter!=0) ){

				vibrato_counter++;
				
				switch(vibrato_counter) {

					case 0 : 
						POKE( 0xE848, last_note ); // freq										
					break;//end case

					case 20 : 
						POKE( 0xE848, last_note+vibrato_value ); // freq										
					break;//end case
					
					case 40 : 
						POKE( 0xE848, last_note ); // freq										
					break;//end case

					case 60 : 
						POKE( 0xE848, last_note-vibrato_value ); // freq										
					break;//end case
					
					case 80 : 
						vibrato_counter=0;										
					break;//end case
					
					default : 
						//POKE( 0xE848, last_note ); // freq
					break;//end case
					
				}//end switch
							
			}//end if

		}//end if
		
	}

	POKE( 0xE84B, 0x0 ) ;

	return 0;
}