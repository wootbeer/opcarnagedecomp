// OPTIONS.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Start-up checks and allocation, title and menus, passwords, high scores.

#include "compat.h"
#include "CARNAGE.H"

char globalflag1 = 0;
char globalflag2 = 0;
i16 plasmacounter = 0;
char tilpal[48] = {58, 34, 0, 61, 48, 0, 63, 57, 0, 61, 48, 0, 58, 34, 0, 56, 26, 0, 51, 8, 0, 0, 0, 0, 63, 0, 0, 57, 0, 0, 51, 0, 0, 46, 0, 0, 40, 0, 0, 35, 0, 0, 29, 0, 0, 24, 0, 0};
char asc2scan[26] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
char password[50][10] = {{'M', 'O', 'R', 'D', 'O', 'R', ' ', ' ', ' ', ' '}, {'T', 'E', 'A', 'C', 'U', 'P', ' ', ' ', ' ', ' '}, {'M', 'E', 'M', 'O', 'R', 'Y', ' ', ' ', ' ', ' '}, {'D', 'Y', 'N', 'A', 'M', 'I', 'C', ' ', ' ', ' '}, {'M', 'A', 'T', 'R', 'I', 'X', ' ', ' ', ' ', ' '}, {'H', 'E', 'L', 'P', 'M', 'E', ' ', ' ', ' ', ' '}, {'C', 'R', 'Y', 'S', 'T', 'A', 'L', ' ', ' ', ' '}, {'D', 'O', 'O', 'M', 'E', 'D', ' ', ' ', ' ', ' '}, {'M', 'A', 'J', 'I', 'C', 'A', ' ', ' ', ' ', ' '}, {'S', 'U', 'N', 'F', 'I', 'R', 'E', ' ', ' ', ' '}, {'S', 'O', 'L', 'O', ' ', ' ', ' ', ' ', ' ', ' '}, {'S', 'T', 'A', 'T', 'I', 'C', ' ', ' ', ' ', ' '}, {'N', 'E', 'U', 'R', 'O', 'N', ' ', ' ', ' ', ' '}, {'M', 'I', 'D', 'N', 'I', 'G', 'H', 'T', ' ', ' '}, {'R', 'A', 'M', 'A', ' ', ' ', ' ', ' ', ' ', ' '}, {'W', 'A', 'R', 'F', 'I', 'R', 'E', ' ', ' ', ' '}, {'T', 'H', 'U', 'N', 'D', 'E', 'R', ' ', ' ', ' '}, {'G', 'R', 'A', 'F', 'I', 'X', ' ', ' ', ' ', ' '}, {'C', 'I', 'T', 'Y', ' ', ' ', ' ', ' ', ' ', ' '}, {'F', 'O', 'U', 'N', 'D', 'E', 'R', ' ', ' ', ' '}, {'M', 'Y', 'T', 'H', ' ', ' ', ' ', ' ', ' ', ' '}, {'Q', 'U', 'E', 'S', 'T', ' ', ' ', ' ', ' ', ' '}, {'X', 'E', 'N', 'O', 'N', ' ', ' ', ' ', ' ', ' '}, {'U', 'L', 'T', 'I', 'M', 'A', 'T', 'U', 'M', ' '}, {'W', 'E', 'A', 'V', 'E', ' ', ' ', ' ', ' ', ' '}, {'W', 'A', 'T', 'C', 'H', 'E', 'R', ' ', ' ', ' '}, {'A', 'D', 'V', 'A', 'N', 'C', 'E', ' ', ' ', ' '}, {'P', 'R', 'O', 'P', 'H', 'E', 'T', ' ', ' ', ' '}, "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", ""};
char password2room[50][2] = {{1, 2}, {1, 5}, {1, 8}, {2, 1}, {2, 2}, {2, 7}, {2, 12}, {3, 1}, {3, 14}, {3, 17}, {3, 19}, {3, 21}, {4, 1}, {4, 4}, {4, 8}, {4, 12}, {5, 1}, {5, 7}, {6, 1}, {6, 3}, {6, 6}, {6, 9}, {6, 13}, {7, 1}, {7, 5}, {8, 1}, {8, 5}, {8, 10}, {0, 100}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}};
char passwordflag[50] = {0};
char drive = 0;
i16 count = 0;
char helpscreen = 0;
char option = 0;
char oldoption = 0;
i16 menutextarrow[10] = {0};
char cyclecounter = 0;
i16 highscores[10][2] = {0};
char highscore[10][10] = {0};
char brightnesslevel = 2;
char volumelevel = 4;
i16 volume[255] = {0};
char textpage[1000] = {0};
char mouseavail = 0;
char joyavail = 0;
unsigned char keyup = 0;
unsigned char keydown = 0;
unsigned char keyleft = 0;
unsigned char keyright = 0;
unsigned char keyfire = 0;
unsigned char keystrafe = 0;
unsigned char keyselect = 0;
unsigned char keyfireup = 0;
unsigned char keyfiredown = 0;
unsigned char keyfireleft = 0;
unsigned char keyfireright = 0;

