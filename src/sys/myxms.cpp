// myxms.cpp -- MYXMS.CPP for the port: extended memory blocks are plain
// heap blocks. Offsets are 32-bit as XMS passes them (low word, high word).

#include "sys.h"
#include "CARNAGE.H"

i16 XMSver = 0x300;
i16 XMSrev = 0;
i16 XMShma = 0;
void far *XMSptr = 0;
i16 XMSerror = 0;

#define MAXHANDLES 64
static unsigned char *blocks[MAXHANDLES];
static u32 blocksize[MAXHANDLES];

i16 XMSinit(void) { return 0; }

void getXMSversion(void) {}

// largest free block in KB
i16 checkfreeXMS(void) { return 16384; }

// allocate blocksize KB; returns the handle (1 on error, see XMSerror)
u16 allocateXMS(u16 size)
{
	for (u16 h = 2; h < MAXHANDLES; h++)
		if (!blocks[h])
		{
			blocks[h] = (unsigned char *)calloc((u32)size * 1024 + 1, 1);
			blocksize[h] = (u32)size * 1024;
			return h;
		}
	XMSerror = 0xA0;
	return 1;
}

char freeXMS(u16 handle)
{
	if (handle >= MAXHANDLES || !blocks[handle]) { XMSerror = 0xA2; return 1; }
	free(blocks[handle]);
	blocks[handle] = 0;
	return 0;
}

static unsigned char *xmsaddress(u16 handle, u16 offset1, u16 offset2, u16 size)
{
	u32 offset = ((u32)offset2 << 16) | offset1;
	if (handle >= MAXHANDLES || !blocks[handle] || offset + size > blocksize[handle])
	{
		sys_log("XMS: bad move, handle %u offset %lu size %u", handle, (unsigned long)offset, size);
		return 0;
	}
	return blocks[handle] + offset;
}

// copy size bytes from pointer to the XMS handle at XMSoffset1 (low) / XMSoffset2 (high)
char transfertoXMS(u16 size, u16 handle, u16 XMSoffset1, u16 XMSoffset2, char far *pointer)
{
	unsigned char *p = xmsaddress(handle, XMSoffset1, XMSoffset2, size);
	if (!p) { XMSerror = 0xA7; return 1; }
	memcpy(p, pointer, size);
	return 0;
}

char transferfromXMS(u16 size, u16 handle, u16 XMSoffset1, u16 XMSoffset2, char far *pointer)
{
	unsigned char *p = xmsaddress(handle, XMSoffset1, XMSoffset2, size);
	if (!p) { XMSerror = 0xA7; return 1; }
	memcpy(pointer, p, size);
	sys_sound_loaded(pointer, handle == voiceXMShandle);   // for the Voices volume
	return 0;
}
