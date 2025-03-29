// Console input and output.
// Input is from the keyboard or serial port.
// Output is written to the screen and serial port.

#include "types.h"
#include "defs.h"
#include "traps.h"
#include "spinlock.h"
#include "file.h"
#include "memlayout.h"
#include "proc.h"
#include "x86.h"
#include "printf.h"

#include <stdarg.h>

#define OPCIJA_0    0x0700
#define OPCIJA_1    0xF500
#define OPCIJA_2    0x3400
#define OPCIJA_3    0xEF00


static void consputc(int);

static int panicked = 0;

static struct {
	struct spinlock lock;
	int locking;
} cons;
int selected = 0;

// Print to the console. only understands %d, %x, %p, %s.
void
cprintf(char *fmt, ...)
{
	int locking;
	va_list args;

	locking = cons.locking;
	if(locking)
		acquire(&cons.lock);

	if (fmt == 0)
		panic("null fmt");

	va_start(args, fmt);

	fnvprintf(consputc, fmt, args);

	va_end(args);

	if(locking)
		release(&cons.lock);
}

void 
panic(char *s)
{
	int i;
	uint pcs[10];

	cli();
	cons.locking = 0;
	// use lapiccpunum so that we can call panic from mycpu()
	cprintf("lapicid %d: panic: ", lapicid());
	cprintf(s);
	cprintf("\n");
	getcallerpcs(&s, pcs);
	for(i=0; i<10; i++)
		cprintf(" %p", pcs[i]);
	panicked = 1; // freeze other CPU
	for(;;)
		;
}

#define BACKSPACE 0x100
#define CRTPORT 0x3d4
static ushort *crt = (ushort*)P2V(0xb8000);  // CGA memory

static void
cgaputc(int c)
{
	int pos;

	// Cursor position: col + 80*row.
	outb(CRTPORT, 14);
	pos = inb(CRTPORT+1) << 8;
	outb(CRTPORT, 15);
	pos |= inb(CRTPORT+1);

	if(c == '\n')
		pos += 80 - pos%80;
	else if(c == BACKSPACE){
		if(pos > 0) --pos;
	} else
	{
		if(selected == 0)crt[pos] = (c&0xff) | OPCIJA_0;
		else if(selected == 1)crt[pos] = (c&0xff) | OPCIJA_1;
		else if(selected == 2)crt[pos] = (c&0xff) | OPCIJA_2;
		else if(selected == 3)crt[pos] = (c&0xff) | OPCIJA_3;
		pos++;
	}
		//crt[pos++] = (c&0xff) | 0x0700;  // black on white

	if(pos < 0 || pos > 25*80)
		panic("pos under/overflow");

	if((pos/80) >= 24){  // Scroll up.
		memmove(crt, crt+80, sizeof(crt[0])*23*80);
		pos -= 80;
		for (int i = pos; i < 24 * 80; i++) {
			if (selected == 0) {
				crt[i] = ' ' | OPCIJA_0;  
			} else if (selected == 1) {
				crt[i] = ' ' | OPCIJA_1;  
			} else if (selected == 2) {
				crt[i] = ' ' | OPCIJA_2; 
			} else if (selected == 3) {
				crt[i] = ' ' | OPCIJA_3; 
			}
		}
	}

	outb(CRTPORT, 14);
	outb(CRTPORT+1, pos>>8);
	outb(CRTPORT, 15);
	outb(CRTPORT+1, pos);

	if(selected == 0)crt[pos] = ' ' | OPCIJA_0;
	else if(selected == 1)crt[pos] = ' ' | OPCIJA_1;
	else if(selected == 2)crt[pos] = ' ' | OPCIJA_2;
	else if(selected == 3)crt[pos] = ' ' | OPCIJA_3;
}
char str[10][12] = {{'\0'}}; 
int razlika=0;
void tabelicarenje(int selektovan)
{
	
	selected = selektovan;
	char* opcije[4]= {" lgr blk"," mgt WHT"," red CYN"," WHT YLW"};
	int pos;
	outb(CRTPORT, 14);
	pos = inb(CRTPORT+1) << 8;
	outb(CRTPORT, 15);
	pos |= inb(CRTPORT+1);
	 razlika = 0;
	if(pos%80>=68)
		razlika = 12;
	if(str[2][5]=='\0')
	{
	for(int i=0;i<=9;i++) //pamcenje teksta
	{	for(int j=0;j<=11;j++)
		{
			str[i][j] = crt[pos-(9-i)*80+j-razlika] & 0xFF;
		}
	}
	}
	for(int i=0;i<25;i++) //bojenje
	{
		for(int j=0;j<80;j++)
		{
			if(selektovan == 0) crt[i*80+j] = (crt[i*80+j] & 0x00FF) | OPCIJA_0;
			if(selektovan == 1) crt[i*80+j] = (crt[i*80+j] & 0x00FF) | OPCIJA_1;
			if(selektovan == 2) crt[i*80+j] = (crt[i*80+j] & 0x00FF) | OPCIJA_2;
			if(selektovan == 3) crt[i*80+j] = (crt[i*80+j] & 0x00FF) | OPCIJA_3;
		}
	}
	for(int i=1;i<=9;i++) //tabelica
	{
		for(int j=1;j<=11;j++)
		{
			if(i%2!=0)
			crt[pos-i*80+j-razlika] = ('-' & 0xFF) | 0x7000;
			else
			{
				if(j==1 || j==11)
					crt[pos-i*80+j-razlika] = ('|' & 0xFF) | 0x7000;
				else 
				{
					if(selektovan==(i-1)/2) crt[pos-i*80+j-razlika] = (opcije[(i-1)/2][j-2] & 0xFF) | 0x2000;
					else crt[pos-i*80+j-razlika] = (opcije[(i-1)/2][j-2] & 0xFF) | 0x7000;
				}
			}
		}
	}
}
void popuni() //vracanje teksta nazad
{
    int pos;
    outb(CRTPORT, 14);
    pos = inb(CRTPORT+1) << 8;
    outb(CRTPORT, 15);
    pos |= inb(CRTPORT+1);
    
    for (int i = 0; i <= 9; i++) {
        for (int j = 0; j <= 11; j++) {
            if (str[i][j] != '\0') {                
				if (selected == 0) {
                    crt[pos-(9-i)*80+j-razlika]=(str[i][j] & 0xFF) | OPCIJA_0;
                } else if (selected == 1) {
                    crt[pos-(9-i)*80+j-razlika]=(str[i][j] & 0xFF) | OPCIJA_1;
                } else if (selected == 2) {
                    crt[pos-(9-i)*80+j-razlika]=(str[i][j] & 0xFF) | OPCIJA_2;
                } else if (selected == 3) {
                    crt[pos-(9-i)*80+j-razlika]=(str[i][j] & 0xFF) | OPCIJA_3;
                }
				
            }
			str[i][j]='\0';
        }
    }
}