// lines 121-538
char setup(void)
{
	u16 handle;
	i16 count;
	u16 countmem;
	i16 count2;
	char gravis;

	setscreen(3);
	text2("OPERATION CARNAGE V1.0                                                         @", 0, 0, 31);

	cout << "\n\nCopyright (c) 1995 Robert Maidorn & Patrick Maidorn.";
	cout << "\nDistributed by Beaucomm Interactive.";

	cout << "\n\nChecking File Integrity... ";
	if (checkfile("resource.1") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.1 !!!";
		return 2;
	}
	if (checkfile("resource.2") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.2 !!!";
		return 2;
	}
	if (checkfile("resource.3") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.3 !!!";
		return 2;
	}
	if (checkfile("config.dat") == 1)
	{
		cout << "\n     ERROR. Couldn't open CONFIG.DAT !!!";
		return 2;
	}
	if (checkfile("high.scr") == 1)
	{
		cout << "\n     ERROR. Couldn't open HIGH.SCR !!!";
		return 2;
	}
	if (checkfile("resource.4") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.4 !!!";
		return 2;
	}
	if (checkfile("resource.5") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.5 !!!";
		return 2;
	}
	if (checkfile("resource.6") == 1)
	{
		cout << "\n     ERROR. Couldn't open RESOURCE.6 !!!";
		return 2;
	}

	cout << "\n\nMemory Allocation...";
	cout << "\nAvailable Memory: " << getfreememory() + 188 << ",000 bytes conventional Memory";
	if (getfreememory() < 340)
	{
		cout << "\n\nThere's not enough conventional memory available!";
		cout << "\nYou require at least 530k to run Carnage.\n";
		return 2;
	}
	if (XMSinit() == 0)
	{
		getXMSversion();
	}
	else
	{
		cout << "\n\nXMS Memory Allocation Error!";
		cout << "\nNo XMS Driver Available. Aborting Program.";
		cout << "\nYou require free XMS memory to run Carnage.";
		delay(1000);
		return 2;
	}

	countmem = checkfreeXMS();
	cout << "\nAvailable XMS Memory: " << countmem << "k";
	if (countmem < 1500)
	{
		cout << "\n\nNot enough XMS memory. You require at least 1.5MB of \ndefragmented XMS memory.";
		delay(2000);
		return 2;
	}

	handle = openfile("config.dat");
	readfile((char *)&keyup, 1, handle);
	readfile((char *)&keydown, 1, handle);
	readfile((char *)&keyleft, 1, handle);
	readfile((char *)&keyright, 1, handle);
	readfile((char *)&keyfire, 1, handle);
	readfile((char *)&keystrafe, 1, handle);
	readfile((char *)&keyselect, 1, handle);
	readfile((char *)&keyfireup, 1, handle);
	readfile((char *)&keyfiredown, 1, handle);
	readfile((char *)&keyfireleft, 1, handle);
	readfile((char *)&keyfireright, 1, handle);
	readfile((char *)&jyup, 2, handle);
	readfile((char *)&jydown, 2, handle);
	readfile((char *)&jxleft, 2, handle);
	readfile((char *)&jxright, 2, handle);
	readfile(&brightnesslevel, 1, handle);
	readfile(&volumelevel, 1, handle);
	readfile(&language, 1, handle);
	readfile(&controlmethod, 1, handle);
	readfile(&soundhardware, 1, handle);
	readfile((char *)&manual_port, 2, handle);
	readfile((char *)&manual_irq, 2, handle);
	readfile((char *)&manual_dma, 2, handle);
	readfile(&drive, 1, handle);
	closefile(handle);

	gravis = 0;
	if (soundhardware == 2) { soundhardware = 1; gravis = 1; }

	if ((spritebuffer = (char *)calloc(64000U, 1)) == NULL)
	{
		cout << "\nERROR WHILE CALLOC SPRITEBUFFER\n";
		delay(1000);
		return 2;
	}
	if ((roomspritebuffer = (char *)calloc(45000U, 1)) == NULL)
	{
		cout << "\nERROR WHILE CALLOC LOCALSPRITEBUFFER\n";
		delay(1000);
		return 2;
	}
	if ((soundbuffer = (char *)calloc(65000U, 1)) == NULL)
	{
		cout << "\nERROR WHILE CALLOC SOUNDBUFFER\n";
		delay(60000U);
		return 2;
	}
	musicavailable = 0;

	if (getfreememory() > 202 && soundhardware == 1)
	{
		musicavailable = 1;
		if ((musicbuffer = (char *)calloc(32000, 1)) == NULL)
		{
			cout << "\nERROR WHILE CALLOC MUSICBUFFER\n";
			delay(60000U);
			return 2;
		}
	}
	else
		musicavailable = 2;

	if ((soundbufferb = (char *)calloc(25000, 1)) == NULL)
	{
		cout << "\nERROR WHILE CALLOC SOUNDBUFFER (B)\n";
		delay(60000U);
		return 2;
	}

	if (screensetup() == 1)
	{
		cout << "\nERROR while screensetup";
		delay(1000);
		return 2;
	}

	if (soundhardware == 0)
	{
		cout << "\n\n'No sound' option selected.";
		musicavailable = 0;
	}
	else
	{
		cout << "\n\nInstalling Soundcard.... ";
		if (gravis == 1) cout << "\nIMPORTANT: Remember to run SBOS before Carnage!!!";

		if (manual_irq != 0xFFFF || manual_port != 0xFFFF || manual_dma != 0xFFFF)
		{
			cout << "\nManual Setup parameter(s): ";
			if (manual_port != 0xFFFF) cout << "Port: " << manual_port << " (dec). ";
			if (manual_irq != 0xFFFF) cout << "IRQ: " << manual_irq << ". ";
			if (manual_dma != 0xFFFF) cout << "DMA: " << manual_dma << ". ";
		}
		if (soundsetup() != 0)
		{
			cout << "\n\nSoundhardware could not be properly detected.";
			cout << "\nSelecting 'No Sound' option.";
			soundhardware = 0;
			musicavailable = 0;
		}
		else
		{
			cout << "\nSound installed.";
			soundhardware = 1;
			soundon = musicon = 1;
		}
	}

	if (countmem < 1900)
		if (soundhardware == 1)
		{
			if (musicavailable == 2)
			{
				cout << "\n\nThere's not enough XMS and not enough conventional memory free for Music.";
				cout << "\nYou require 1.9MB XMS free and 565k conventional Memory for Music.";
			}
			else
			{
				cout << "\n\nThere's not enough XMS Memory free for Music.";
				cout << "\nYou require 1.9MB XMS free for Music.";
			}
			musicavailable = 0;
		}

	installnewhandler();
	if (musicavailable == 2 && soundhardware == 1)
	{
		cout << "\n\nThere's not enough conventional memory free for Music.";
		cout << "\nYou require at least 565k free conventional memory for Music.";
		musicavailable = 0;
	}
	if (musicavailable == 0 && soundhardware == 1)
	{
		cout << "\n\nYou may run the game without music (Press Return) or exit back to";
		cout << "\nDOS now (Press Space), in order to free up more memory.";
		do
			count = keybstatus[28];
		while ((count | keybstatus[57]) == 0);
		if (count == 0) return 1;
	}

	tilesXMShandle = allocateXMS(800);
	if (XMSerror == 0)
	{
	}
	else
	{
		cout << "\nERROR during XMS allocation:" << XMSerror;
		delay(2000);
		return 1;
	}
	sprite1XMShandle = allocateXMS(65);
	sound1XMShandle = allocateXMS(65);
	sound2XMShandle = allocateXMS(65);
	if (musicavailable == 1) music1XMShandle = allocateXMS(300);
	sprite2XMShandle = allocateXMS(65);
	player1XMShandle = allocateXMS(10);
	player2XMShandle = allocateXMS(10);
	voiceXMShandle = allocateXMS(130);
	motzXMShandle = allocateXMS(60);
	bigexploXMShandle = allocateXMS(200);
	if (XMSerror == 0)
	{
	}
	else
	{
		cout << "\nERROR during XMS allocation:" << XMSerror;
		delay(2000);
		return 1;
	}

	cout << "\n\nChecking Joystick: ";
	if (joystickgetresistance() == 1)
	{
		cout << "No Joystick found! Use the Keyboard to play Carnage.";
		joyavail = 0;
	}
	else
	{
		cout << "Joystick found.";
		joyavail = 1;
	}

	if ((jydown == 0 || jxright == 0) && joyavail == 1)
	{
		joyavail = 0;
		cout << "\nRemember to Calibrate your Joystick (in the Options Menu).\n";
	}

	cout << "\n\nLoading Data";
	if (loaddata() == 1)
	{
		cout << "\nERROR while loaddata";
		delay(1000);
		return 1;
	}

	count = start_fastclock();

	if (brightnesslevel < 1 && brightnesslevel > 5) brightnesslevel = 2;
	if (volumelevel < 1 && volumelevel > 5) volumelevel = 4;

	language = 1;

	handle = openfile("high.scr");
	for (count = 0; count < 10; count++)
		for (count2 = 0; count2 < 10; count2++)
			readfile(&highscore[count][count2], 1, handle);

	for (count = 0; count < 10; count++)
	{
		readfile((char *)&highscores[count][0], 2, handle);
		readfile((char *)&highscores[count][1], 2, handle);
	}
	closefile(handle);

	for (count = 0; count < 50; count++) passwordflag[count] = 0;

	cout << "\n\nSetup completed.";
	cout << " Current memory free: " << getfreememory() << "k.";
	cout << " XMS:" << checkfreeXMS() << "k";

	delay(60000U);

	if (askpassword() == 1)
	{
		cout << "\n\n\nSecurity Clearance not granted. Please try again. \n";
		return 1;
	}
	title();
	return 0;
}

