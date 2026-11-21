// MYXMS.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Extended memory through the XMS driver (HIMEM.SYS).

#include <dos.h>
#include "CARNAGE.H"

int XMSver = 0;
int XMSrev = 0;
int XMShma = 0;
void far *XMSptr = 0;
int XMSerror = 0;

// lines 15-39: 0 if an XMS driver is present (and remember its entry point)
int XMSinit(void)
{
	unsigned char output2;
	unsigned int XMMoffset, XMMsegment;

	asm mov ax, 0x4300
	asm int 0x2F
	asm mov output2, al

	if (output2 == 0x80)
	{

		asm mov ax, 0x4310
		asm int 0x2F
		asm mov XMMsegment, es
		asm mov XMMoffset, bx

		XMSptr = MK_FP(XMMsegment, XMMoffset);
		return 0;
	}
	return 1;
}

// lines 40-50
void getXMSversion(void)
{
	asm mov ah, 0
	asm call dword ptr XMSptr
	asm mov XMSver, ax
	asm mov XMSrev, bx
	asm mov XMShma, dx
}

// lines 51-60: largest free block in KB
int checkfreeXMS(void)
{
	unsigned int output1, output2;

	asm mov ah, 8
	asm call dword ptr XMSptr
	asm mov output1, ax
	asm mov output2, dx

	return output2;
}

// lines 61-77: allocate blocksize KB; returns the handle (1 on error, see XMSerror)
unsigned int allocateXMS(unsigned int blocksize)
{
	unsigned int output1, output2;
	unsigned char output3;

	asm mov ah, 9
	asm mov dx, blocksize
	asm call dword ptr XMSptr
	asm mov output1, ax
	asm mov output2, dx
	asm mov output3, bl

	if (output1 == 0)
	{
		XMSerror = output3;
		return 1;
	}
	else
		return output2;
}

// lines 78-91
char freeXMS(unsigned int handle)
{
	int output1;
	char output2;

	asm mov ah, 0x0A
	asm mov dx, handle
	asm call dword ptr XMSptr
	asm mov output1, ax
	asm mov output2, bl

	if (output1 == 0) { XMSerror = output2; return 1; }

	return 0;
}

// lines 92-131: copy size bytes from pointer to XMS handle at XMSoffset1:XMSoffset2
char transfertoXMS(unsigned int size, unsigned int handle, unsigned int XMSoffset1, unsigned int XMSoffset2, char far *pointer)
{
	unsigned int memseg, memoff;
	unsigned int movetable[8];
	unsigned int tableseg, tableoff;
	int output1;
	char output2;

	memseg = FP_SEG(pointer);
	memoff = FP_OFF(pointer);

	movetable[0] = size;
	movetable[1] = 0;
	movetable[2] = 0;
	movetable[3] = memoff;
	movetable[4] = memseg;
	movetable[5] = handle;
	movetable[6] = XMSoffset1;
	movetable[7] = XMSoffset2;
	tableseg = FP_SEG(movetable);
	tableoff = FP_OFF(movetable);

	asm push ds
	asm push si
	asm push es
	asm mov cx, ds
	asm mov es, cx
	asm mov ah, 0x0B
	asm mov ds, tableseg
	asm mov si, tableoff
	asm call dword ptr es:XMSptr
	asm mov output1, ax
	asm mov output2, bl
	asm pop es
	asm pop si
	asm pop ds

	if (output1 == 0)
	{
		XMSerror = output2;
		return 1;
	}
	return 0;
}

// lines 134-173: copy size bytes from XMS handle at XMSoffset1:XMSoffset2 to pointer
char transferfromXMS(unsigned int size, unsigned int handle, unsigned int XMSoffset1, unsigned int XMSoffset2, char far *pointer)
{
	unsigned int memseg, memoff;
	unsigned int movetable[8];
	unsigned int tableseg, tableoff;
	int output1;
	char output2;

	memseg = FP_SEG(pointer);
	memoff = FP_OFF(pointer);

	movetable[0] = size;
	movetable[1] = 0;
	movetable[2] = handle;
	movetable[3] = XMSoffset1;
	movetable[4] = XMSoffset2;
	movetable[5] = 0;
	movetable[6] = memoff;
	movetable[7] = memseg;
	tableseg = FP_SEG(movetable);
	tableoff = FP_OFF(movetable);

	asm push ds
	asm push si
	asm push es
	asm mov cx, ds
	asm mov es, cx
	asm mov ah, 0x0B
	asm mov ds, tableseg
	asm mov si, tableoff
	asm call dword ptr es:XMSptr
	asm mov output1, ax
	asm mov output2, bl
	asm pop es
	asm pop si
	asm pop ds

	if (output1 == 0)
	{
		XMSerror = output2;
		return 1;
	}
	return 0;
}
