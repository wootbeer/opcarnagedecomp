// XTERM1.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// The main module: the game's globals, the room and level flow, the main loop.

#include <stdlib.h>
#include <iostream.h>
#include <dos.h>
#include "CARNAGE.H"

const int maxsprites = 20;
const int noftiles = 7485;

char pallette[768] = {0};
char emptypallette[768] = {0};
char megabomb[768] = {0};
char far *font12 = 0;
unsigned int explooffset = 9888;
unsigned int explo32offset = 13928;
unsigned int lilspinneroffset = 26760;
unsigned int extraanimoffset = 27032;
unsigned int dooranimoffset = 34812;
unsigned int bloodexplooffset = 44092;
unsigned int flameoffset = 52316;
unsigned int flameroffset = 53940;
unsigned int plasmaoffset = 55240;
unsigned int eshot1offset = 55560;
unsigned int eshot2offset = 55832;
unsigned int eshot3offset = 55912;
unsigned int eshot4offset = 55992;
unsigned int beamoffset = 56012;
unsigned int bomboffset = 58092;
unsigned int flamerxoffset = 58252;
int palletteoffset = 5624;
unsigned int tilesXMShandle = 0;
unsigned int dataXMShandle = 0;
unsigned int sprite1XMShandle = 0;
unsigned int sound1XMShandle = 0;
unsigned int voiceXMShandle = 0;
unsigned int music1XMShandle = 0;
unsigned int sprite2XMShandle = 0;
unsigned int sound2XMShandle = 0;
unsigned int music2XMShandle = 0;
unsigned int player1XMShandle = 0;
unsigned int player2XMShandle = 0;
unsigned int motzXMShandle = 0;
unsigned int bigexploXMShandle = 0;
char emptysprite[404] = {20, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
char tile88[68] = {0};
char digits88[10][68] = {0};
char var88[7][68] = {0};
char powers[4][468] = {0};
char weapons[3][372] = {0};
char aufexplo[4][104] = {0};
int satelitedat[64] = {0};
int wall[40][4] = {0};
char nofwalls = 0;
int water[20][4] = {0};
char nofwater = 0;
int roomexits[4][8] = {0};
int entrance[6] = {0};
char whichdoor = 0;
char effect = 0;
int fxcounter = 0;
char blitz_red = 0;
char blitz_green = 0;
char blitz_blue = 0;
char dooreffectcounter = 0;
int dooreffectx[4] = {0};
int dooreffecty[4] = {0};
int dooreffectr[4] = {0};
char playerrunningdir = 0;
char playerrunningcounter = 0;
int entrancex = 0;
int entrancey = 0;
int entrancedir = 0;
char spritecounter = 0;
char controlmethod = 2;
char firing_sound = 0;
unsigned char rotation = 0;
int adddeltx[16] = {0, 12, 24, 29, 32, 29, 24, 12, 0, -12, -24, -29, -32, -29, -24, -12};
int adddelty[16] = {-32, -29, -24, -12, 0, 12, 24, 29, 32, 29, 24, 12, 0, -12, -24, -29};
char player_firing = 0;
char player_firing_reload = 0;
char player_dying = 0;
char playerfiringconfig = 1;
int ammo[10] = {0, 1584, 0, 0, 0, 0, 0, 0, 0, 0};
int damage[10] = {0, 1, 4, 1, 2, 1, 5, 1, 0, 0};
int ammousage[10] = {0, 0, 4, 1, 4, 1, 0, 0, 0, 0};
int reload[10] = {0, 5, 7, 2, 7, 1, 0, 0, 0, 0};
char weapon[10] = {0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
char ammocounter = 0;
char radius = 0;
unsigned int score = 0;
unsigned int scoremax = 0;
unsigned int morescore = 0;
int health = 10;
char lives = 3;
char continues = 3;
char bombs = 3;
char supermario = 0;
char mariorotation = 0;
int powerupcounter = 0;
char powerup = 0;
char powerupflag = 0;
char nextpowerup = 0;
char difficulty = 1;
char language = 1;
char episodeover = 0;
char endmusic = 0;
char far *spritebuffer = 0;
char far *roomspritebuffer = 0;
char nofs = 0;
char far *graphic[50] = {0};
char far *graphic2[50] = {0};
char far *playershotgraphic[20] = {0};
char far *playershotgraphic2[20] = {0};
unsigned int graphicsize[50] = {0};
int sd[50][50] = {0};
char nofpshot = 0;
int pshot[20][50] = {0};
int generated[4][50] = {0};
unsigned int gengraphic[4] = {0};
unsigned int gengraphicsize[4] = {0};
char roomfinnished = 0;
int startx = 16;
int starty = 94;
char dstagesound[9] = {0};
char demomode = 0;
int democounter = 0;
int motzpoints = 0;
char motzflag = 0;
int roomstartx = 0;
int roomstarty = 0;
int currentroom = 1;
int gameovercounter = 0;
char dstage = 0;
char extrapickupsound = 0;
char tilpal2[48] = {30, 30, 40, 30, 30, 50, 30, 30, 60, 35, 35, 63, 30, 30, 63, 35, 35, 63, 40, 40, 63, 0, 0, 0, 63, 0, 0, 57, 0, 0, 51, 0, 0, 46, 0, 0, 40, 0, 0, 35, 0, 0, 29, 0, 0, 24, 0, 0};
char gtypefilename[60][21] = {"a", "graphics\\bridge.res", "a", "graphics\\train.res", "graphics\\tunnela.res", "graphics\\wasp.res", "graphics\\hivea.res", "graphics\\extras.res", "graphics\\spblack.res", "graphics\\walker.res", "graphics\\chopper.res", "graphics\\cannon.res", "graphics\\tank.res", "graphics\\spgrey.res", "graphics\\spkupfer.res", "graphics\\sphopper.res", "graphics\\spschweb.res", "graphics\\pulse.res", "graphics\\hover.res", "graphics\\pulseb.res", "graphics\\zombie.res", "graphics\\spider1.res", "graphics\\spider2.res", "graphics\\tunnelb.res", "graphics\\tank2.res", "graphics\\bfloat1.res", "graphics\\bfloat2.res", "graphics\\bfloat3.res", "graphics\\bfloat4.res", "graphics\\bfloat5.res", "graphics\\wscan.res", "graphics\\pulsea2.res", "graphics\\mtunnela.res", "graphics\\mtunnelb.res", "graphics\\mdeckel.res", "graphics\\ober1.res", "graphics\\ober2.res", "graphics\\star.res", "graphics\\balls.res", "graphics\\zombie.res", "graphics\\bluestam.res", "graphics\\bluestar.res", "graphics\\bfloat6.res", "graphics\\gtunnela.res", "graphics\\gtunnelb.res", "graphics\\lilzug.res", "graphics\\zugcan.res", "graphics\\bigzug.res", "graphics\\atunnela.res", "graphics\\atunnelb.res", "graphics\\brain1.res", "graphics\\brain2.res", "graphics\\crab1.res", "graphics\\crab2.res", "graphics\\crabeye.res", "graphics\\zugcov1.res", "graphics\\zugcov2.res", "", "", ""};
unsigned int gtypesize[60] = {0, 516, 0, 4040, 3088, 22064, 2320, 1036, 800, 13160, 11228, 6304, 12336, 800, 1200, 740, 1312, 8224, 2296, 7056, 7872, 6240, 6240, 4624, 12336, 7760, 4112, 1952, 3616, 11680, 1952, 8224, 5136, 2064, 1032, 13264, 15292, 1036, 1000, 328, 13448, 520, 19972, 5136, 2064, 684, 1832, 25568, 4112, 1040, 9796, 8480, 260, 2808, 340, 1936, 4294, 0, 0, 0};
unsigned int manual_port = 65535;
unsigned int manual_dma = 65535;
unsigned int manual_irq = 65535;
char firstscreen = 1;
unsigned char waspcounter = 0;

// lines 232-350
int main(int argc, char *argv[])
{
	char globalerror;
	int count;

	setscreen(3);
	randomize();

	globalerror = setup();

	if (globalerror == 0)
	{
		optionscreen();
		setscreen(3);
	}
	else cout << "\n\n\nCarnage aborted!";

	if (globalerror != 2)
	{
		cout << "\nRestore Keyboard. ";
		installoldhandler();
	}
	cout << "Restore Timer.";
	stop_fastclock();
	if (tilesXMShandle != 0)
	{
		cout << "\nReleasing memory.";
		count = freeXMS(tilesXMShandle);

		count = freeXMS(sound1XMShandle);

		count = freeXMS(sound2XMShandle);

		count = freeXMS(sprite1XMShandle);

		count = freeXMS(sprite2XMShandle);

		count = freeXMS(motzXMShandle);


		count = freeXMS(bigexploXMShandle);


		if (musicavailable == 1)
			count = freeXMS(music1XMShandle);


		count = freeXMS(player1XMShandle);

		count = freeXMS(player2XMShandle);

		count = freeXMS(voiceXMShandle);
		if (count == 1) cout << "\nWARNING: Couldn't free some XMS:" << XMSerror;
	}
	soundshutdown();

	if (globalerror == 0) cout << "\n\n\nThank You for playing Operation Carnage.\n";

	delay(1000);
	return 0;
}

// lines 351-429
void levelstart(char message)
{
	int count, count2;
	char far *levelnametext;

	firing_sound = 0;
	if (demomode == 0)
	{
		if (message == 0)
		{
			fadeout(pallette);
			musicstop();
		}
		powerup = 0;
		powerupcounter = 0;
		setpallette(emptypallette, 0, 256);

		loaddataforoptions();

		if (currentroom == 1 && dstagesound[dstage] == 0)
		{
			dstagesound[dstage] = 1;
			clearscreen();
			flipscreen();

			setpallette(pallette, 0, 256);
			levelnametext = "SECTOR 1@";
			levelnametext[7] = dstage + '0';
			soundplay(2, 0, sound_wooshoffset, 1999, 1);
			zoomtext(levelnametext, 4);
			waitforsoundstop();
		}
		clearscreen();
		flipscreen();
		setpallette(pallette, 0, 256);
		soundplay(2, 0, sound_wooshoffset, 1999, 1);
		zoomtext("GET  READY@", 5);
		transferfromXMS(6500, voiceXMShandle, 0, 0, soundbufferb);
		soundplay(4, 1, 0, 999, 1);
		waitforsoundstop();
	}
	setpallette(emptypallette, 0, 256);
	clearscreen();
	flipscreen();

	loaddataforgame();

	initplayer(0, 0, 2);
	if (roomsetup(currentroom, -1, roomstarty, entrancex, entrancey, entrancedir) == 1)
	{
		cout << "ERROR IN ROOMSETUP";
		delay(5000);
	}

	if (roommusic[(dstage - 1) * 25 + currentroom] != 2 && demomode == 0)
	{
		for (count2 = 1; count2 < 10; count2++)
			for (count = 1; count < nofs; count++)
				if (sd[count][0] == count2)
					setsprite(graphic[count], sd[count][9], sd[count][10], 192, sd[count][41]);

		statusline();

		flipscreen();
		if (musicon == 1) musicstart(2);
		fadein(pallette);
	}
	copybackground();
}

// lines 430-661
void levelend(void)
{
	int count;

	if (lives <= 0) lives = 1;

	firing_sound = 0;
	musicstop();
	loadfile("sound\\carnage.dwd", soundbuffer + 12000, 7424);
	loadfile("sound\\bigboom.dwd", soundbuffer + 19424, 15680);
	soundplay(2, 0, 19424, 999, 1);
	fade2white(pallette);
	waitforsoundstop();
	soundplay(3, 0, 12000, 999, 1);
	fadeout(pallette);

	loadfile("sound\\rapid.dwd", soundbufferb + sound_rapidoffset, 644);
	loadfile("sound\\light2.dwd", soundbufferb + sound_lightoffset, 444);
	loadfile("sound\\flamerx.dwd", soundbufferb + sound_flamerxoffset, 1011);

	powerup = 0;
	powerupcounter = 0;

	loaddataforoptions();

	clearscreen();
	flipscreen();
	setpallette(pallette, 0, 256);

	soundplay(2, 0, sound_wooshoffset, 1999, 1);
	zoomtext("STAGE COMPLETE@", 7);
	transferfromXMS(5500, voiceXMShandle, 8500, 1, soundbufferb);
	waitforsoundstop();
	soundplay(4, 1, 0, 999, 1);
	waitforsoundstop();
	for (count = 1; count < 6; count++) delay(6000);

	if (dstage != 8)
	{
		char stupidtext[1000];
		char count2;
		char far *zwischentext;

		fadeout(pallette);
		loadfile("sound\\bigboom.dwd", soundbufferb, 15680);
		loadfile("sound\\zwischen.dwd", soundbuffer, 62272U);

		setpallette(emptypallette, 0, 256);
		loadbkg("graphics\\victor2.bkg");
		copybackground();
		flipscreen();
		for (count = 0; count < 768; count++) pallette[count] = 0;
		soundplay(2, 1, 0, 500, 1);
		fade2white(pallette);
		loadfile("graphics\\victor2.pal", pallette, 768);
		for (count = 0; count < 48; count++)
			pallette[count + 3] = tilpal2[count];
		fadefromwhite(pallette);
		soundplay(3, 0, 0, 999, 0);

		loadfile("graphics\\tilfont.res", spritebuffer + 10000, 6240);
		zwischentext = "text\\sector1.pag";
		zwischentext[11] = dstage + '0';
		loadfile(zwischentext, stupidtext, 1000);

		for (count = 0; count < 25; count++)
			for (count2 = 0; count2 < 40; count2++)
			{
				checktimer();
				if (joyavail == 1) joystickposition();
				setsprite(spritebuffer + (stupidtext[count * 40 + count2] - 32) * 104 + 10000, count2 * 8, count * 8, 200, 0);
				if (stupidtext[count * 40 + count2] != ' ' && keybstatus[57] != 1 && keybstatus[255] != 1 && keybstatus[1] != 1)
				{
					if (joyavail == 1) joystickposition();
					flipscreen();
					synctimer();
					checktimer();
					synctimer();
				}
				if (stupidtext[count * 40 + count2] == ' ' && keybstatus[57] != 1 && keybstatus[255] != 1 && keybstatus[1] != 1)
					delay(200);
			}

		for (count = 0; count < 100; count++)
			if (keybstatus[57] != 1 && keybstatus[255] != 1 && keybstatus[1] != 1)
			{
				if (joyavail == 1) joystickposition();
				checktimer();
				synctimer();
			}
	}

	fadeout(pallette);
	clearscreen();
	flipscreen();
	clearbkg();

	loaddataforoptions();
	setpallette(pallette, 0, 256);

	if (difficulty == 0 && dstage == 2)
	{
		clearscreen();

		menutext("THE EASY DIFFICULTY LEVEL@", 10, 50);
		menutext("IS NOT AVAILABLE FOR@", 40, 65);
		menutext("HIGHER STAGES@", 82, 80);
		menutext("ADJUSTING DIFFICULTY LEVEL@", 4, 105);
		menutext("TO NORMAL@", 106, 120);

		difficulty = 1;
		flipscreen();
		waitforkey(0);
	}
	endmusic = 0;
	if (dstage == 8)
	{
		endanim();
		delay(20000);
		loaddataforoptions();

		loadfile("graphics\\font8.res", roomspritebuffer, 6240);
		loadfile("sound\\endmus1.dwd", soundbuffer, 62368U);
		loadfile("sound\\endmus2.dwd", spritebuffer, 62112U);
		loadfile("sound\\endmus3.dwd", soundbufferb, 15424);
		endmusic = 1;
		soundplay(1, 0, 0, 999, 1);

		{
			char far *textname;

			textname = "text\\end1.pag";
			for (count = 1; count < 4; count++)
			{
				textname[8] = count + '0';
				dotextpage(textname);
				flipscreen();
				do ; while (keybstatus[57] == 1);
				do ; while (keybstatus[57] == 0);
			}

			fadeout(pallette);
			endmusic = 0;
			setpallette(emptypallette, 0, 256);

			episodeover = 1;
		}
	}

	setpallette(emptypallette, 0, 256);
	clearscreen();
	flipscreen();

	loaddataforgame();
	if (episodeover == 0)
	{
		dstage++;
		currentroom = 1;
		levelstart(1);
	}
}

// lines 663-722
char gameover(void)
{
	int count;
	char flag1;
	char far *continuetext;
	char far *countertext;
	char counter;

	firing_sound = 0;
	fadeout(pallette);
	musicstop();
	clearscreen();
	flipscreen();
	loaddataforoptions();
	setpallette(pallette, 0, 256);
	soundplay(1, 0, sound_wooshoffset, 999, 1);
	zoomtext("GAME  OVER@", 5);
	transferfromXMS(11500, voiceXMShandle, 39000, 1, soundbufferb);
	soundplay(4, 1, 0, 999, 1);
	waitforsoundstop();
	flag1 = 2;
	if (continues != 0)
	{
		continuetext = "CONTINUE 9@";
		countertext = "9@";
		keybstatus[21] = keybstatus[44] = keybstatus[49] = keybstatus[36] = 0;
		counter = 9;
		continuetext[9] = continues-- + '0';
		*countertext = counter-- + '0';
		do
		{
			clearscreen();
			menutext(continuetext, 100, 80);
			menutext("PRESS Y OR N@", 88, 95);
			menutext(countertext, 154, 110);
			flipscreen();
			*countertext = counter-- + '0';
			for (count = 0; count < 40; count++)
			{
				checktimer();
				synctimer();
				if (keybstatus[21] | keybstatus[44] | keybstatus[36] == 1)
					flag1 = 1;
				if (keybstatus[49] == 1)
					flag1 = 0;
			}
			soundplay(1, 0, sound_walkeroffset, 999, 1);
		} while (flag1 == 2 && counter >= 0);
		if (flag1 == 2) flag1 = 0;
	}
	else flag1 = 0;
	setpallette(emptypallette, 0, 256);
	clearscreen();
	flipscreen();
	return flag1;
}

// lines 723-873
int loaddata(void)
{
	unsigned int count, handle, count2, count3;

	cout << ".";
	loadfile("resource.des", resourcepointers, 4800);
	handle = openfile("graphics\\var88b.res");

	readfile(digits88[0], 680, handle);

	readfile(var88[0], 476, handle);
	closefile(handle);
	loadfile("sound\\bigexpl2.dwd", roomspritebuffer, 11520);
	transfertoXMS(11520, voiceXMShandle, 50500U, 1, roomspritebuffer);
	handle = openfile("graphics\\88tiles.res");

	for (count = 0; count < noftiles; count++)
	{
		readfile(tile88, 68, handle);
		count2 = 0;
		for (count3 = count; count3 > 960; )
		{
			count3 -= 960;
			count2++;
		}
		transfertoXMS(68, tilesXMShandle, count3 * 68, count2, tile88);
	}
	closefile(handle);
	cout << ".";
	loadfile("graphics\\aufexplo.res", aufexplo[0], 416);
	loadfile("graphics\\gleiter1.res", spritebuffer, 7232);
	loadfile("graphics\\gleiter2.res", spritebuffer + 7232, 2624);
	transfertoXMS(9888, player2XMShandle, 0, 0, spritebuffer);

	loadfile("graphics\\dredd1b.res", spritebuffer, 3376);
	loadfile("graphics\\dredd2b.res", spritebuffer + 3376, 2336);
	loadfile("graphics\\shadow.res", spritebuffer + 5712, 3376);
	transfertoXMS(9088, player1XMShandle, 0, 0, spritebuffer);
	cout << ".";
	loadfile("graphics\\explo20b.res", spritebuffer + explooffset, 4040);
	loadfile("graphics\\eshot1.res", spritebuffer + eshot1offset, 272);
	loadfile("graphics\\eshot2.res", spritebuffer + eshot2offset, 80);
	loadfile("graphics\\eshot3.res", spritebuffer + eshot3offset, 80);
	loadfile("graphics\\eshot4.res", spritebuffer + eshot4offset, 20);

	loadfile("graphics\\explo40c.res", spritebuffer + explo32offset, 12832);
	loadfile("graphics\\flamer.res", spritebuffer + flameroffset, 1300);
	loadfile("graphics\\plashot.res", spritebuffer + plasmaoffset, 320);
	loadfile("graphics\\spblacks.res", spritebuffer + lilspinneroffset, 272);
	loadfile("graphics\\extra3.res", spritebuffer + extraanimoffset, 7780);

	loadfile("graphics\\blood.res", spritebuffer + bloodexplooffset, 8224);
	loadfile("graphics\\flame.res", spritebuffer + flameoffset, 1624);
	loadfile("graphics\\beam.res", spritebuffer + beamoffset, 2080);
	loadfile("graphics\\bomb.res", spritebuffer + bomboffset, 160);
	loadfile("graphics\\flamerx.res", spritebuffer + flamerxoffset, 5140);
	transfertoXMS(65000U, sprite1XMShandle, 0, 0, spritebuffer);
	cout << ".";
	loadfile("sound\\explo3.dwd", soundbuffer + sound_explo1offset, 5936);
	loadfile("sound\\explo2.dwd", soundbuffer + sound_explo2offset, 6192);
	loadfile("sound\\bcgun1b.dwd", soundbuffer + sound_gun1offset, 952);
	loadfile("sound\\gun1b.dwd", soundbuffer + sound_gun2offset, 1088);
	loadfile("sound\\flam2a.dwd", soundbuffer + sound_flame1offset, 1984);
	loadfile("sound\\flam2b.dwd", soundbuffer + sound_flame2offset, 1887);
	loadfile("sound\\flam2c.dwd", soundbuffer + sound_flame3offset, 1728);
	loadfile("sound\\splitte2.dwd", soundbuffer + sound_splitteroffset, 4336);
	loadfile("sound\\plasma1a.dwd", soundbuffer + sound_plasma1offset, 1420);
	loadfile("sound\\plasma1b.dwd", soundbuffer + sound_plasma2offset, 2400);
	loadfile("sound\\eshot3.dwd", soundbuffer + sound_eshotoffset, 6848);
	loadfile("sound\\chopper2.dwd", soundbuffer + sound_chopperoffset, 2432);
	loadfile("sound\\scream3b.dwd", soundbuffer + sound_ouhoffset, 2046);
	loadfile("sound\\air3.dwd", soundbuffer + sound_dooroffset, 5440);
	loadfile("sound\\oberexp1.dwd", soundbuffer + sound_yehaoffset, 4560);
	loadfile("sound\\walker1c.dwd", soundbuffer + sound_walkeroffset, 3680);
	loadfile("sound\\eshot2b.dwd", soundbuffer + sound_eshot2offset, 2497);
	loadfile("sound\\fire.dwd", soundbuffer + sound_knisteroffset, 3648);
	loadfile("sound\\death1.dwd", soundbuffer + sound_screamaoffset, 2592);
	loadfile("sound\\death2.dwd", soundbuffer + sound_screamboffset, 2744);
	transfertoXMS(5936, voiceXMShandle, 0, 0, soundbuffer);
	transfertoXMS(65000U, sound1XMShandle, 0, 0, soundbuffer);

	cout << ".";

	if (musicavailable == 1)
	{
		char count7;

		handle = openfile("sound\\music.dat");
		count7 = 0;
		for (count = 0; count < 59; count++)
		{
			if (neededmusic[0][count7] == count + 1)
			{
				readfile(roomspritebuffer, 16000, handle);
				transfertoXMS(16000, music1XMShandle, sound_musicoffset[count7][0], sound_musicoffset[count7][1], roomspritebuffer);
				count7++;
			}
			else advancefilepointer(16000, handle);
		}
		closefile(handle);

		handle = openfile("sound\\music.dat");
		for (count = 0; count < 36; count++) advancefilepointer(16000, handle);

		for (count = 0; count < 3; count++)
		{
			readfile(roomspritebuffer, 16000, handle);
			transfertoXMS(16000, music1XMShandle, sound_musicoffset[count + 15][0], sound_musicoffset[count + 15][1], roomspritebuffer);
		}

		closefile(handle);
	}

	cout << ".";

	handle = openfile("sound\\voice.dat");
	readfile(soundbuffer, 65500U, handle);
	transfertoXMS(65500U, voiceXMShandle, 0, 0, soundbuffer);
	readfile(soundbuffer, 50500U, handle);
	transfertoXMS(50500U, voiceXMShandle, 0, 1, soundbuffer);
	closefile(handle);
	cout << ".";

	loadfile("graphics\\powers.res", powers[0], 1872);
	loadfile("graphics\\weapons.res", weapons[0], 1116);
	loadfile("graphics\\satelite.dat", (char far *)satelitedat, 128);

	cout << ".";

	handle = openfile("graphics\\bigboom.res");
	for (count = 0; count < 12; count++)
	{
		readfile(roomspritebuffer, 13000, handle);
		transfertoXMS(13000, bigexploXMShandle, sound_musicoffset[count][0], sound_musicoffset[count][1], roomspritebuffer);
	}
	closefile(handle);
	cout << ".";
	return 0;
}

// lines 874-891
void loaddataforgame(void)
{
	char far *filename;

	if (demomode == 0) soundstop();

	filename = "graphics\\game1.pal";
	filename[13] = brightnesslevel + '0';
	loadfile(filename, pallette, 768);

	transferfromXMS(65000U, sprite1XMShandle, 0, 0, spritebuffer);
	transferfromXMS(65000U, sound1XMShandle, 0, 0, soundbuffer);
	if (supermario == 1) transferfromXMS(9888, player2XMShandle, 0, 0, spritebuffer);

	loadfile("sound\\rapid.dwd", soundbufferb + sound_rapidoffset, 644);
	loadfile("sound\\light2.dwd", soundbufferb + sound_lightoffset, 444);
	loadfile("sound\\flamerx.dwd", soundbufferb + sound_flamerxoffset, 1011);
}

// lines 892-927
void loaddataforoptions(void)
{
	unsigned int handle;
	char far *filename;
	char count7, count;

	if (demomode == 0) soundstop();
	loadfile("graphics\\font12.res", spritebuffer, 5328);
	font12 = spritebuffer;
	loadfile("graphics\\arrows.res", spritebuffer + 5328, 296);
	filename = "graphics\\options1.pal";
	filename[16] = brightnesslevel + '0';
	loadfile(filename, pallette, 768);
	pallette[0] = pallette[1] = pallette[2] = 0;

	loadfile("graphics\\plasma.col", spritebuffer + palletteoffset, 4320);
	loadfile("graphics\\font8.res", spritebuffer + 10000, 6240);
	loadfile("sound\\intro.dwd", soundbuffer + sound_wooshoffset, 10512);
	if (musicavailable == 1)
	{
		count7 = 0;

		if (currentloadedsong != 0)
		{
			handle = openfile("sound\\music.dat");
			for (count = 0; count < 59; count++)
			{
				if (neededmusic[0][count7] == count + 1)
				{
					readfile(roomspritebuffer, 16000, handle);
					transfertoXMS(16000, music1XMShandle, sound_musicoffset[count7][0], sound_musicoffset[count7][1], roomspritebuffer);
					count7++;
				}
				else advancefilepointer(16000, handle);
			}
			closefile(handle);
		}
		currentloadedsong = 0;
	}
}

// lines 929-1309
int roomsetup(int room, int fadeoutflag, int newy, int doorx, int doory, int doorr)
{
	int gengtype[4];
	char far *filename;
	char count, count2;
	unsigned int bla2, bla3, size, offset;
	int count3;
	int gtype[50];
	int roomdat[960];
	unsigned int graphicmarker[70];
	unsigned int handle;

	firing_sound = 0;
	waspcounter = 0;

	spritecounter = 10;
	firstscreen = 1;
	if (musicavailable == 1 && roommusic[(dstage - 1) * 25 + 1] != currentloadedsong && demomode == 0)
	{
		char count7;

		currentloadedsong = roommusic[(dstage - 1) * 25 + 1];
		count7 = 0;

		handle = openfile("sound\\music.dat");
		for (count = 0; count < 59; count++)
		{
			if (neededmusic[currentloadedsong][count7] == count + 1 && count7 < 15)
			{
				readfile(roomspritebuffer, 16000, handle);
				transfertoXMS(16000, music1XMShandle, sound_musicoffset[count7][0], sound_musicoffset[count7][1], roomspritebuffer);
				count7++;
			}
			else advancefilepointer(16000, handle);
		}
		closefile(handle);
	}

	if (megabomb[0] != 0)
		for (bla2 = 0; bla2 < 768; bla2++) megabomb[bla2] = 0;

	nofs = 1;
	powerupflag = 0;

	for (count = 1; count < 50; count++)
		for (count2 = 0; count2 < 50; count2++)
			sd[count][count2] = 0;

	for (count = 0; count < 20; count++)
		for (count2 = 0; count2 < 30; count2++)
			pshot[count][count2] = 0;

	nofpshot = 0;
	roomfinnished = 0;

	clearbkg();

	if (dstage == 1 || dstage == 3)
	{
		whichdoor = 2;
		loadfile("graphics\\mdoors.res", spritebuffer + dooranimoffset, 9280);
	}
	else if (dstage == 2 || dstage == 4 || dstage == 6)
	{
		whichdoor = 1;
		loadfile("graphics\\doorb.res", spritebuffer + dooranimoffset, 4128);
	}
	else if (dstage == 8)
	{
		whichdoor = 2;
		loadfile("graphics\\gdoors.res", spritebuffer + dooranimoffset, 9280);
	}
	else if (dstage == 7 || dstage == 5)
	{
		whichdoor = 1;
		loadfile("graphics\\adoor.res", spritebuffer + dooranimoffset, 8256);
	}

	if (roommusic[(dstage - 1) * 25 + currentroom] == 2)
	{
		if (dstage == 1 || dstage == 4 || dstage == 8)
		{
			if (dstage == 1)
			{
				handle = openfile("graphics\\schweb2.res");
				size = 13264;
			}
			if (dstage == 8)
			{
				handle = openfile("graphics\\big2.res");
				size = 19972;
			}
			if (dstage == 4)
			{
				handle = openfile("graphics\\wespe2.res");
				size = 15292;
			}
			for (count = 0; count < 3; count++)
			{
				readfile(roomspritebuffer, size, handle);
				transfertoXMS(size, motzXMShandle, size * count, 0, roomspritebuffer);
			}
			closefile(handle);
		}
	}

	filename = "xroom\\roomxx.rom";
	if (dstage < 5) filename[0] = '1';
	else filename[0] = '2';

	filename[10] = dstage + '0';
	filename[11] = room + 'a' - 1;

	handle = openfile(filename);

	readfile((char far *)entrance, 12, handle);

	offset = 0;

	readfile((char far *)roomdat, 1920, handle);
	readfile(&nofwalls, 1, handle);
	readfile((char far *)wall, nofwalls * 8, handle);
	readfile(&nofwater, 1, handle);
	readfile((char far *)water, nofwater * 8, handle);
	readfile(&count, 1, handle);
	nofs += count;

	if (count != 0) readfile((char far *)sd[1], count * 100, handle);
	readfile((char far *)roomexits, 64, handle);

	if (count != 0)
	{
		readfile((char far *)(gtype + 1), count * 2, handle);

		{
			unsigned int input;

			for (count2 = 1; count2 <= count; count2++)
			{
				readfile((char far *)&input, 2, handle);
				graphic[count2] = 0;
				graphic[count2] += input;
			}

			readfile((char far *)(graphicsize + 1), count * 2, handle);

			readfile((char far *)generated, 400, handle);
			readfile((char far *)gengtype, 8, handle);
			readfile((char far *)gengraphic, 8, handle);
			readfile((char far *)gengraphicsize, 8, handle);

			closefile(handle);

			for (count = 0; count < 70; count++) graphicmarker[count] = 65000U;
			for (count = 1; count < nofs; count++)
			{
				if (graphicmarker[gtype[count]] == 65000U)
				{
					loadfile(gtypefilename[gtype[count]], roomspritebuffer + offset, gtypesize[gtype[count]]);
					graphicmarker[gtype[count]] = offset;
					offset += gtypesize[gtype[count]];
				}
			}
		}
	}

	for (count = 0; count < 4; count++)
	{
		if (graphicmarker[gengtype[count]] == 65000U && gengtype[count] != 0)
		{
			loadfile(gtypefilename[gengtype[count]], roomspritebuffer + offset, gtypesize[gengtype[count]]);
			graphicmarker[gengtype[count]] = offset;
			offset += gtypesize[gengtype[count]];
		}
	}

	if (room == 9 && dstage == 1)
		loadfile("graphics\\oflam.res", roomspritebuffer + 13264, 19628);

	if (room == 23 && dstage == 3)
		loadfile("graphics\\net28.res", roomspritebuffer + 2036, 28704);

	if (room == 6 && dstage == 7)
		loadfile("graphics\\crab3.res", roomspritebuffer + 3408, 2888);

	if (room == 15 && dstage == 6)
		loadfile("graphics\\oblau2.res", roomspritebuffer + 35000U, 5000);
	if (room == 9 && dstage == 5)
		loadfile("graphics\\obrain2.res", roomspritebuffer + 35000U, 1896);

	for (count = 1; count < nofs; count++)
	{
		graphic2[count] = roomspritebuffer + (unsigned int)graphic[count];
		graphic[count] = graphic2[count];
	}

	for (count = 0; count < 20; count++)
		bkgsprite(emptysprite, count * 16, 192, 200);

	for (count = 0; count < 24; count++)
		for (count2 = 0; count2 < 40; count2++)
		{
			count3 = roomdat[count * 40 + count2];
			bla2 = 0;
			for (bla3 = count3; bla3 > 960; )
			{
				bla3 -= 960;
				bla2++;
			}
			transferfromXMS(68, tilesXMShandle, bla3 * 68, bla2, tile88);
			bkgsprite(tile88, count2 * 8, count * 8, 200);
		}

	if (dstage == 6 && currentroom == 15)
		loadbkg("graphics\\oblau.bkg");

	if (dstage == 7 && currentroom == 6)
		loadbkg("graphics\\crab.bkg");

	asm push ds
	asm push si
	asm mov ax,screen2seg
	asm mov ds,ax
	asm mov ax,0xf000
	asm mov si,ax
	asm mov cx,0x500
clearhud:
	asm xor ax,ax
	asm mov [si],ax
	asm add si,2
	asm loop clearhud
	asm pop si
	asm pop ds

	sd[0][9] = entrance[3];
	sd[0][10] = entrance[4];
	sd[0][13] = sd[0][9] * 16;
	sd[0][14] = sd[0][10] * 16;

	roomstartx = sd[0][9];
	roomstarty = sd[0][10];
	currentroom = room;
	playerrunningdir = entrance[5];
	playerrunningcounter = 20;

	for (count = 0; count < 4; count++)
	{
		dooreffectx[count] = entrance[0];
		dooreffecty[count] = entrance[1];
		dooreffectr[count] = entrance[2];
	}

	dooreffectcounter = 0;
	roomfinnished = 0;

	effect = 0;
	fxcounter = 0;
	if (dstage == 4 && room == 15) { effect = 1; fxcounter = 0; }

	if (roommusic[(dstage - 1) * 25 + currentroom] == 2)
	{
		motzpoints = sd[1][43];
		motzflag = 0;
		if (fadeoutflag != -1) fadeout(pallette);
		setpallette(emptypallette, 0, 256);
		loadfile("sound\\motz.dwd", soundbufferb, 11616);
		musicstop();
		soundplay(4, 1, 0, 999, 1);
		copybackground();
		for (count2 = 1; count2 < 10; count2++)
			for (count = 1; count < nofs; count++)
				if (count2 == sd[count][0])
					setsprite(graphic[count], sd[count][9], sd[count][10], 192, sd[count][41]);

		statusline();
		flipscreen();
		fadein(pallette);
		setpallette(pallette, 0, 256);
		waitforsoundstop();
		if (musicon == 1) musicstart(2);
		loadfile("sound\\rapid.dwd", soundbufferb + sound_rapidoffset, 644);
		loadfile("sound\\light2.dwd", soundbufferb + sound_lightoffset, 444);
		loadfile("sound\\flamerx.dwd", soundbufferb + sound_flamerxoffset, 1011);
	}

	if (demomode == 1) setpallette(pallette, 0, 256);

	copybackground();

	if (difficulty == 3)
	{
		for (count = 1; count < nofs; count++)
			if (sd[count][1] > 8) sd[count][43] = sd[count][43] + sd[count][43] / 2;
		for (count = 0; count < 4; count++)
			if (generated[count][1] > 8) generated[count][43] = generated[count][43] + generated[count][43] / 2;
	}

	if (difficulty < 2)
	{
		do
		{
			if (sd[nofs - 1][37] == 1)
			{
				nofs--;
				for (count = 0; count < 50; count++)
					sd[nofs][count] = 0;
			}
		} while (sd[nofs - 1][37] == 1);
	}

	return 0;
}

// lines 1313-1386
void statusline(void)
{
	static char healthbarcount = 0, lifeanimcount = 0, bombanimcount = 0, counter = 0, flag = 0;
	unsigned int score2, digit;
	char count;

	if (score + 18 < scoremax) score += 18;
	else score = scoremax;

	if (score > 9999)
	{
		score -= 9999;
		scoremax -= 9999;
		morescore++;
	}
	score2 = score;
	for (count = 0; count < 4; count++)
	{
		digit = score2 - score2 / 10 * 10;
		score2 = score2 / 10;
		setsprite((char far *)digits88 + digit * 68, 304 - count * 8, 0, 200, 0);
	}
	score2 = morescore;
	for (count = 0; count < 4; count++)
	{
		digit = score2 - score2 / 10 * 10;
		score2 = score2 / 10;
		setsprite((char far *)digits88 + digit * 68, 272 - count * 8, 0, 200, 0);
	}

	score2 = ammo[playerfiringconfig] >> 4;
	for (count = 0; count < 2; count++)
	{
		digit = score2 - score2 / 10 * 10;
		score2 = score2 / 10;
		setsprite((char far *)digits88 + digit * 68, 60 - count * 8, 192, 200, 0);
	}
	setsprite((char far *)weapons + (playerfiringconfig - 1) * 372, 0, 192, 200, 0);



	setsprite(var88[0], 100, 192, 200, 0);
	if (health > 0)
		setsprite(var88[1], 110, 192, 200, 0);

	if (++healthbarcount == 8) healthbarcount = 0;
	for (count = 0; count < 10; count++)
		if (count < health) setsprite((char far *)var88 + ((healthbarcount >> 1) + 2) * 68, count * 8 + 118, 192, 200, 0);

	if (health > 0)
		setsprite(var88[6], health * 8 + 118, 192, 200, 0);



	setsprite(spritebuffer + extraanimoffset + (lifeanimcount >> 2) * 148 + 1148, 0, 0, 200, 0);
	if (++lifeanimcount == 20) lifeanimcount = 0;
	setsprite((char far *)digits88 + lives * 68, 14, 2, 200, 0);


	setsprite(spritebuffer + extraanimoffset + (bombanimcount >> 2) * 148 + 5952, 0, 14, 200, 0);
	if (++bombanimcount == 24) bombanimcount = 0;
	setsprite((char far *)digits88 + bombs * 68, 14, 16, 200, 0);




	if (counter++ == 5)
	{
		counter = 0;
		if (flag == 0) flag = 1;
		else flag = 0;
	}



	if (powerup != 0 && (flag == 1 || powerupcounter > 50))
		setsprite((char far *)powers + (powerup - 1) * 468, 262, 192, 200, 0);
}

// lines 1390-1782
char maingame(void)
{
	char count, count2;
	int count3;
	char exitmain;

	copybackground();

	exitmain = 0;
	while (exitmain == 0)
	{
		episodeover = 0;
		nextpowerup = 0;
		specialfx();
		if (episodeover == 0)
		{
			blitz_red = blitz_green = blitz_blue = 0;

			if (keybstatus[1] != 0 || (demomode & keybstatus[57]) == 1) exitmain = 2;
			if (demomode == 1)
				if (democounter-- <= 0) exitmain = 2;

			if (keybstatus[60] != 0)
			{
				keybstatus[60] = 0;
				if (soundon == 0) soundon = 1;
				else soundon = 0;
			}

			if (keybstatus[61] != 0)
			{
				keybstatus[61] = 0;
				if (musicon == 0) { musicon = 1; musicstart(2); }
				else { musicstop(); musicon = 0; }
			}

			if (keybstatus[62] != 0)
			{
				keybstatus[62] = 0;
				if (musicon == 0 && soundon == 0) { musicon = 1; soundon = 1; musicstart(2); }
				else { musicstop(); musicon = 0; soundon = 0; }
			}

			if (demomode == 0)
			{
				if (keybstatus[46] & keybstatus[2] == 1)
				{
					if (difficulty == 0) health = 10;
					else health = 6;
				}

				if (keybstatus[31] & keybstatus[50] == 1)
				{
					keybstatus[31] = 0;
					if (supermario == 0)
					{
						transferfromXMS(10000, voiceXMShandle, 0, 1, soundbufferb);
						if (effect == 0) soundplay(4, 1, 0, 999, 1);
						extrapickupsound = 1;
						initexplo32(sd[0][9] - 11, sd[0][10] - 11);
						supermario = 1;
						transferfromXMS(9888, player2XMShandle, 0, 0, spritebuffer);
						sd[0][2] = sd[0][3] = 30;
						sd[0][4] = sd[0][5] = 8;
						sd[0][6] = sd[0][7] = 16;
						sd[0][9] -= 6; sd[0][10] -= 6;
						health = 6;
						mariorotation = rotation;
					}
					else
					{
						initexplo32(sd[0][9] - 5, sd[0][10] - 5);
						sd[0][9] += 6;
						sd[0][10] += 6;
						if (difficulty < 2) health = 10;
						else health = 6;
						sd[0][2] = sd[0][3] = 24;
						sd[0][4] = 2;
						sd[0][5] = 2;
						sd[0][6] = 10;
						sd[0][7] = 10;
						transferfromXMS(9088, player1XMShandle, 0, 0, spritebuffer);
						supermario = 0;
					}
				}

				if (keybstatus[25] == 1)
				{
					keybstatus[25] = 0;
					firing_sound = 0;
					loadfile("graphics\\pausee.res", spritebuffer + extraanimoffset, 4228);
					setsprite(spritebuffer + extraanimoffset, 94, 78, 192, 0);
					flipscreen();
					do ; while (keybstatus[25] == 0 && keybstatus[1] == 0);
					keybstatus[25] = keybstatus[1] = 0;
					loadfile("graphics\\extra3.res", spritebuffer + extraanimoffset, 7780);
					copybackground();
				}

				if (keybstatus[59] == 1)
				{
					char page, flag1;
					char far *filename2;

					page = 1;
					flag1 = 0;
					filename2 = "graphics\\instr1e.bkg";
					do
					{
						filename2[14] = page + '0';
						filename2[15] = 'e';
						loadscreen(filename2);
						flipscreen();
						setpallette(pallette, 0, 256);
						flag1 = 0;
						do
						{
							if (keybstatus[1] == 1) flag1 = 3;
							if (keybstatus[208] | keybstatus[205] | keybstatus[80] | keybstatus[77] | keybstatus[209] | keybstatus[248] | keybstatus[250] == 1)
							{
								flag1 = 1;
								if (++page == 5) page = 1;
								for (count3 = 0; count3 < 256; count3++) keybstatus[count3] = 0;
							}
							if (keybstatus[200] | keybstatus[203] | keybstatus[72] | keybstatus[75] | keybstatus[201] | keybstatus[249] | keybstatus[251] == 1)
							{
								flag1 = 1;
								if (--page == 0) page = 4;
								for (count3 = 0; count3 < 256; count3++) keybstatus[count3] = 0;
							}
						} while (flag1 == 0);
					} while (flag1 != 3);
					copybackground();
					keybstatus[1] = 0;
				}
			}

			checktimer();

			spritecounter = 0;
			for (count2 = 1; count2 < 10; count2++)
				for (count = 0; count < nofs; count++)
				{
					if (sd[count][0] == count2)
					{
						if (sd[count][1] == 1 && player_dying != 2)
							playercontrol();
						if (sd[count][1] == 2) shotcontrol(count);
						if (sd[count][1] == 3) explocontrol(count);
						if (sd[count][1] == 4) splitterexplocontrol(count);
						if (sd[count][1] == 5) guidedcontrol(count);

						if (sd[count][1] == 7) objectcontrol(count);

						if (sd[count][1] == 9) traincontrol(count);
						if (sd[count][1] == 10) monstermakercontrol(count);
						if (sd[count][1] == 11) waspcontrol(count);
						if (sd[count][1] == 12) thingcontrol(count);
						if (sd[count][1] == 13) walkercontrol(count);
						if (sd[count][1] == 14) choppercontrol(count);
						if (sd[count][1] == 15) cannoncontrol(count);
						if (sd[count][1] == 16) tankcontrol(count);
						if (sd[count][1] == 17) thingcontrol(count);
						if (sd[count][1] == 18) thingcontrol(count);
						if (sd[count][1] == 19) hovertankcontrol(count);
						if (sd[count][1] == 20) pulsecannoncontrol(count);
						if (sd[count][1] == 21) oberschwebcontrol(count);
						if (sd[count][1] == 22) wallcannoncontrol(count);
						if (sd[count][1] == 23) starcontrol(count);
						if (sd[count][1] == 24) bluebosscontrol(count);
						if (sd[count][1] == 25) bigzugcontrol(count);
						if (sd[count][1] == 26) braincontrol(count);
						if (sd[count][1] == 27) crabcontrol(count);

						if (sd[count][1] != 7) spritecounter++;

						if (sd[count][39] > 0) sd[count][39]--;

						if (sd[count][1] != 1)
							setsprite(graphic[count], sd[count][9], sd[count][10], 192, sd[count][41]);
					}
				}

			if (brainsetter == 1 && currentroom == 9 && dstage == 5)
				setsprite(roomspritebuffer + 35000U, 146, 66, 192, 0);
			brainsetter = 0;

			if (effect == 4)
			{
				int effectx, effecty;

				effectx = 0;
				effecty = 0;
				if (dstage == 3) effectx = 10;
				else if (dstage == 6) { effectx = 80; effecty = 65; }
				else if (dstage == 7) effecty = 100;
				if ((fxcounter > 100) | (fxcounter < 75)) fxcounter = 75;
				transferfromXMS(13000, bigexploXMShandle, sound_musicoffset[(100 - fxcounter) / 2][0], sound_musicoffset[(100 - fxcounter) / 2][1], soundbufferb + 12000);
				setsprite(soundbufferb + 12000, effectx + sd[1][9] + (sd[1][2] - 114) / 2, effecty + sd[1][10] + (sd[1][3] - 114) / 2, 192, 0);
			}

			if (spritecounter == 1)
			{
				if (roomfinnished == 0)
				{
					soundplay(3, 0, sound_dooroffset, 800, 1);
					dooreffectcounter = 9;
					for (count = 0; count < 4; count++)
					{
						dooreffectx[count] = 320;
						if (roomexits[count][0] != 0 || roomexits[count][1] != 0)
						{
							dooreffectx[count] = roomexits[count][6];
							dooreffecty[count] = roomexits[count][7];
							dooreffectr[count] = roomexits[count][4];
						}
					}
				}
				roomfinnished = 1;
			}

			for (count = 0; count < nofpshot; count++)
			{
				playershotcontrol(count);
				setplayershot(count, pshot[count][9], pshot[count][10]);
			}

			if (powerup == 3) satelitecontrol();
			if (powerup == 4) killercontrol();

			wallcollision();

			pshotcollision();
			pshotwallcollision();

			if (demomode == 0) playercollision();

			statusline();

			if (firstscreen == 0) flipscreen();
			firstscreen = 0;

			asm mov al,0
			asm mov dx,0x3c8
			asm out dx,al
			asm inc dx
			asm mov al,blitz_red
			asm out dx,al
			asm mov al,blitz_green
			asm out dx,al
			asm mov al,blitz_blue
			asm out dx,al

			if (effect == 4 || (effect == 3 && fxcounter == 100)) copybackground();
			else
			{
				if (player_dying == 0)
					erasesprite(sd[0][9] - 12, sd[0][10] - 12, 42, 42, 192, 0);
				else
					erasesprite(sd[0][9] - radius, sd[0][10] - radius, radius * 2 + 40, radius * 2 + 40, 192, 0);

				for (count = 1; count < nofs; count++)
					erasesprite(sd[count][9], sd[count][10], sd[count][2], sd[count][3], 192, sd[count][41]);
				for (count = 0; count < nofpshot; count++)
					eraseplayershot(count, pshot[count][9], pshot[count][10]);

				erasesprite(0, 192, 250, 8, 200, 0);
				erasesprite(0, 0, 26, 24, 200, 0);
				erasesprite(250, 192, 70, 8, 200, 0);
				erasesprite(245, 0, 75, 8, 200, 0);
				if (powerup == 3) erasesatelite();
				if (powerup == 4) erasekiller();
			}

			for (count = 1; count < nofs; count++)
			{
				if (sd[count][8] == 1)
				{
					sd[count][8] = 0;
					removesprite(count--);
				}
			}

			for (count = 0; count < nofpshot; count++)
				if (pshot[count][8] == 1)
				{
					pshot[count][8] = 0;
					removepshot(count--);
				}

			synctimer();

			if (powerupcounter > 0)
				if (--powerupcounter == 0) powerup = 0;
			if (nextpowerup != 0) powerup = nextpowerup;

			if (extrapickupsound != 0)
				if (extrapickupsound++ > 4) extrapickupsound = 0;

			if (gameovercounter > 0)
				if (--gameovercounter == 0)
				{
					if (gameover() == 0) exitmain = 1;
					else
					{
						morescore = score = scoremax = 0;
						lives = 3;
						playerfiringconfig = 1;
						for (count = 0; count < 10; count++)
						{
							ammo[count] = 0;
							weapon[count] = 0;
						}
						ammo[1] = 1584;
						weapon[1] = 1;
						levelstart(0);
					}
				}

			if (exitmain == 2)
				if (demomode == 0)
				{
					loadfile("graphics\\aborte.res", spritebuffer + extraanimoffset, 4228);
					setsprite(spritebuffer + extraanimoffset, 94, 78, 200, 0);
					flipscreen();
					keybstatus[21] = keybstatus[36] = keybstatus[44] = keybstatus[49] = 0;
					exitmain = 3;
					do
					{
						if (keybstatus[21] | keybstatus[36] | keybstatus[44] == 1) exitmain = 2;
						else if (keybstatus[49] == 1) exitmain = 0;
					} while (exitmain == 3);
					loadfile("graphics\\extra3.res", spritebuffer + extraanimoffset, 7780);
					copybackground();
				}
		}
		else exitmain = 1;
	}

	for (count = 1; count < 9; count++) dstagesound[count] = 0;
	if (demomode == 0) soundstop();
	loadfile("sound\\rapid.dwd", soundbufferb + sound_rapidoffset, 644);
	loadfile("sound\\light2.dwd", soundbufferb + sound_lightoffset, 444);
	loadfile("sound\\flamerx.dwd", soundbufferb + sound_flamerxoffset, 1011);

	if (exitmain == 2) return 1;
	return 0;
}

// lines 1783-1910
void specialfx(void)
{
	static char count3 = 0;
	int count, count2, count4, ex, ux;

	if (dooreffectcounter != 0)
	{
		if (whichdoor == 1)
		{
			ex = 2064;
			ux = 516;
		}
		else
		{
			ex = 2320;
			ux = 580;
		}
		if (count3++ == 2)
		{
			count3 = 0;
			if (dooreffectcounter > 5)
			{
				dooreffectcounter++;
				for (count = 0; count < 4; count++)
				{
					bkgsprite(spritebuffer + dooranimoffset + dooreffectr[count] * ex + (dooreffectcounter - 10) * ux, dooreffectx[count], dooreffecty[count], 192);
					erasesprite(dooreffectx[count], dooreffecty[count], 32, 32, 192, 0);
					if (dooreffectcounter == 13)
					{
						for (count4 = 0; count4 < 4; count4++)
							if (dooreffectx[count4] != 0 || dooreffecty[count4] != 0)
								for (count2 = 0; count2 < nofwalls; count2++)
									if (wall[count2][0] == dooreffectx[count4] && wall[count2][1] == dooreffecty[count4])
										wall[count2][0] = wall[count2][1] = wall[count2][2] = wall[count2][3] = 0;
					}
				}
				if (dooreffectcounter == 13) dooreffectcounter = 0;
			}
			else
			{
				dooreffectcounter--;
				for (count = 0; count < 4; count++)
				{
					bkgsprite(spritebuffer + dooranimoffset + dooreffectr[count] * ex + dooreffectcounter * ux, dooreffectx[count], dooreffecty[count], 192);
					erasesprite(dooreffectx[count], dooreffecty[count], 32, 32, 192, 0);
				}
			}
		}
	}

	if (effect == 1)
	{
		char flagger;

		sd[1][10] = -100;
		sd[1][27] = -1600;
		flagger = 0;
		for (count = 0; count < nofs; count++)
			if (sd[count][1] == 11 || sd[count][1] == 10) flagger = 1;
		if (flagger == 0)
		{
			sd[1][9] = 112;
			sd[1][26] = 1792;
			effect = 0;
		}
	}

	if (effect == 2)
	{
		if (fxcounter == 0)
		{
			megabomb[0] = megabomb[1] = megabomb[2] = 0;
			for (count = 3; count < 768; count++)
				megabomb[count] = 63;
		}
		for (count = 0; count < 768; count++)
			if (megabomb[count] > pallette[count])
				megabomb[count] -= 2;
		setpallette(megabomb, 0, 255);
		if (fxcounter++ == 30)
		{
			effect = 0;
			fxcounter = 0;
			megabomb[0] = 0;
			setpallette(pallette, 0, 256);
		}
	}

	if (effect == 4)
	{
		if (fxcounter == 100)
		{
			if (sd[1][1] == 21 && motzflag != 3)
			{
				motzflag = 3;
				transferfromXMS(graphicsize[1], motzXMShandle, graphicsize[1] * 2, 0, graphic2[1]);
			}
			transferfromXMS(11520, voiceXMShandle, 50500, 1, soundbufferb);
			soundplay(4, 1, 0, 999, 1);
		}
		if (--fxcounter < 75) { effect = 3; fxcounter = 100; }
		if (dstage == 2)
			graphic[1] = graphic2[1] + graphicsize[1];
	}

	if (effect == 3)
	{
		if (fxcounter-- == 0)
		{
			effect = 0;
			levelend();
		}
		else if (random(3) == 1)
		{
			if (dstage == 3) initexplo32(sd[1][9] + random(100) - 50, sd[1][10] + random(80) - 50);
			else if (dstage == 6) initexplo32(random(180) + 50, random(40) + 16);
			else if (dstage == 7) initexplo32(random(80) + 100, random(40) + 40);
			else initexplo32(sd[1][9] + random(sd[1][2]) - 20, sd[1][10] + random(sd[1][3]) - 20);
			soundplay(3, 0, sound_explo2offset, 500, 1);
		}
	}
}

// No name or line numbers in the debug info: an unused helper that sits
// right after specialfx in the original.
static void unnamed_xterm1_372a(void)
{
	roomstartx = startx;
	roomstarty = starty;
}