// lines 539-726
void title(void)
{
	i16 count;

	setscreen(0x13);

	loadfile("graphics\\beaucomm.pal", pallette, 768);
	pallette[0] = pallette[1] = pallette[2] = 0;
	loadbkg("graphics\\beaucomm.bkg");
	loadfile("sound\\beaucomm.dwd", soundbuffer, 35772U);
	setpallette(emptypallette, 0, 256);
	copybackground();
	flipscreen();
	soundplay(4, 0, 0, 999, 1);
	fadein(pallette);
	delay(30000);
	waitforsoundstop();
	fadeout(pallette);

	delay(8000);

	loadfile("graphics\\midnight.pal", pallette, 768);
	for (count = 0; count < 768; count++)
	{
		pallette[count] = pallette[count] * 1.4;
		if (pallette[count] > 63) pallette[count] = 63;
	}

	u16 handle = openfile("graphics\\midnight.res");
	readfile(spritebuffer, 47258U, handle);
	readfile(roomspritebuffer, 25288, handle);
	closefile(handle);
	loadfile("sound\\swell1b.dwd", soundbuffer, 63296U);

	clearscreen();
	clearbkg();
	flipscreen();

	char fadepallette[768];
	i16 fadecount = 0;
	i16 fadecount2 = 0;
	i16 waitperiod = 160;
	soundplay(3, 0, 0, 999, 1);
	for (count = 0; count < waitperiod; count++)
	{
		if (count > 0 && sys_skip_active()) break;  // PORT: Skip waits
		checktimer();
		if (count < 16)
		{
			fadecount++;
			for (fadecount2 = 0; fadecount2 < 768; fadecount2++)
				fadepallette[fadecount2] = (pallette[fadecount2] * fadecount) >> 4;

			setpallette(fadepallette, 0, 128);
			setpallette(fadepallette, 128, 128);
		}
		if (waitperiod - 16 < count)
		{
			fadecount--;
			for (fadecount2 = 0; fadecount2 < 768; fadecount2++)
				fadepallette[fadecount2] = (pallette[fadecount2] * fadecount) >> 4;

			setpallette(fadepallette, 0, 128);
			setpallette(fadepallette, 128, 128);
		}
		setsprite(spritebuffer, 21, 40, 192, 0);
		setsprite(spritebuffer + 7904, 121, 40, 192, 0);
		setsprite(spritebuffer + 21970, 21 - count, 40, 192, 0);
		setsprite(spritebuffer + 34614U, 181 - count, 40, 192, 0);
		setsprite(spritebuffer + 21970, 341 - count, 40, 192, 0);
		setsprite(roomspritebuffer, 0, 40, 192, 0);
		setsprite(roomspritebuffer + 12644, 160, 40, 192, 0);
		synctimer();
		flipscreen();
	}

	setpallette(emptypallette, 0, 256);
	waitforsoundstop();

	loaddataforgame();
	setpallette(emptypallette, 0, 256);
	clearscreen();
	clearbkg();
	loadfile("graphics\\open2.pal", pallette, 768);
	for (count = 0; count < 48; count++) pallette[count + 3] = tilpal[count];
	loadbkg("graphics\\open2.bkg");

	copybackground();
	flipscreen();
	loadfile("graphics\\titleb.res", spritebuffer, 11732);

	loadfile("graphics\\operat.res", spritebuffer + 20000, 1924);
	loadfile("sound\\carnage.dwd", soundbuffer + 12000, 7424);
	loadfile("sound\\bigboom.dwd", soundbuffer + 19424, 15680);
	loadfile("sound\\explo2.dwd", soundbuffer + 35104U, 6192);
	loadfile("sound\\explot.dwd", soundbuffer + 41296U, 6561);
	loadfile("sound\\intro.dwd", soundbuffer + 47857U, 10512);

	setpallette(pallette, 0, 256);
	transferfromXMS(11520, voiceXMShandle, 50500U, 1, soundbufferb);
	soundplay(4, 1, 0, 999, 1);
	delay(15000);
	waitforsoundstop();

	soundplay(3, 0, 47857U, 1999, 1);
	for (count = 80; count >= 0; count -= 16)
	{
		if (count < 80 && sys_skip_active()) goto skipintro;  // PORT: Skip waits
		checktimer();
		incscale(spritebuffer + 20000, 80 - count / 2, 39 - count / 10, count + 158, count / 8 + 10, 160, 12);
		flipscreen();
		if (count != 0)
		{
			erasesprite(30, 30, 129, 30, 192, 0);
			erasesprite(160, 30, 130, 30, 192, 0);
		}
		synctimer();
	}
	waitforsoundstop();

	i16 x, y;
	char count2, count3;
	for (count2 = 0; count2 < 7; count2++)
	{
		char a;

		a = count2 < 4 ? count2 + 1 : count2 - 3;
		soundplay(a, 0, 41296U, 999, 1);
		for (count = 80; count >= 0; count -= 16)
		{
			if (keybstatus[57] | keybstatus[1] == 1 || sys_skip_active()) goto skipintro;  // PORT: Skip waits
			checktimer();
			for (count3 = 0; count3 < count2; count3++)
				setsprite(spritebuffer + count3 * 1676, count3 * 44 + 4, 60, 192, 0);

			x = count2 * 44 + 4 - count / 2 + (count / 6) * (count2 - 3);
			y = 60 - (count >> 1);
			if (keybstatus[57] | keybstatus[1] == 1 || sys_skip_active()) goto skipintro;  // PORT: Skip waits
			incscale(spritebuffer + count2 * 1676, x, y, count + 44, count + 38, 44, 38);
			setsprite(spritebuffer + 20000, 80, 39, 192, 0);

			flipscreen();

			erasesprite(x, y, count + 44, count + 38, 192, 0);

			synctimer();
		}

		for (count3 = 0; count3 < 3; count3++)
		{
			checktimer();
			synctimer();
		}
	}

	for (count3 = 0; count3 < 7; count3++)
		setsprite(spritebuffer + count3 * 1676, count3 * 44 + 4, 60, 192, 0);

	flipscreen();
	waitforsoundstop();
	for (count = 0; count < 3; count++)
	{
		if (keybstatus[57] | keybstatus[1] == 1 || sys_skip_active()) goto skipintro;  // PORT: Skip waits
		checktimer();
		synctimer();
	}

	flipscreen();
	soundplay(1, 0, 12000, 999, 1);
	waitforsoundstop();
	for (count = 0; count < 20; count++)
	{
		if (keybstatus[57] | keybstatus[1] == 1 || sys_skip_active()) goto skipintro;  // PORT: Skip waits
		checktimer();
		synctimer();
	}

	soundplay(2, 0, 19424, 999, 1);
	fade2white(pallette);
	fadeout(pallette);
	waitforsoundstop();

skipintro:
	waitforsoundstop();
}

