// FILEOPS.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// DOS file access. Names starting "grap", "soun", "text", "1roo" and "2roo"
// are looked up in the RESOURCE.1-5 archives instead of opened directly.

#include <iostream.h>
#include <dos.h>
#include "CARNAGE.H"

unsigned char resourcepointers[4800] = {0};

// lines 23-28
void loadfile(char far *filename, char far *buffer, unsigned int nofbytes)
{
	unsigned int handle2;

	handle2 = openfile(filename);
	readfile(buffer, nofbytes, handle2);
	closefile(handle2);
}

// lines 29-122
unsigned int openfile(char far *filename)
{
	unsigned int error, handle;
	char resourceflag, startname;
	int startresource;

	resourceflag = 0;

	// resourcepointers holds 16-byte entries: a 12-character name (spaces
	// match anything) and the 32-bit offset of the file in its archive

	if (filename[0] == 'g' && filename[1] == 'r' && filename[2] == 'a' && filename[3] == 'p')
	{
		handle = openfile("resource.1");
		resourceflag = 1;
		startresource = 0;
		startname = 9;
	}
	if (filename[0] == 's' && filename[1] == 'o' && filename[2] == 'u' && filename[3] == 'n')
	{
		handle = openfile("resource.2");
		resourceflag = 1;
		startresource = 100;
		startname = 6;
	}
	if (filename[0] == 't' && filename[1] == 'e' && filename[2] == 'x' && filename[3] == 't')
	{
		handle = openfile("resource.3");
		resourceflag = 1;
		startresource = 200;
		startname = 5;
	}
	if (filename[0] == '1' && filename[1] == 'r' && filename[2] == 'o' && filename[3] == 'o')
	{
		handle = openfile("resource.4");
		resourceflag = 1;
		startresource = 135;
		startname = 6;
	}
	if (filename[0] == '2' && filename[1] == 'r' && filename[2] == 'o' && filename[3] == 'o')
	{
		handle = openfile("resource.5");
		resourceflag = 1;
		startresource = 135;
		startname = 6;
	}

	if (resourceflag == 1)
	{
		int count = startresource * 16;
		char count2;
		char foundmatch = 0;
		unsigned int a, b;

		while (foundmatch == 0)
		{
			char matchcounter = 0;
			for (count2 = 0; count2 < 12; count2++)
			{
				if (resourcepointers[count + count2] == ' ' || *(filename + startname + count2) == resourcepointers[count + count2])
					matchcounter++;
			}

			if (matchcounter == 12) foundmatch = 1;
			else
				count += 16;
		}

		a = (resourcepointers[count + 13] << 8) + resourcepointers[count + 12];
		b = (resourcepointers[count + 15] << 8) + resourcepointers[count + 14];

		movefilepointer(a, b, handle);
	}
	else
	{
		unsigned int filenamesegment = FP_SEG(filename);
		unsigned int filenameoffset = FP_OFF(filename);

		error = 0;

		asm push ds

		asm mov ah, 0x3D
		asm mov al, 2
		asm mov ds, filenamesegment
		asm mov dx, filenameoffset
		asm int 0x21
		asm jae openok
		asm mov error, ax
		asm pop ds
		asm jmp short openend

openok:
		asm mov handle, ax
		asm pop ds
openend:
		if (error != 0) fileerror("\nERROR while openfile\n ", error);
	}
	return handle;
}

// lines 123-152: 0 if the file can be opened, 1 if not
char checkfile(char far *filename)
{
	unsigned int error, handle, filenamesegment, filenameoffset;

	filenamesegment = FP_SEG(filename);
	filenameoffset = FP_OFF(filename);
	error = 0;

	asm push ds

	asm mov ah, 0x3D
	asm mov al, 2
	asm mov ds, filenamesegment
	asm mov dx, filenameoffset
	asm int 0x21
	asm jae checkok
	asm mov error, ax
	asm pop ds
	asm jmp short checkend

checkok:
	asm mov handle, ax
	asm pop ds
checkend:

	if (error != 0) return 1;
	closefile(handle);
	return 0;
}

// lines 153-175
void writetofile(char far *buffer, unsigned int nofbytes, unsigned int handle)
{
	unsigned int buffersegment, bufferoffset;
	int error;

	buffersegment = FP_SEG(buffer);
	bufferoffset = FP_OFF(buffer);

	asm push si
	asm push ds

	asm mov bx, handle
	asm mov ah, 0x40
	asm mov cx, nofbytes
	asm mov ds, buffersegment
	asm mov dx, bufferoffset
	asm mov si, dx
	asm int 0x21
	asm mov error, ax
	asm pop ds
	asm pop si

	if (error != nofbytes) fileerror("\nERROR while writefile\n", error);
}

// lines 177-199
void readfile(char far *buffer, unsigned int nofbytes, unsigned int handle)
{
	unsigned int buffersegment, bufferoffset;
	int error;

	buffersegment = FP_SEG(buffer);
	bufferoffset = FP_OFF(buffer);

	asm push si
	asm push ds

	asm mov bx, handle
	asm mov ah, 0x3F
	asm mov cx, nofbytes
	asm mov ds, buffersegment
	asm mov dx, bufferoffset
	asm mov si, dx
	asm int 0x21
	asm mov error, ax
	asm pop ds
	asm pop si

	if (error != nofbytes) fileerror("\nERROR while readfile\n", error);
}

// lines 200-224: seek to foffset1:foffset2 from the start
void movefilepointer(unsigned int foffset1, unsigned int foffset2, unsigned int handle)
{
	unsigned int error, a, b;

	error = 0;

	asm mov al, 0
	asm mov bx, handle
	asm mov cx, foffset1
	asm mov dx, foffset2
	asm mov ah, 0x42
	asm int 0x21
	asm jae moveok
	asm mov error, ax
moveok:

	asm mov a, dx
	asm mov b, ax

	if (error != 0) fileerror("\nERROR while movefilepointer\n", error);
}

// lines 225-249: seek foffset1 bytes forward
void advancefilepointer(unsigned int foffset1, unsigned int handle)
{
	unsigned int error, a, b;

	error = 0;

	asm mov al, 1
	asm mov bx, handle
	asm mov cx, 0
	asm mov dx, foffset1
	asm mov ah, 0x42
	asm int 0x21
	asm jae advanceok
	asm mov error, ax
advanceok:

	asm mov a, dx
	asm mov b, ax

	if (error != 0) fileerror("\nERROR while advancefilepointer\n", error);
}

// lines 250-257
void closefile(unsigned int handle)
{
	asm mov bx, handle
	asm mov ah, 0x3E
	asm int 0x21
}

// lines 258-263
void fileerror(char far *buffer, int error)
{
	cout << buffer;
	cout << "\n" << error << "\n";
}
