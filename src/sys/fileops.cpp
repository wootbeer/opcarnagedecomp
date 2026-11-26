// fileops.cpp -- FILEOPS.CPP for the port. The resource lookup is the
// decompiled code; the DOS calls (INT 21h) become stdio on the player's own
// copy of the game files.

#include "sys.h"
#include "CARNAGE.H"
#include <stdio.h>
#include <ctype.h>
#ifdef _WIN32
#include <io.h>
#else
#include <dirent.h>
#endif

unsigned char resourcepointers[4800] = {0};

char sys_datadir[1024] = "";

// DOS handles: 5 upwards, like DOS gives them out
#define MAXFILES 32
static FILE *files[MAXFILES];

// Open a top-level game file in the data folder, ignoring case
// (the game asks for "resource.1"; the file is RESOURCE.1).
FILE *sys_fopen(const char *name, const char *mode)
{
	char path[1200], want[256];
	size_t n = 0;
	for (const char *p = name; *p && n < sizeof want - 1; p++) want[n++] = *p == '\\' ? '/' : *p;
	want[n] = 0;

	snprintf(path, sizeof path, "%s%s%s", sys_datadir, *sys_datadir ? "/" : "", want);
	FILE *f = fopen(path, mode);
	if (f) return f;

#ifndef _WIN32
	DIR *d = opendir(*sys_datadir ? sys_datadir : ".");
	if (d)
	{
		struct dirent *e;
		while ((e = readdir(d)) != 0)
		{
			const char *a = e->d_name, *b = want;
			while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) a++, b++;
			if (!*a && !*b)
			{
				snprintf(path, sizeof path, "%s%s%s", sys_datadir, *sys_datadir ? "/" : "", e->d_name);
				f = fopen(path, mode);
				break;
			}
		}
		closedir(d);
	}
#endif
	return f;
}

static u16 dosopen(const char far *name, u16 *error)
{
	u16 h;
	for (h = 5; h < MAXFILES && files[h]; h++) ;
	if (h == MAXFILES) { *error = 4; return 0; }  // too many open files
	files[h] = sys_fopen(name, "r+b");
	if (!files[h]) files[h] = sys_fopen(name, "rb");
	if (!files[h]) { *error = 2; return 0; }  // file not found
	return h;
}

static FILE *dosfile(u16 handle)
{
	return handle < MAXFILES ? files[handle] : 0;
}

// lines 23-28
void loadfile(char far *filename, char far *buffer, u16 nofbytes)
{
	u16 handle2;

	handle2 = openfile(filename);
	readfile(buffer, nofbytes, handle2);
	closefile(handle2);
	sys_sound_loaded(buffer, 0);
}

// lines 29-122
u16 openfile(char far *filename)
{
	u16 error, handle = 0;
	char resourceflag, startname = 0;
	i16 startresource = 0;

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
		i16 count = startresource * 16;
		char count2;
		// PORT: the original compares 12 bytes even past the end of a shorter
		// name (into whatever follows it in memory); compare a padded copy
		char name[32];
		memset(name, 0, sizeof name);
		strncpy(name, filename + startname, sizeof name - 1);
		char foundmatch = 0;
		u16 a, b;

		while (foundmatch == 0)
		{
			char matchcounter = 0;
			for (count2 = 0; count2 < 12; count2++)
			{
				if (resourcepointers[count + count2] == ' ' || name[(int)count2] == resourcepointers[count + count2])
					matchcounter++;
			}

			if (matchcounter == 12) foundmatch = 1;
			else
				count += 16;

			// PORT: the original runs off the end of the table for a missing name
			if (count >= 4800 - 16) { sys_log("resource not found: %s", filename); break; }
		}

		a = (resourcepointers[count + 13] << 8) + resourcepointers[count + 12];
		b = (resourcepointers[count + 15] << 8) + resourcepointers[count + 14];

		movefilepointer(a, b, handle);
	}
	else
	{
		error = 0;
		handle = dosopen(filename, &error);
		if (error != 0) fileerror("\nERROR while openfile\n ", error);
	}
	return handle;
}

// lines 123-152: 0 if the file can be opened, 1 if not
char checkfile(char far *filename)
{
	u16 error, handle;

	error = 0;
	handle = dosopen(filename, &error);

	if (error != 0) return 1;
	closefile(handle);
	return 0;
}

// lines 153-175
void writetofile(char far *buffer, u16 nofbytes, u16 handle)
{
	i16 error;
	FILE *f = dosfile(handle);

	error = f ? (i16)fwrite(buffer, 1, nofbytes, f) : 0;
	if (f) fflush(f);

	if ((u16)error != nofbytes) fileerror("\nERROR while writefile\n", error);
}

// lines 177-199
void readfile(char far *buffer, u16 nofbytes, u16 handle)
{
	i16 error;
	FILE *f = dosfile(handle);

	error = f ? (i16)fread(buffer, 1, nofbytes, f) : 0;

	if ((u16)error != nofbytes) fileerror("\nERROR while readfile\n", error);
}

// lines 200-224: seek to foffset1:foffset2 (high word, low word) from the start
void movefilepointer(u16 foffset1, u16 foffset2, u16 handle)
{
	FILE *f = dosfile(handle);
	if (!f || fseek(f, ((long)foffset1 << 16) | foffset2, SEEK_SET) != 0)
		fileerror("\nERROR while movefilepointer\n", 6);
}

// lines 225-249: seek foffset1 bytes forward
void advancefilepointer(u16 foffset1, u16 handle)
{
	FILE *f = dosfile(handle);
	if (!f || fseek(f, foffset1, SEEK_CUR) != 0)
		fileerror("\nERROR while advancefilepointer\n", 6);
}

// lines 250-257
void closefile(u16 handle)
{
	FILE *f = dosfile(handle);
	if (f) { fclose(f); files[handle] = 0; }
}

// lines 258-263
void fileerror(char far *buffer, i16 error)
{
	cout << buffer;
	cout << "\n" << error << "\n";
	sys_log("%s (%d)", buffer, error);
}