// lines 727-737
u16 getfreememory(void)
{
	u16 memory;

	memory = 40000;  // PORT: was a DOS memory query; report plenty of free paragraphs

	memory = memory / 62;
	return memory;
}

// lines 738-897
void optionscreen(void)
{
	currentroom = 0;

	setpallette(emptypallette, 0, 256);
	loadbkg("graphics\\plasma.bkg");
	copybackground();
	flipscreen();

	loaddataforoptions();
	setpallette(pallette, 0, 256);
	musicstart(1);

	do
	{
		count = 0;

		copybackground();

		firstmenutext();
		flipscreen();

		keybstatus[1] = keybstatus[28] = keybstatus[57] = 0;
		option = selectoption(25, 20, 7);

		keybstatus[28] = keybstatus[57] = 0;

		if (option == 0)
		{
			dstage = 1;

			currentroom = 1;
			startnewgame();
			currentroom = 0;

			dstage = 1;
		}

		if (option == 1)
		{
			entername("PLEASE ENTER PASSWORD@", 16, 0);

			currentroom = 0;

			dstage = 1;
		}

		if (option == 2)
			moreoptions();

		if (option == 3)
		{
			char *storyscreen = WSTR("text\\story1.pag");
			char storyscreencount = 1;
			char storyscreenflag = 0;
			while (storyscreenflag == 0)
			{
				storyscreen[10] = storyscreencount + '0';
				dotextpage(storyscreen);

				if (storyscreencount == 1) { menutext("THE STORY SO FAR@", 64, 5); flipscreen(); }
				for (count = 1; count < 20; count++)
				{
					checktimer();
					synctimer();
				}

				char storyscreenflag2 = 0;
				while (storyscreenflag2 == 0)
				{
					if (keybstatus[208] | keybstatus[205] | keybstatus[80] | keybstatus[77] | keybstatus[209] == 1)
					{
						for (count = 0; count < 256; count++) keybstatus[count] = 0;
						storyscreenflag2 = 1;
						if (storyscreencount++ == 8) { storyscreencount = 8; storyscreenflag = 1; }
					}
					if (keybstatus[200] | keybstatus[203] | keybstatus[72] | keybstatus[75] | keybstatus[201] == 1)
					{
						for (count = 0; count < 256; count++) keybstatus[count] = 0;
						storyscreenflag2 = 1;
						if (storyscreencount-- == 1) storyscreencount = 1;
					}
					if (keybstatus[1] == 1)
						storyscreenflag2 = storyscreenflag = 1;
				}
			}

			setpallette(emptypallette, 0, 256);
			loadbkg("graphics\\plasma.bkg");
			copybackground();
			flipscreen();
			setpallette(pallette, 0, 256);

		}

		if (option == 4) instructions();
		if (option == 5)
			highscorelist();

		if (option == 6)
		{
			dotextpage("text\\credits.pag");
			menutext("OPERATION CARNAGE@", 58, 4);
			flipscreen();
			for (count = 1; count < 10; count++)
			{
				checktimer();
				synctimer();
			}

			do ; while (keybstatus[57] | keybstatus[28] == 1);

			do ; while (keybstatus[57] == 0 && keybstatus[28] == 0);
			setpallette(emptypallette, 0, 256);
			loadbkg("graphics\\plasma.bkg");
			copybackground();
			flipscreen();
			setpallette(pallette, 0, 256);

		}

		if (option == 7)
		{
			copybackground();

			menutext("EXIT TO DOS@", 94, 80);
			menutext("Y OR N@", 124, 100);

			flipscreen();
			char flag1 = 2;
			keybstatus[21] = keybstatus[44] = keybstatus[49] = keybstatus[36] = 0;
			do
			{
				cycleupdate();
				if (keybstatus[21] | keybstatus[44] | keybstatus[36] == 1)
					flag1 = 1;
				if (keybstatus[49] == 1)
					flag1 = 0;
			} while (flag1 == 2);
			if (flag1 == 0) option = 0;
		}
	} while (option != 7);

	musicstop();
}

// lines 898-966: the end sequence (frames streamed from RESOURCE.6 with timed sounds)
void endanim(void)
{
	i16 count;

	musicstop();
	soundstop();

	char soundframe[168] = {0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0, 2, 0, 1, 0, 0, 2, 1, 0, 0, 0,
		0, 3, 0, 0, 0, 2, 0, 0, 0, 0, 3, 1, 0, 4, 0, 1, 0, 1, 0, 9, 3, 0, 0, 1, 0, 9, 2, 1, 0, 0, 9, 9,
		0, 1, 0, 9, 0, 9, 9, 2, 1, 1, 0, 9, 3, 2, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 5, 0, 6, 6, 0, 6, 6, 6, 0, 5, 9, 0, 6, 0, 6, 0, 6, 2, 1, 7, 7, 0, 7, 0, 3, 0, 4, 3, 0, 3, 2,
		0, 2, 1, 1, 1, 2, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 2, 1, 0, 0, 0, 0, 0, 1, 0, 3, 0, 2, 0, 0, 0, 0,
		3, 1, 0, 1, 0, 0, 1, 0};
	u16 soundframeoffset[10][2] = {{0, 0}, {0, 0}, {0, 6720}, {0, 12096}, {0, 17857},
		{0, 27649U}, {0, 33857U}, {0, 42177U}, {0, 56257U}, {1, 0}};
	char *soundframename = WSTR("sound\\ends1.dwd");
	char count77, exx, soundframechannel;

	for (count77 = 1; count77 < 8; count77++)
	{
		soundframename[10] = count77 + '0';
		loadfile(soundframename, soundbuffer + soundframeoffset[count77][1], soundframeoffset[count77 + 1][1] - soundframeoffset[count77][1]);
	}
	loadfile("sound\\ends8.dwd", soundbuffer + soundframeoffset[8][1], 2592);
	loadfile("sound\\ends9.dwd", soundbufferb, 18304);
	fadeout(pallette);
	clearbkg();
	clearscreen();
	flipscreen();
	loadfile("graphics\\end.pal", pallette, 768);
	setpallette(pallette, 0, 256);

	soundframechannel = 1;

	void far *screenaddress2 = MK_FP(screen1seg, 0);
	char far *screenaddress = (char far *)screenaddress2;
	u16 handle = openfile("resource.6");
	for (count = 0; count < 167; count++)
	{
		checktimer();
		exx = soundframe[count];
		if (exx > 0)
			soundplay(soundframechannel, soundframeoffset[exx][0], soundframeoffset[exx][1], 999, 1);
		if (count == 116) soundplay(1, 0, soundframeoffset[8][1], 999, 0);
		if (soundframechannel++ == 4)
			if (count < 115) soundframechannel = 1;
			else soundframechannel = 2;

		readfile(screenaddress + 11840, 42560U, handle);
		flipscreen();
		synctimer2();
	}
	closefile(handle);
	for (count = 1; count < 80; count++)
	{
		checktimer();
		synctimer();
	}
	fadeout(pallette);
	soundstop();
}