void
consputc(int c)
{
	if(panicked){
		cli();
		for(;;)
			;
	}

	if(c == BACKSPACE){
		uartputc('\b'); uartputc(' '); uartputc('\b');
	} else
		uartputc(c);
	cgaputc(c);
}

#define INPUT_BUF 128
struct {
	char buf[INPUT_BUF];
	uint r;  // Read index
	uint w;  // Write index
	uint e;  // Edit index
} input;

#define C(x)  ((x)-'@')  // Control-x

void
consoleintr(int (*getc)(void))
{
	int c, doprocdump = 0;

	acquire(&cons.lock);
	while((c = getc()) >= 0){
		switch(c){
		case C('P'):  // Process listing.
			// procdump() locks cons.lock indirectly; invoke later
			doprocdump = 1;
			break;
		case C('U'):  // Kill line.
			while(input.e != input.w &&
			      input.buf[(input.e-1) % INPUT_BUF] != '\n'){
				input.e--;
				consputc(BACKSPACE);
			}
			break;
		case C('H'): case '\x7f':  // Backspace
			if(input.e != input.w){
				input.e--;
				consputc(BACKSPACE);
			}
			break;
		default:
			if(c != 0 && input.e-input.r < INPUT_BUF){
				c = (c == '\r') ? '\n' : c;
				input.buf[input.e++ % INPUT_BUF] = c;
				consputc(c);
				if(c == '\n' || c == C('D') || input.e == input.r+INPUT_BUF){
					input.w = input.e;
					wakeup(&input.r);
				}
			}
			break;
		}
	}
	release(&cons.lock);
	if(doprocdump) {
		procdump();  // now call procdump() wo. cons.lock held
	}
}

int
consoleread(struct inode *ip, char *dst, int n)
{
	uint target;
	int c;

	iunlock(ip);
	target = n;
	acquire(&cons.lock);
	while(n > 0){
		while(input.r == input.w){
			if(myproc()->killed){
				release(&cons.lock);
				ilock(ip);
				return -1;
			}
			sleep(&input.r, &cons.lock);
		}
		c = input.buf[input.r++ % INPUT_BUF];
		if(c == C('D')){  // EOF
			if(n < target){
				// Save ^D for next time, to make sure
				// caller gets a 0-byte result.
				input.r--;
			}
			break;
		}
		*dst++ = c;
		--n;
		if(c == '\n')
			break;
	}
	release(&cons.lock);
	ilock(ip);

	return target - n;
}

int
consolewrite(struct inode *ip, char *buf, int n)
{
	int i;

	iunlock(ip);
	acquire(&cons.lock);
	for(i = 0; i < n; i++)
		consputc(buf[i] & 0xff);
	release(&cons.lock);
	ilock(ip);

	return n;
}

void
consoleinit(void)
{
	initlock(&cons.lock, "console");

	devsw[CONSOLE].write = consolewrite;
	devsw[CONSOLE].read = consoleread;
	cons.locking = 1;

	ioapicenable(IRQ_KBD, 0);
}

