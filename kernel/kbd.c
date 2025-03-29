#include "types.h"
#include "x86.h"
#include "defs.h"
#include "kbd.h"

extern void tabelicarenje();
extern void popuni();
int flag=0;
int brmm=0;

int
kbdgetc(void)
{
	static uint shift;
	static uchar *charcode[4] = {
		normalmap, shiftmap, ctlmap, ctlmap
	};
	uint st, data, c;
	

	st = inb(KBSTATP);
	if((st & KBS_DIB) == 0)
		return -1;
	data = inb(KBDATAP);

	if(data == 0xE0){
		shift |= E0ESC;
		return 0;
	} else if(data & 0x80){
		// Key released
		data = (shift & E0ESC ? data : data & 0x7F);
		shift &= ~(shiftcode[data] | E0ESC);
		return 0;
	} else if(shift & E0ESC){
		// Last character was an E0 escape; or with 0x80
		data |= 0x80;
		shift &= ~E0ESC;
	}

	shift |= shiftcode[data];
	shift ^= togglecode[data];
	c = charcode[shift & (CTL | SHIFT)][data];
	if(shift & CAPSLOCK){
		if('a' <= c && c <= 'z')
			c += 'A' - 'a';
		else if('A' <= c && c <= 'Z')
			c += 'a' - 'A';
	}
	if (((shift & ALT) && (c == 't' || c == 'T')|| (flag==1 && data == 0x1C))) {
		
		if(flag==0)tabelicarenje(brmm%4);
		if(flag==0)
		flag=1;
		else {flag=0;
		popuni();
		return -1;}
	}
	if((c=='w' || c=='W') && flag>=1)
	{	brmm++;
		tabelicarenje((brmm)%4);
		
	}
	else if((c=='s' || c=='S') && flag>=1)
	{	brmm+=3;
		tabelicarenje((brmm)%4);
		
	}
	if (flag>=1)return -1;
	else
	return c;
}

void
kbdintr(void)
{
	consoleintr(kbdgetc);
}