// lines 967-1008
void firstmenutext(void)
{
	menutext("START NEW GAME@", 76, 25);
	menutext("ENTER PASSWORD@", 76, 45);
	menutext("OPTIONS@", 118, 65);
	menutext("STORY@", 130, 85);
	menutext("INSTRUCTIONS@", 88, 105);
	menutext("HIGHSCORES@", 100, 125);
	menutext("CREDITS@", 118, 145);
	menutext("EXIT TO DOS@", 94, 165);
	loadfile("graphics\\copy.res", spritebuffer + 60000U, 2568);
	setsprite(spritebuffer + 60000U, 0, 188, 200, 0);
	setsprite(spritebuffer + 61284U, 160, 188, 200, 0);
	menutextarrow[0] = 104;
	menutextarrow[1] = 104;
	menutextarrow[2] = 62;
	menutextarrow[3] = 40;
	menutextarrow[4] = 92;
	menutextarrow[5] = 70;
	menutextarrow[6] = 62;
	menutextarrow[7] = 86;
}

// lines 1010-1144
void moreoptions(void)
{
	u16 handle;

	option = 0;

	do
	{
		count = 0;
		copybackground();

		char *controlmethodtext;

		if (controlmethod == 1) controlmethodtext = WSTR("STANDARD CONTROL METHOD@");
		if (controlmethod == 2) controlmethodtext = WSTR("ADVANCED CONTROL METHOD@");

		char *brightnesstext = WSTR("BRIGHTNESS 1@");

		brightnesstext[11] = brightnesslevel + '0';

		menutext("OPTIONS@", 118, 35);
		menutext(controlmethodtext, 22, 65);
		if (fastgameplay == 8)
			menutext("FAST GAMEPLAY@", 82, 85);
		else
			menutext("SLOW GAMEPLAY@", 82, 85);

		menutext(brightnesstext, 88, 105);
		menutext("CALIBRATE JOYSTICK@", 52, 125);

		menutext("EXIT@", 136, 145);
		menutextarrow[0] = 150;
		menutextarrow[1] = 120;
		menutextarrow[2] = 104;

		menutextarrow[3] = 128;
		menutextarrow[4] = 44;

		flipscreen();

		option = selectoption(65, 20, 4);

		if (option == 0)
			if (controlmethod == 2) controlmethod = 1;
			else controlmethod = 2;

		if (option == 1)
			if (fastgameplay == 8) fastgameplay = 11;
			else fastgameplay = 8;

		if (option == 2)
		{
			if (brightnesslevel < 5) brightnesslevel++;
			else brightnesslevel = 1;
			char *filename = WSTR("graphics\\options1.pal");
			filename[16] = brightnesslevel + '0';
			loadfile(filename, pallette, 384);
			pallette[0] = pallette[1] = pallette[2] = 0;
			setpallette(pallette, 0, 128);
		}
		if (option == 3)
			calibratejoystick();
	} while (option != 4);

	handle = openfile("config.dat");
	writetofile((char *)&keyup, 1, handle);
	writetofile((char *)&keydown, 1, handle);
	writetofile((char *)&keyleft, 1, handle);
	writetofile((char *)&keyright, 1, handle);
	writetofile((char *)&keyfire, 1, handle);
	writetofile((char *)&keystrafe, 1, handle);
	writetofile((char *)&keyselect, 1, handle);
	writetofile((char *)&keyfireup, 1, handle);
	writetofile((char *)&keyfiredown, 1, handle);
	writetofile((char *)&keyfireleft, 1, handle);
	writetofile((char *)&keyfireright, 1, handle);
	writetofile((char *)&jyup, 2, handle);
	writetofile((char *)&jydown, 2, handle);
	writetofile((char *)&jxleft, 2, handle);
	writetofile((char *)&jxright, 2, handle);
	writetofile(&brightnesslevel, 1, handle);
	writetofile(&volumelevel, 1, handle);
	writetofile(&language, 1, handle);
	writetofile(&controlmethod, 1, handle);
	closefile(handle);
	option = 0;
}

// lines 1145-1256: menu cursor; returns the chosen line (or max / -1 on Esc)
char selectoption(i16 firsty, char ystep, char max)
{
	do
	{
		setsprite(spritebuffer + 5328, 148 - menutextarrow[option], firsty + option * ystep, 199, 0);
		setsprite(spritebuffer + 5476, menutextarrow[option] + 160, firsty + option * ystep, 199, 0);
		flipscreen();
		erasesprite(148 - menutextarrow[option], firsty + option * ystep, 12, 12, 199, 0);
		erasesprite(menutextarrow[option] + 160, firsty + option * ystep, 12, 12, 199, 0);
		oldoption = option;
		i16 maxdemocount = 0;
		do
		{
			cycleupdate();
			if (firsty == 25)
			{
				if (keybstatus[49] & keybstatus[30] & keybstatus[50] == 1)
				{
					endanim();
					loaddataforoptions();
					setpallette(emptypallette, 0, 256);
					loadbkg("graphics\\plasma.bkg");
					copybackground();

					firstmenutext();
					setsprite(spritebuffer + 5328, 148 - menutextarrow[option], firsty + option * ystep, 199, 0);
					setsprite(spritebuffer + 5476, menutextarrow[option] + 160, firsty + option * ystep, 199, 0);
					flipscreen();
					erasesprite(148 - menutextarrow[option], firsty + option * ystep, 12, 12, 199, 0);
					erasesprite(menutextarrow[option] + 160, firsty + option * ystep, 12, 12, 199, 0);
					musicstart(1);
				}

				if (maxdemocount++ == 400)
				{
					maxdemocount = 0;
					demomode = 1;
					democounter = 300;
					dstage = random(5) + 1;
					currentroom = random(3) + 1;
					if (dstage == 3) currentroom = 1;
					startnewgame();
					firstmenutext();
					setsprite(spritebuffer + 5328, 148 - menutextarrow[option], firsty + option * ystep, 199, 0);
					setsprite(spritebuffer + 5476, menutextarrow[option] + 160, firsty + option * ystep, 199, 0);
					flipscreen();
					erasesprite(148 - menutextarrow[option], firsty + option * ystep, 12, 12, 199, 0);
					erasesprite(menutextarrow[option] + 160, firsty + option * ystep, 12, 12, 199, 0);

					currentroom = 0;

					dstage = 1;

					demomode = 0;
					democounter = 0;
					count = 0;
					keybstatus[28] = keybstatus[57] = keybstatus[1] = keybstatus[72] = keybstatus[80] = keybstatus[200] = keybstatus[208] = 0;
				}
			}

			if (joyavail == 1) joystickposition();
			if (keybstatus[72] == 1 || keybstatus[200] == 1 || (joyavail == 1 && joyy == 0))
			{
				option--;
				if (option < 0) option = max;

				keybstatus[72] = 0;
			}
			if (keybstatus[80] == 1 || keybstatus[208] == 1 || (joyavail == 1 && joyy == 2))
			{
				option++;
				if (option == max + 1) option = 0;

				keybstatus[80] = 0;
			}
			if (keybstatus[28] == 1 || keybstatus[57] == 1 || (joyavail == 1 && joyb1 == 1)) count = -1;
			if (keybstatus[1] == 1)
				if (firsty == 75)
				{
					count = -1; option = -1;
				}
				else
				{
					count = -1; option = max;
				}
			keybstatus[28] = keybstatus[57] = keybstatus[1] = keybstatus[72] = keybstatus[80] = keybstatus[200] = keybstatus[208] = 0;
			if (joyavail == 1)
				do
				{
					joystickposition();
					cycleupdate();
				} while (keybstatus[255] != 0 || keybstatus[249] != 0 || keybstatus[248] != 0);

			if (keybstatus[61] | keybstatus[62] != 0)
			{
				keybstatus[61] = keybstatus[62] = 0;
				if (musicon == 0) { musicon = 1; musicstart(1); }
				else { musicstop(); musicon = 0; }
			}
		} while (option == oldoption && count == 0);

	} while (count == 0);

	do
	{
		if (joyavail == 1) joystickposition();
		else joyb1 = 0;
	} while (joyb1 != 0);
	keybstatus[28] = 0; keybstatus[1] = 0;

	return option;
}

// lines 1257-1284: menu palette cycling (once every other frame)
void cycleupdate(void)
{
	checktimer();
	synctimer();
	if (++cyclecounter == 2)
	{
		colorcycle(pallette, 128, 127);
		plasmacounter += 3;
		if (plasmacounter == 4320) plasmacounter = 0;
		pallette[762] = *(spritebuffer + palletteoffset + plasmacounter);
		pallette[763] = *(spritebuffer + palletteoffset + plasmacounter + 1);
		pallette[764] = *(spritebuffer + palletteoffset + plasmacounter + 2);
		colorcycle(pallette, 128, 127);
		plasmacounter += 3;
		if (plasmacounter == 4320) plasmacounter = 0;
		pallette[762] = *(spritebuffer + palletteoffset + plasmacounter);
		pallette[763] = *(spritebuffer + palletteoffset + plasmacounter + 1);
		pallette[764] = *(spritebuffer + palletteoffset + plasmacounter + 2);
		colorcycle(pallette, 128, 127);
		plasmacounter += 3;
		do ; while (globalflag2 == 0);
		if (plasmacounter == 4320) plasmacounter = 0;
		pallette[762] = *(spritebuffer + palletteoffset + plasmacounter);
		pallette[763] = *(spritebuffer + palletteoffset + plasmacounter + 1);
		pallette[764] = *(spritebuffer + palletteoffset + plasmacounter + 2);
		setpallette(pallette, 0, 128);
		setpallette(pallette, 128, 128);
		cyclecounter = 0;
	}
}

// lines 1285-1323: wait for all keys up, a key down, and all keys up again
void waitforkey(char cycle)
{
	i16 count;
	char flag1;

	flag1 = 0;
	do
	{
		flag1 = 0;
		if (cycle == 1) cycleupdate();

		for (count = 0; count < 256; count++)
			if (keybstatus[count] == 1) flag1 = 1;

	} while (flag1 == 1);

	flag1 = 0;
	do
	{
		if (cycle == 1) cycleupdate();

		for (count = 0; count < 256; count++)
			if (keybstatus[count] == 1) flag1 = 1;

	} while (flag1 == 0);

	do
	{
		flag1 = 0;
		if (cycle == 1) cycleupdate();

		for (count = 0; count < 256; count++)
			if (keybstatus[count] == 1) flag1 = 1;

	} while (flag1 == 1);
}

// lines 1324-1438
void startnewgame(void)
{
	char flag3, flagxx;

	copybackground();

	flag3 = 0;
	if (dstage > 2) flag3 = 1;
	continues = 3;

	if (demomode == 0)
	{
		menutext("SELECT DIFFICULTY@", 58, 50);
		if (dstage == 1 || dstage == 2)
			menutext("EASY@", 136, 75);
		menutext("NORMAL@", 124, 95 - flag3 * 20);
		menutext("HARD@", 136, 115 - flag3 * 20);
		menutext("MAYHEM@", 124, 135 - flag3 * 20);
		menutextarrow[0] = 50;
		menutextarrow[1] = 60;
		menutextarrow[2] = 50;
		menutextarrow[3] = 60;

		flipscreen();

		count = 0;
		option = 1;
		difficulty = selectoption(75, 20, 3 - flag3) + flag3;
		option = 1;
		keybstatus[28] = keybstatus[57] = 0;
	}
	else
		difficulty = 2;
	if (difficulty - flag3 != -1)
	{
		for (count = 0; count < 10; count++)
		{
			ammo[count] = 0;
			weapon[count] = 0;
		}
		ammo[1] = 1584;
		weapon[1] = 1;
		playerfiringconfig = 1;
		effect = 0;
		lives = 3;
		do ; while (globalflag1 == 0);
		morescore = score = scoremax = 0;

		playerrunningdir = 1;
		playerrunningcounter = 20;
		entrancex = 16;
		entrancey = 80;
		entrancedir = 1;
		supermario = 0;
		bombs = 3;
		powerup = 0;
		powerupcounter = 0;
		if (helpscreen == 0 && demomode == 0)
		{
			helpscreen = 1;
			fadeout(pallette);
			setpallette(emptypallette, 0, 256);

			loadbkg("graphics\\instr2e.bkg");

			copybackground();
			flipscreen();
			loadfile("graphics\\game2.pal", pallette, 768);
			fadein(pallette);
			waitforkey(0);
		}

		if (demomode == 0)
		{
			musicstop();
			soundstop();
		}
		levelstart(0);
		flagxx = maingame();
		firing_sound = 0;

		setpallette(emptypallette, 0, 256);

		keybstatus[1] = 0;

		loaddataforoptions();

		loadbkg("graphics\\plasma.bkg");
		plasmacounter = 0;
		if (demomode == 0)
		{
			if (!sys_cheated() && flagxx == 0) checkhighscore();  // PORT: cheats
			checkpassword();
		}
		copybackground();
		flipscreen();
		if (demomode == 0) musicstart(1);
		setpallette(pallette, 0, 256);
	}

	option = 0;
}

// lines 1439-1535: the copy-protection password prompt. Almost all of it is
// compiled out in this build; what is left just lets the game through.
char askpassword(void)
{
	globalflag1 = 1;
	globalflag2 = -1;
	return 0;
}

// lines 1536-1666
void calibratejoystick(void)
{
	u16 x1, x2, x3, y1, y2, y3;
	char abortflag;

	copybackground();

	menutext("JOYSTICK CALIBRATION@", 40, 30);
	abortflag = 0;

	if (joystickgetresistance() == 1)
	{
		smalltext("NO JOYSTICK CONNECTED!@", 72, 85);
		smalltext("PRESS SPACE@", 116, 100);

		flipscreen();
		joyavail = 0;
		keybstatus[57] = 0;
		do
			cycleupdate();
		while (keybstatus[57] == 0);
		keybstatus[57] = 0;
		goto calibrationend;
	}
	joyavail = 1;

	smalltext("MOVE JOYSTICK/GAMEPAD TO@", 64, 80);
	smalltext("UPPER LEFT CORNER AND@", 76, 90);
	smalltext("PRESS BUTTON 1@", 104, 100);

	flipscreen();
	do
	{
		cycleupdate();
		abortflag = keybstatus[1];
	} while ((inportb(0x201) & 0x10) && abortflag == 0);
	if (abortflag != 0) return;
	joystickgetresistance();
	x1 = jresistancex;
	y1 = jresistancey;
	do
		cycleupdate();
	while ((inportb(0x201) & 0x10) == 0);
	erasesprite(64, 80, 220, 30, 199, 0);

	smalltext("CENTRE JOYSTICK AND@", 84, 85);
	smalltext("PRESS BUTTON 1@", 104, 95);

	flipscreen();
	do
	{
		cycleupdate();
		abortflag = keybstatus[1];
	} while ((inportb(0x201) & 0x10) && abortflag == 0);

	if (abortflag != 0) return;
	joystickgetresistance();
	x2 = jresistancex;
	y2 = jresistancey;
	do
		cycleupdate();
	while ((inportb(0x201) & 0x10) == 0);
	erasesprite(64, 80, 220, 30, 200, 0);

	smalltext("MOVE JOYSTICK/GAMEPAD TO@", 64, 80);
	smalltext("LOWER RIGHT CORNER AND@", 72, 90);
	smalltext("PRESS BUTTON 1@", 104, 100);

	flipscreen();
	do
	{
		cycleupdate();
		abortflag = keybstatus[1];
	} while ((inportb(0x201) & 0x10) && abortflag == 0);
	if (abortflag != 0) return;
	joystickgetresistance();
	x3 = jresistancex;
	y3 = jresistancey;
	do
		cycleupdate();
	while ((inportb(0x201) & 0x10) == 0);

	jxleft = x1 + (x2 - x1) / 2;
	jxright = x2 + (x3 - x2) / 2;
	jyup = y1 + (y2 - y1) / 2;
	jydown = y2 + (y3 - y2) / 2;

	erasesprite(64, 80, 220, 30, 200, 0);

	smalltext("CALIBRATION COMPLETED@", 76, 85);
	smalltext("PRESS SPACE@", 116, 100);

	flipscreen();
	keybstatus[57] = 0;
	do
		cycleupdate();
	while (keybstatus[57] == 0);
	keybstatus[57] = 0;
calibrationend:
	;
}

// lines 1668-1718: the four instruction pages
void instructions(void)
{
	char *filename;
	i16 count;
	char page, flag1;
	char *filename2, *filename3;

	setpallette(emptypallette, 0, 256);
	filename = WSTR("graphics\\game1.pal");
	filename[13] = brightnesslevel + '0';
	loadfile(filename, pallette, 768);

	page = 1;
	flag1 = 0;
	filename2 = WSTR("graphics\\instr1e.bkg");
	do
	{
		filename2[14] = page + '0';
		filename2[15] = 'e';
		loadbkg(filename2);
		copybackground();
		flipscreen();
		for (count = 1; count < 20; count++)
		{
			checktimer();
			synctimer();
		}
		setpallette(pallette, 0, 256);
		flag1 = 0;
		do
		{
			if (keybstatus[1] == 1) flag1 = 3;
			if (keybstatus[208] | keybstatus[205] | keybstatus[80] | keybstatus[77] | keybstatus[209] | keybstatus[248] | keybstatus[250] == 1)
			{
				flag1 = 1;
				if (++page == 5) page = 1;
				for (count = 0; count < 256; count++) keybstatus[count] = 0;
			}
			if (keybstatus[200] | keybstatus[203] | keybstatus[72] | keybstatus[75] | keybstatus[201] | keybstatus[249] | keybstatus[251] == 1)
			{
				flag1 = 1;
				if (--page == 0) page = 4;
				for (count = 0; count < 256; count++) keybstatus[count] = 0;
			}
		} while (flag1 == 0);
	} while (flag1 != 3);
	setpallette(emptypallette, 0, 256);
	loadbkg("graphics\\plasma.bkg");
	copybackground();
	flipscreen();
	filename3 = WSTR("graphics\\options1.pal");
	filename3[16] = brightnesslevel + '0';
	loadfile(filename3, pallette, 768);
	pallette[0] = pallette[1] = pallette[2] = 0;
	setpallette(pallette, 0, 256);
	plasmacounter = 0;
}

// lines 1719-1745
void highscorelist(void)
{
	char digit, count2, count3;
	u16 score2;

	copybackground();

	menutext("HIGHSCORES@", 100, 20);
	for (count3 = 0; count3 < 10; count3++)
	{
		score2 = highscores[count3][1];
		for (count2 = 0; count2 < 4; count2++)
		{
			digit = score2 - score2 / 10 * 10;
			score2 = score2 / 10;
			setsprite(spritebuffer + (digit + 16) * 104 + 10000, 244 - count2 * 8, count3 * 10 + 50, 200, 0);
		}
		score2 = highscores[count3][0];
		for (count2 = 0; count2 < 4; count2++)
		{
			digit = score2 - score2 / 10 * 10;
			score2 = score2 / 10;
			setsprite(spritebuffer + (digit + 16) * 104 + 10000, 212 - count2 * 8, count3 * 10 + 50, 200, 0);
		}
		for (count2 = 0; count2 < 10; count2++)
		{
			digit = highscore[count3][count2];
			setsprite(spritebuffer + (digit - 32) * 104 + 10000, count2 * 8 + 76, count3 * 10 + 50, 200, 0);
		}
	}
	flipscreen();
	waitforkey(1);
}

// lines 1746-1797
void checkhighscore(void)
{
	char count, count2, count3;

	for (count = 0; count < 10; count++)
	{
		if (highscores[count][0] < morescore || (highscores[count][0] == morescore && highscores[count][1] < score))
		{
			if (count < 9)
				for (count2 = 9; count2 > count; count2--)
				{
					highscores[count2][0] = highscores[count2 - 1][0];
					highscores[count2][1] = highscores[count2 - 1][1];
					for (count3 = 0; count3 < 10; count3++)
						highscore[count2][count3] = highscore[count2 - 1][count3];
				}

			clearscreen();
			flipscreen();
			setpallette(pallette, 0, 256);
			transferfromXMS(8500, voiceXMShandle, 14000, 1, soundbufferb);
			soundplay(4, 1, 0, 999, 1);
			for (count2 = 0; count2 < 3; count2++)
			{
				clearscreen();
				menutext("HIGHSCORE@", 106, 80);
				flipscreen();
				delay(4000);
				clearscreen();
				flipscreen();
				delay(3000);
			}

			entername("PLEASE ENTER YOUR NAME@", 28, count + 1);

			u16 handle = openfile("high.scr");
			for (count = 0; count < 10; count++)
				for (count2 = 0; count2 < 10; count2++)
					writetofile(&highscore[count][count2], 1, handle);

			for (count = 0; count < 10; count++)
			{
				writetofile((char *)&highscores[count][0], 2, handle);
				writetofile((char *)&highscores[count][1], 2, handle);
			}
			closefile(handle);

			highscorelist();
			count = 100;
		}
	}
}

// lines 1798-1836: show the password for the furthest room reached
void checkpassword(void)
{
	char count2, whichword;

	whichword = -1;
	do
	{
		whichword++;
	} while ((password2room[whichword][0] != dstage || password2room[whichword][1] > currentroom ||
		(password2room[whichword + 1][1] <= currentroom && password2room[whichword + 1][0] <= dstage)) && whichword < 50);

	if ((currentroom > 1 || dstage > 1) && passwordflag[whichword] == 0)
	{
		clearscreen();
		flipscreen();
		setpallette(pallette, 0, 256);

		menutext("HERE IS A PASSWORD FOR@", 28, 60);
		menutext("ACCESS TO HIGHER LEVELS@", 22, 80);

		for (count2 = 0; count2 <= whichword; count2++) passwordflag[count2] = 1;
		char *buffer = WSTR("          @");
		for (count2 = 0; count2 < 10; count2++)
			buffer[count2] = password[whichword][count2];

		menutext(buffer, 100, 110);
		flipscreen();
		transferfromXMS(5500, voiceXMShandle, 8500, 1, soundbufferb);
		soundplay(4, 1, 0, 999, 1);
		for (count2 = 0; count2 < 40; count2++) { checktimer(); synctimer(); }
		waitforkey(0);
	}
}

// lines 1839-1935: type in a password (whatfor == 0) or a high-score name
// (whatfor = table position + 1)
void entername(char far *buffer, i16 bufferx, char whatfor)
{
	char count, count2;
	i16 letter;
	char *letterstring;
	i16 xpos;
	char linegraphic[448];

	clearscreen();
	flipscreen();
	setpallette(pallette, 0, 256);
	letterstring = WSTR("          @");
	for (count = 0; count < 10; count++) letterstring[count] = ' ';
	xpos = 0;
	keybstatus[28] = keybstatus[1] = 0;

	loadfile("graphics\\line.res", linegraphic, 448);
	sys_text_input(1);  // PORT: the shell can show a keyboard
	do
	{
		letter = 0;
		clearscreen();
		menutext(buffer, bufferx, 80);
		menutext(letterstring, 100, 100);
		setsprite(linegraphic, 49, 114, 200, 0);
		if (whatfor == 0) sys_level_select(letterstring, &xpos);  // PORT: Level select

		flipscreen();

		if (keybstatus[28] == 1) letter = 13;
		else if (keybstatus[1] == 1) letter = 27;
		else if (keybstatus[211] | keybstatus[14] == 1)
		{
			letter = 8;
			keybstatus[211] = keybstatus[14] = 0;
		}
		else if (keybstatus[57] == 1)
		{
			letter = 32;
			keybstatus[57] = 0;
		}
		else
			for (count = 0; count < 26; count++)
				if (keybstatus[asc2scan[count]] == 1)
				{
					letter = count + 'A';
					keybstatus[asc2scan[count]] = 0;
				}

		if (letter > 64 && letter < 91)
		{
			letterstring[xpos] = letter;
			if (++xpos == 10) xpos = 9;
		}
		if (letter == 8 && xpos > 0)
		{
			if (xpos == 9) letterstring[xpos] = ' ';
			letterstring[--xpos] = ' ';
		}
		if (letter == 32 && xpos < 9) xpos++;
	} while (letter != 13 && letter != 27);
	sys_text_input(0);  // PORT
	keybstatus[28] = keybstatus[1] = 0;
	if (letter == 27) letterstring = WSTR("INCOGNITO @");
	if (whatfor == 0)
	{
		char flagxx = 0;
		for (count = 0; count < 50; count++)
		{
			// only letters 1, 2, 4 and 5 of the password are compared
			if (password[count][0] == letterstring[0] && password[count][1] == letterstring[1] &&
				password[count][3] == letterstring[3] && password[count][4] == letterstring[4])
			{
				dstage = password2room[count][0];
				currentroom = password2room[count][1];

				helpscreen = 1;
				for (count2 = 0; count2 <= count; count2++) passwordflag[count2] = 1;
				startnewgame();
				flagxx = 1;
			}
		}

		if (flagxx == 0)
		{
			clearscreen();

			menutext("NOT A CORRECT PASSWORD@", 28, 80);

			flipscreen();
			for (count = 0; count < 5; count++) delay(6000);
		}
	}
	else
	{
		for (count = 0; count < 10; count++)
			highscore[whatfor - 1][count] = letterstring[count];

		highscores[whatfor - 1][0] = morescore;
		*(highscores[whatfor - 1] + 1) = score;
	}
}

// lines 1936-1955: load a 64000-byte background straight into screen 2
void loadbkg(char far *buffer)
{
	u16 handle;

	handle = openfile(buffer);

	// PORT: was a DOS read (INT 21h) of 64000 bytes straight into the page
	readfile((char *)MK_FP(screen2seg, 0), 0xFA00, handle);

	closefile(handle);
}

// lines 1956-1975: the same into screen 1
void loadscreen(char far *buffer)
{
	u16 handle;
	sys_playfield(0);  // PORT: Widescreen

	handle = openfile(buffer);

	// PORT: was a DOS read (INT 21h) of 64000 bytes straight into the page
	readfile((char *)MK_FP(screen1seg, 0), 0xFA00, handle);

	closefile(handle);
}

// lines 1976-1988: 8x8 font text, up to the '@' terminator
void smalltext(char far *buffer, i16 x, i16 y)
{
	char letter;
	i16 count;

	letter = buffer[0];
	count = 0;

	while (letter != '@' && letter > 31 && letter < 91)
	{
		setsprite(spritebuffer + (letter - 32) * 104 + 10000, x, y, 199, 0);
		x += 8;
		count++;
		letter = buffer[count];
	}
}

// lines 1989-2017: a 40x25 text page (story, credits) over the back.bkg screen
void dotextpage(char far *filename)
{
	char secondpallette[768];
	char letter;
	i16 count, x, y;

	setpallette(emptypallette, 0, 256);
	loadbkg("graphics\\back.bkg");
	loadfile("graphics\\back.pal", secondpallette, 768);
	secondpallette[0] = secondpallette[1] = secondpallette[2] = 0;
	copybackground();
	loadfile(filename, textpage, 1000);
	do ; while (globalflag1 == 0);
	letter = textpage[0];
	count = 0;

	for (y = 0; y < 25; y++)
		for (x = 0; x < 40; x++)
		{
			if (letter > 31 && letter < 91)
				if (endmusic != 0)
					setsprite(roomspritebuffer + (letter - 32) * 104, x * 8, y * 8, 199, 0);
				else
					setsprite(spritebuffer + (letter - 32) * 104 + 10000, x * 8, y * 8, 199, 0);

			count++;
			letter = textpage[count];
		}

	flipscreen();
	setpallette(secondpallette, 0, 256);
}
