// MONSTER.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).

#include "compat.h"
#include "CARNAGE.H"

char brainsetter = 0;
i16 cannonshift[8][2] = {{14, 16}, {12, 15}, {11, 14}, {12, 12}, {14, 11}, {16, 12}, {16, 13}, {15, 15}};
i16 tankshift[4][2] = {{16, 18}, {11, 16}, {15, 12}, {17, 16}};
i16 crab[2][13][2] = {{{108, 72}, {106, 76}, {104, 79}, {102, 82}, {100, 85}, {98, 88}, {96, 91}, {94, 94}, {92, 98}, {91, 102}, {92, 106}, {93, 110}, {94, 113}}, {{202, 72}, {208, 76}, {210, 79}, {212, 82}, {214, 85}, {216, 88}, {218, 91}, {220, 94}, {222, 98}, {223, 102}, {222, 106}, {221, 110}, {220, 113}}};
i16 playergoffset[16] = {0, 148, 320, 468, 640, 788, 960, 1108, 1280, 1440, 1804, 1964, 2328, 2488, 2852, 3012};
i16 feetgoffset[8][4] = {{0, 68, 152, 220}, {304, 356, 444, 496}, {584, 652, 736, 804}, {888, 940, 1028, 1080}, {1168, 1236, 1320, 1388}, {1472, 1524, 1612, 1664}, {1752, 1820, 1904, 1972}, {2056, 2108, 2196, 2248}};
i16 playerpoffset[16][2] = {{6, 9}, {5, 7}, {3, 6}, {5, 5}, {7, 3}, {10, 5}, {9, 7}, {7, 10}, {4, 18}, {6, 14}, {8, 4}, {6, 6}, {3, 8}, {13, 6}, {18, 3}, {14, 13}};
i16 feetpoffset[8][4][2] = {{{4, 5}, {4, 6}, {4, 5}, {4, 6}}, {{3, 7}, {3, 8}, {6, 3}, {7, 4}}, {{4, 4}, {5, 4}, {4, 4}, {5, 4}}, {{6, 3}, {7, 3}, {2, 6}, {3, 7}}, {{4, 4}, {4, 5}, {4, 4}, {4, 5}}, {{2, 6}, {3, 7}, {7, 2}, {8, 3}}, {{5, 4}, {6, 4}, {5, 4}, {6, 4}}, {{7, 2}, {8, 3}, {3, 7}, {4, 8}}};
char whichrotation[8][8] = {{0, 1, 10, 11, 12, 13, 14, 7}, {0, 1, 2, 11, 12, 13, 14, 15}, {8, 1, 2, 3, 12, 13, 14, 15}, {8, 9, 2, 3, 4, 13, 14, 15}, {8, 9, 10, 3, 4, 5, 14, 15}, {8, 9, 10, 11, 4, 5, 6, 15}, {8, 9, 10, 11, 12, 5, 6, 7}, {0, 9, 10, 11, 12, 13, 6, 7}};
char playershotoffset[2][8][2] = {{{-4, -15}, {6, -13}, {10, -4}, {8, 6}, {-1, 10}, {-10, 8}, {-15, -1}, {-13, -11}}, {{6, 3}, {9, 3}, {10, 6}, {8, 8}, {6, 10}, {3, 9}, {2, 6}, {2, 2}}};
char firepoffset[8][2] = {{0, -6}, {1, -6}, {2, -7}, {0, -6}, {0, -4}, {0, -6}, {0, -6}, {0, -5}};
char walkerfeet[16] = {1, 0, 0, 1, 2, 2, 2, 1, 0, 0, 1, 2, 2, 2, 0, 0};
char shootrotation = 0;
char playerdx[8] = {0, 2, 2, 2, 0, -2, -2, -2};
char playerdy[8] = {-2, -2, 0, 2, 2, 2, 0, -2};
i16 beamdx[8] = {0, 12, 12, 12, 0, -12, -12, -12};
i16 beamdy[8] = {-12, -12, 0, 12, 12, 12, 0, -12};
u16 extrasound1[30] = {0, 0, 26000, 31500, 6500, 10500, 15000, 20500, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 36500, 41000, 51000, 58500, 0, 45500, 0, 0, 0, 0};
u16 extrasound2[30] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0};
char satcount = 0;
char satcount2 = 0;
char obermotzcounter = 100;

// lines 139-474
void playercontrol(void)
{
	static char wselectflag = 0, supermariospeed = 0;
	char count, playerspeed;
	i16 x1, x2, y1, y2, a1, a2, b1, b2;

	playerspeed = 2;

	if (player_dying == 0)
	{
		static char feetanim = 0, feetanimcounter = 0, bombflag = 0;
		char rotationbackup, ctrl, feetanim2;
		char buttonup, buttondown, buttonleft, buttonright, buttonfire, buttonfix, buttonshiftup, buttonbomb;

		rotationbackup = rotation;
		ctrl = 0;
		buttonup = 0;
		buttondown = 0;
		buttonleft = 0;
		buttonright = 0;
		buttonfire = 0;
		buttonfix = 0;
		buttonshiftup = 0;
		buttonbomb = 0;
		if (joyavail == 1) joystickposition();
		buttonup = keybstatus[200] | keybstatus[72] | keybstatus[249];
		buttondown = keybstatus[208] | keybstatus[80] | keybstatus[248];
		buttonleft = keybstatus[203] | keybstatus[75] | keybstatus[251];
		buttonright = keybstatus[205] | keybstatus[77] | keybstatus[250];
		buttonfire = keybstatus[29] | keybstatus[157] | keybstatus[255];
		if (controlmethod == 1)
		{
			buttonfire = buttonfire | keybstatus[56] | keybstatus[184] | keybstatus[254];
			buttonfix = buttonfire;
		}
		else buttonfix = keybstatus[56] | keybstatus[184] | keybstatus[253];
		buttonshiftup = keybstatus[42] | keybstatus[54] | keybstatus[254];
		if (controlmethod == 1) buttonshiftup = buttonshiftup | keybstatus[253];
		buttonbomb = keybstatus[57] | keybstatus[252];
		if (playerrunningcounter == 0)
		{
			if (demomode == 0)
			{
				if (buttonup == 1)
				{
					sd[0][10] -= playerspeed;
					if (checkplayerwall() == 1)
						sd[0][10] += playerspeed;
				}
				if (buttondown == 1)
				{
					sd[0][10] += playerspeed;
					if (checkplayerwall() == 1)
						sd[0][10] -= playerspeed;
				}
				if (buttonleft == 1)
				{
					sd[0][9] -= playerspeed;
					if (checkplayerwall() == 1)
						sd[0][9] += playerspeed;
				}
				if (buttonright == 1)
				{
					sd[0][9] += playerspeed;
					if (checkplayerwall() == 1)
						sd[0][9] -= playerspeed;
				}
				rotation = 8;
				if (buttonup == 1 && buttonright == 1) rotation = 1;
				else if (buttonright == 1 && buttondown == 1) rotation = 3;
				else if (buttonleft == 1 && buttondown == 1) rotation = 5;
				else if (buttonleft == 1 && buttonup == 1) rotation = 7;
				else if (buttonup == 1) rotation = 0;
				else if (buttonright == 1) rotation = 2;
				else if (buttondown == 1) rotation = 4;
				else if (buttonleft == 1) rotation = 6;
			}
			else rotation = 8;
		}
		else
		{
			rotation = shootrotation = playerrunningdir * 2;
			ctrl = 0;
			if (rotation == 0) sd[0][10] -= playerspeed;
			else if (rotation == 2) sd[0][9] += playerspeed;
			else if (rotation == 4) sd[0][10] += playerspeed;
			else if (rotation == 6) sd[0][9] -= playerspeed;
			if (--playerrunningcounter == 0)
			{
				dooreffectcounter = 4;
				soundplay_at(sd[0][9] + (sd[0][2] >> 1), 3, 0, sound_dooroffset, 800, 1);  // PORT: stereo
			}
		}

		if (rotation == 8)
		{
			rotation = rotationbackup;
			feetanim = 0;
			feetanimcounter = 0;
		}
		if (buttonfix == 0 && playerrunningcounter == 0)
		{
			if (controlmethod == 2 || buttonup | buttondown | buttonleft | buttonright == 1)
				shootrotation = rotation;
		}
		else rotation = shootrotation;
		if (buttonfire == 1 && playerrunningcounter == 0) ctrl = 1;
		if (sys_aim_dir() >= 0 && playerrunningcounter == 0 && demomode == 0)  // PORT: aim with the right stick or the mouse
		{
			shootrotation = ((sys_aim_dir() + 1) >> 1) & 7;
			if (sys_aim_fires()) { buttonfire = 1; ctrl = 1; }
		}

		if (supermario == 0)
		{
			char whichsprite;

			whichsprite = shootrotation + ((buttonfix | buttonfire) << 3);
			graphic[0] = graphic2[0] + playergoffset[whichsprite] + 5712;
			setsprite(graphic[0], sd[0][9] + 9 - playerpoffset[whichsprite][0], sd[0][10] + 9 - playerpoffset[whichsprite][1], 192, 0);

			if (++feetanimcounter == 2)
			{
				feetanimcounter = 0;
				if (++feetanim == 8) feetanim = 0;
			}

			if (feetanim != 0 && feetanim != 4)
			{
				if (feetanim == 1 || feetanim == 3) feetanim2 = 0;
				if (feetanim == 2) feetanim2 = 1;
				if (feetanim == 5 || feetanim == 7) feetanim2 = 2;
				if (feetanim == 6) feetanim2 = 3;
				setsprite(spritebuffer + feetgoffset[rotation][feetanim2] + 3376, sd[0][9] + 6 - feetpoffset[rotation][feetanim2][0], sd[0][10] + 6 - feetpoffset[rotation][feetanim2][1], 192, 0);
			}
			graphic[0] = graphic2[0] + playergoffset[whichsprite];
			setsprite(graphic[0], sd[0][9] + 6 - playerpoffset[whichsprite][0], sd[0][10] + 6 - playerpoffset[whichsprite][1], 192, 0);
		}
		else
		{
			if (supermariospeed++ == 2)
			{
				supermariospeed = 0;
				if (mariorotation != rotation)
				{
					if ((mariorotation - rotation <= 4 && mariorotation - rotation >= 0) || (mariorotation - rotation <= -5 && mariorotation - rotation >= -7)) mariorotation--;
					else mariorotation++;
					if (mariorotation < 0) mariorotation = 7;
					if (mariorotation > 7) mariorotation = 0;
				}
			}
			setsprite(spritebuffer + mariorotation * 904, sd[0][9], sd[0][10], 192, 0);
			setsprite(spritebuffer + shootrotation * 328 + 7232, sd[0][9] + 5, sd[0][10] + 5, 192, 0);
		}

		if (ctrl == 1 && demomode == 0)
		{
			if (ammo[playerfiringconfig] > 0)
			{
				if (player_firing_reload == 0)
				{
					player_firing_reload = reload[playerfiringconfig];
					if (sys_power(2) /* PORT: cheats */)
					{
						if (playerfiringconfig != 2)
							player_firing_reload = 2;
						else player_firing_reload = 1;
					}
					player_firing = 1;
					initplayershot(sd[0][9] + 7, sd[0][10] + 7);
					if (firing_sound != playerfiringconfig + 1)
					{
						if (playerfiringconfig == 1) soundplay(2, 0, sound_gun1offset, 250, 1);
						else if (playerfiringconfig == 2) soundplay(2, 0, sound_plasma1offset, 250, 1);
						else if (playerfiringconfig == 3) soundplay(2, 0, sound_flame1offset, 250, 1);
						firing_sound = playerfiringconfig + 1;
					}
				}
			}
		}
		else firing_sound = 0;
		if (player_firing_reload > 0) player_firing_reload--;
		if (buttonshiftup == 1 && demomode == 0)
		{
			if (wselectflag == 0)
			{
				blitz_red = 0;
				blitz_blue = 63;
				blitz_green = 0;
				{
					char direction;

					direction = 1;
					while ((weapon[playerfiringconfig += direction] == 0 || ammo[playerfiringconfig] == 0) && playerfiringconfig < 6 && playerfiringconfig > 0)
						;
					if (playerfiringconfig == 6) playerfiringconfig = 1;
					if (playerfiringconfig == 0)
					{
						for (playerfiringconfig = 6; weapon[playerfiringconfig] == 0 || ammo[playerfiringconfig] == 0; playerfiringconfig--)
							;
					}
				}
				wselectflag = 1;
			}
		}
		else wselectflag = 0;
		if (buttonbomb == 1 && demomode == 0)
		{
			if (bombflag == 0)
			{
				bombflag = 1;
				if (bombs > 0)
				{
					char count2;

					if (!sys_cheat(CHEAT_BOMBS)) bombs--;  // PORT: cheats
					sys_event(SYS_EV_BOMB, sd[0][9] + 5, sd[0][10] + 5, 0);  // PORT: effects
					soundplay_at(sd[0][9] + (sd[0][2] >> 1), 3, 0, sound_explo1offset, 500, 1);  // PORT: stereo
					for (count2 = 1; count2 < 18; count2++)
						initbombshot(sd[0][9] + 5, sd[0][10] + 5, random(60) - 30, random(60) - 30, random(30) + 20);
				}
			}
		}
		else bombflag = 0;
		sd[0][13] = sd[0][9] * 16;
		sd[0][14] = sd[0][10] * 16;
	}
	else
	{
		sd[0][11] = sd[0][12] = 0;
		radius = sd[0][15] + sd[0][16] * 3;
		if (player_dying != 2)
			incscale(graphic[0], sd[0][9] - radius, sd[0][10] - radius, radius * 2 + 40, radius * 2 + 40, 40, 40);
		if (++sd[0][15] == 3)
		{
			sd[0][15] = 0;
			if (++sd[0][16] != 7)
			{
				soundplay_at(sd[0][9] + (sd[0][2] >> 1), 3, 0, sound_explo1offset, 999, 1);  // PORT: stereo
				graphic[0] = graphic2[0] + sd[0][16] * graphicsize[0];
			}
			else
			{
				player_dying = 2;
				graphic[0] = emptysprite;
				playerrunningcounter = 20;
				if (--lives != 0)
				{
					transferfromXMS(5000, voiceXMShandle, 22500, 1, soundbufferb);
					soundplay(2, 1, 0, 999, 1);
					levelstart(0);
				}
				else
				{
					gameovercounter = 100;
					transferfromXMS(11500, voiceXMShandle, 27500, 1, soundbufferb);
					soundplay(2, 1, 0, 999, 1);
				}
			}
		}
	}

	for (count = 0; count < 4; count++)
	{
		x1 = roomexits[count][0];
		y1 = roomexits[count][1];
		x2 = roomexits[count][2];
		y2 = roomexits[count][3];
		a1 = sd[0][9] + sd[0][4];
		b1 = sd[0][10] + sd[0][5];
		a2 = sd[0][9] + sd[0][6];
		b2 = sd[0][10] + sd[0][7];
		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
		    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
		{
			currentroom = roomexits[count][5];
			playerrunningcounter = 20;
			roomsetup(currentroom, roomstartx, roomstarty, entrancex, entrancey, entrancedir);
			count = 4;
		}
	}
}

// lines 476-514
void initplayer(i16 x, i16 y, char z)
{

	obermotzcounter = 100;
	rotation = z;
	gameovercounter = 0;
	graphic[0] = spritebuffer;
	graphic2[0] = graphic[0];
	graphicsize[0] = 148;
	sd[0][0] = 3;
	sd[0][9] = x;
	sd[0][10] = y;
	sd[0][13] = x * 16;
	sd[0][14] = y * 16;
	sd[0][1] = 1;
	sd[0][11] = 0;
	sd[0][12] = 0;
	player_dying = 0;
	player_firing = 0;

	if (bombs < 3) bombs = 3;
	sd[0][2] = sd[0][3] = 24;
	if (supermario == 0)
	{
		sd[0][4] = 2;
		sd[0][5] = 2;
		sd[0][6] = 10;
		sd[0][7] = 10;
	}
	else
	{
		sd[0][4] = sd[0][5] = 5;
		sd[0][6] = sd[0][7] = 25;
	}
	sd[0][15] = sd[0][16] = 0;
	sd[0][45] = 16;
	sd[0][46] = 1;
	if (difficulty < 2) health = 10;
	else health = 6;
}

// lines 515-544
void playerdeath(void)
{
	sys_event(SYS_EV_DEATH, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), 0);  // PORT: effects
	obermotzcounter = 100;
	if (supermario == 0)
	{
		radius = 0;
		sd[0][0] = 8;
		graphic2[0] = graphic[0] = spritebuffer + explo32offset;
		graphicsize[0] = 1604;
		sd[0][2] = sd[0][3] = 40;
		sd[0][9] -= 10;
		sd[0][10] -= 10;
		player_dying = 1;
		sd[0][46] = 0;
		firing_sound = 0;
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

// lines 545-554
void subtractammo(void)
{
	if (sys_cheat(CHEAT_AMMO)) return;  // PORT: cheats
	if (playerfiringconfig == 2 && sys_power(2) /* PORT: cheats */) ammo[2]--;
	else ammo[playerfiringconfig] -= ammousage[playerfiringconfig];
	if (ammo[playerfiringconfig] < 1)
	{
		ammo[playerfiringconfig] = 0;
		for (playerfiringconfig = 1; playerfiringconfig < 6 && ammo[playerfiringconfig] == 0; playerfiringconfig++)
			;
		if (playerfiringconfig == 6) playerfiringconfig = 1;
	}
}

// lines 555-580
void initplayershot(i16 x, i16 y)
{
	char count, count2;
	i16 dx, dy;
	sys_event(SYS_EV_FIRE, x + playershotoffset[supermario][shootrotation][0],
		y + playershotoffset[supermario][shootrotation][1], shootrotation);  // PORT: effects, at the gun

	for (count = 0; count < 3; count++)
	{
		count2 = sys_shot_dir(shootrotation) + count - 1;  // PORT: was shootrotation * 2 (16-direction aim)
		if (count2 < 0) count2 = 15;
		if (count2 > 15) count2 = 0;  // PORT

		dx = adddeltx[count2] * 4;
		dy = adddelty[count2] * 4;
		if (sys_power(1) /* PORT: cheats */ || count == 1)
		{
			if (playerfiringconfig < 2)
				initpshot(x, y, dx, dy);
			else if (playerfiringconfig == 2)
			{
				if (sys_power(2) /* PORT: cheats */) initbeamshot(x, y);
				else
					initplasmashot(x, y, dx, dy);
			}
			else if (playerfiringconfig == 3)
			{
				if (sys_power(2) /* PORT: cheats */) initsuperflamethrower(x, y, dx, dy);
				else
					initflamethrower(x, y, dx, dy);
			}
		}
	}

	if (playerfiringconfig != 1) subtractammo();
}

// lines 581-609
void initpshot(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofpshot < 19)
	{
		pshot[nofpshot][1] = 1;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 2;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 0;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 1;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0];
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1];
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][11] = dx;
		pshot[nofpshot][12] = dy;
		pshot[nofpshot][45] = 2;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 610-634
void initflamethrower(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofpshot < 19)
	{

		playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + flameroffset;
		pshot[nofpshot][1] = 3;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 16;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 3;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 12;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0] - 7;
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1] - 7;
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][15] = 0;
		pshot[nofpshot][11] = dx + random(20) - 10;
		pshot[nofpshot][12] = dy + random(20) - 10;
		pshot[nofpshot][45] = 16;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 635-659
void initsuperflamethrower(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofpshot < 19)
	{

		playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + flamerxoffset;
		pshot[nofpshot][1] = 7;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 32;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 5;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 26;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0] - 15;
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1] - 15;
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][15] = 0;
		pshot[nofpshot][11] = (dx + random(20) - 10) * 2;
		pshot[nofpshot][12] = (dy + random(20) - 10) * 2;
		pshot[nofpshot][45] = 32;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 660-682
void initplasmashot(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofpshot < 19)
	{

		playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + plasmaoffset + shootrotation * 40;
		pshot[nofpshot][1] = 2;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 6;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 1;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 4;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0] - 2;
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1] - 2;
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][11] = dx;
		pshot[nofpshot][12] = dy;
		pshot[nofpshot][45] = 16;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 683-713
void initbeamshot(i16 x, i16 y)
{
	if (nofpshot < 19)
	{
		subtractammo();

		if (shootrotation < 4)
		{
			playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + beamoffset + shootrotation * 2 * 260;
		}
		else
		{
			playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + beamoffset + (shootrotation - 4) * 2 * 260;
		}
		pshot[nofpshot][1] = 5;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 16;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 5;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 10;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0] - 7;
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1] - 7;
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][11] = beamdx[shootrotation] * 16;
		pshot[nofpshot][12] = beamdy[shootrotation] * 16;
		pshot[nofpshot][45] = 16;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 715-739
void initbombshot(i16 x, i16 y, i16 dx, i16 dy, i16 timer)
{
	if (nofpshot < 19)
	{

		playershotgraphic[nofpshot] = playershotgraphic2[nofpshot] = spritebuffer + bomboffset;
		pshot[nofpshot][1] = 6;
		pshot[nofpshot][2] = pshot[nofpshot][3] = 6;
		pshot[nofpshot][5] = pshot[nofpshot][4] = 1;
		pshot[nofpshot][7] = pshot[nofpshot][6] = 4;
		pshot[nofpshot][8] = 0;
		pshot[nofpshot][9] = x + playershotoffset[supermario][shootrotation][0] - 2;
		pshot[nofpshot][10] = y + playershotoffset[supermario][shootrotation][1] - 2;
		pshot[nofpshot][13] = pshot[nofpshot][9] * 16;
		pshot[nofpshot][14] = pshot[nofpshot][10] * 16;
		pshot[nofpshot][11] = dx;
		pshot[nofpshot][12] = dy;
		pshot[nofpshot][20] = 0;
		pshot[nofpshot][21] = timer;
		pshot[nofpshot][45] = 16;
		pshot[nofpshot][46] = 1;
		pshot[nofpshot][43] = 1;
		++nofpshot;
	}
}

// lines 740-776
void initenemyshot(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofs < 30)
	{
		soundplay_at(x, 3, 0, sound_eshotoffset, 750, 1);  // PORT: stereo
		graphic2[nofs] = graphic[nofs] = spritebuffer + eshot4offset;
		graphicsize[nofs] = 20;
		sd[nofs][0] = 9;
		sd[nofs][1] = 2;
		sd[nofs][2] = sd[nofs][3] = 4;
		sd[nofs][5] = sd[nofs][4] = 0;
		sd[nofs][7] = sd[nofs][6] = 3;
		sd[nofs][8] = 0;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][11] = dx / 2;
		sd[nofs][12] = dy / 2;
		sd[nofs][15] = 1;
		sd[nofs][16] = sd[nofs][17] = sd[nofs][18] = sd[nofs][19] = 0;
		sd[nofs][45] = 4;
		sd[nofs][46] = 1;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 777-817
void initenemyshotflame(i16 x, i16 y)
{
	if (nofs < 30)
	{
		soundplay_at(x, 3, 0, sound_flame2offset, 750, 4);  // PORT: stereo
		graphic2[nofs] = graphic[nofs] = roomspritebuffer + 13264;
		graphicsize[nofs] = 2804;
		sd[nofs][0] = 9;
		sd[nofs][1] = 7;
		sd[nofs][2] = 40;
		sd[nofs][3] = 70;
		sd[nofs][5] = sd[nofs][4] = 5;
		sd[nofs][7] = 65;
		sd[nofs][6] = 34;
		sd[nofs][8] = 0;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 0;
		sd[nofs][13] = 0;
		sd[nofs][14] = 2;
		sd[nofs][15] = 0;
		sd[nofs][16] = 6;
		sd[nofs][17] = 0;
		sd[nofs][25] = 1;
		sd[nofs][45] = 4;
		sd[nofs][46] = 0;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 818-857
void initenemyshot1(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofs < 30)
	{
		soundplay_at(x, 3, 0, sound_eshot2offset, 750, 1);  // PORT: stereo
		graphic2[nofs] = graphic[nofs] = spritebuffer + eshot1offset;
		graphicsize[nofs] = 68;
		sd[nofs][0] = 9;
		sd[nofs][1] = 2;
		sd[nofs][2] = sd[nofs][3] = 8;
		sd[nofs][5] = sd[nofs][4] = 1;
		sd[nofs][7] = sd[nofs][6] = 6;
		sd[nofs][8] = 0;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][16] = 0;
		sd[nofs][17] = 3;
		sd[nofs][18] = 0;
		sd[nofs][19] = 2;
		sd[nofs][11] = dx / 2;
		sd[nofs][12] = dy / 2;
		sd[nofs][15] = 1;
		sd[nofs][45] = 4;
		sd[nofs][46] = 1;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 858-897
void initenemyshot2(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofs < 30)
	{
		soundplay_at(x, 3, 0, sound_eshotoffset, 750, 1);  // PORT: stereo
		graphic2[nofs] = graphic[nofs] = spritebuffer + eshot2offset;
		graphicsize[nofs] = 40;
		sd[nofs][0] = 9;
		sd[nofs][1] = 2;
		sd[nofs][2] = sd[nofs][3] = 6;
		sd[nofs][5] = sd[nofs][4] = 1;
		sd[nofs][7] = sd[nofs][6] = 4;
		sd[nofs][8] = 0;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][11] = dx / 2;
		sd[nofs][12] = dy / 2;
		sd[nofs][15] = 1;
		sd[nofs][16] = 0;
		sd[nofs][17] = 1;
		sd[nofs][18] = 0;
		sd[nofs][19] = 2;
		sd[nofs][45] = 4;
		sd[nofs][46] = 1;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 898-949
void initenemyshot3(i16 x, i16 y, i16 dx, i16 dy, i16 r)
{
	if (nofs < 30)
	{
		if (effect == 0) soundplay_at(x, 4, 1, sound_lightoffset, 750, 1);  // PORT: stereo
		if (r == 1)
			graphic[nofs] = graphic2[nofs] = spritebuffer + beamoffset + 520;
		else
		if (r == 2)
			graphic[nofs] = graphic2[nofs] = spritebuffer + beamoffset;
		else
		if (r == 3)
			graphic[nofs] = graphic2[nofs] = spritebuffer + beamoffset + 1560;
		else
		
			graphic[nofs] = graphic2[nofs] = spritebuffer + beamoffset + 1040;
		graphicsize[nofs] = 260;
		sd[nofs][0] = 9;
		sd[nofs][1] = 2;
		sd[nofs][2] = sd[nofs][3] = 16;
		sd[nofs][5] = sd[nofs][4] = 2;
		sd[nofs][7] = sd[nofs][6] = 13;
		sd[nofs][8] = 0;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][11] = dx;
		sd[nofs][12] = dy;
		sd[nofs][15] = 1;
		sd[nofs][16] = 0;
		sd[nofs][17] = 1;
		sd[nofs][18] = 0;
		sd[nofs][19] = 2;
		sd[nofs][45] = 16;
		sd[nofs][46] = 1;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 950-965
void initsharpshot(i16 startx, i16 starty, i16 speed)
{
	i16 total, dx, dy;

	if (difficulty == 0) speed = 1;
	if (difficulty == 2) speed++;
	if (difficulty == 3) speed = 4;
	if (nofs < 25)
	{

		dx = sd[0][13] + 6 - startx * 16;
		dy = sd[0][14] + 6 - starty * 16;
		total = (abs(dx) + abs(dy)) / (speed * 64);
		if (total != 0)
			initenemyshot(startx, starty, dx / total, dy / total);
	}
}

// lines 967-995
void initguided(i16 x, i16 y, i16 speed)
{
	if (difficulty == 2) speed++;
	if (difficulty == 3 && speed < 3) speed = 3;
	if (nofs < 25)
	{
		soundplay_at(x, 3, 0, sound_eshot2offset, 750, 1);  // PORT: stereo
		graphic2[nofs] = graphic[nofs] = spritebuffer + eshot3offset;
		graphicsize[nofs] = 20;
		sd[nofs][0] = 9;
		sd[nofs][1] = 5;
		sd[nofs][2] = sd[nofs][3] = 6;
		sd[nofs][4] = sd[nofs][5] = 0;
		sd[nofs][6] = sd[nofs][7] = 4;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][15] = speed;
		sd[nofs][17] = sd[nofs][19] = 3;
		sd[nofs][16] = sd[nofs][18] = 0;
		sd[nofs][48] = 1;
		sd[nofs][45] = 4;
		sd[nofs][46] = 1;
		sd[nofs][47] = 0;
		sd[nofs][48] = 1;
		sd[nofs][49] = 0;
		sd[nofs][43] = 1;
		++nofs;
	}
}

// lines 996-1012
void playershotcontrol(char num)
{

	if (pshot[num][1] == 1)
		pshotcontrol(num);
	else if (pshot[num][1] == 2)
		plasmashotcontrol(num);
	else if (pshot[num][1] == 3)
		flamethrowercontrol(num);
	else if (pshot[num][1] == 5)
		beamshotcontrol(num);
	else if (pshot[num][1] == 6)
		bombshotcontrol(num);
	else if (pshot[num][1] == 7)
		superflamethrowercontrol(num);
}

// lines 1013-1018
void setplayershot(char num, i16 x, i16 y)
{
	if (pshot[num][1] == 1)
		setpshot(x, y);
	else setsprite(playershotgraphic[num], pshot[num][9], pshot[num][10], 192, 0);
}

// lines 1019-1024
void eraseplayershot(char num, i16 x, i16 y)
{
	if (pshot[num][1] == 1)
		erasepshot(x, y);
	else erasesprite(pshot[num][9], pshot[num][10], pshot[num][2], pshot[num][3], 192, 0);
}

// lines 1025-1039
void pshotcontrol(char num)
{

	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];

	pshot[num][9] = pshot[num][13] / 16;
	pshot[num][10] = pshot[num][14] / 16;

	if (pshot[num][9] < 0 || pshot[num][9] > 320 || pshot[num][10] < 0 || pshot[num][10] > 192)
		pshot[num][8] = 1;
}

// lines 1040-1050
void flamethrowercontrol(char num)
{
	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];
	pshot[num][9] = pshot[num][13] >> 4;
	pshot[num][10] = pshot[num][14] >> 4;
	if (pshot[num][15] & 1) playershotgraphic[num] += 260;
	if (++pshot[num][15] == 9)
		pshot[num][8] = 1;
}

// lines 1051-1061
void superflamethrowercontrol(char num)
{
	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];
	pshot[num][9] = pshot[num][13] >> 4;
	pshot[num][10] = pshot[num][14] >> 4;
	if (pshot[num][15] & 1) playershotgraphic[num] += 1028;
	if (++pshot[num][15] == 9)
		pshot[num][8] = 1;
}

// lines 1062-1079
void triplecontrol(char num)
{

	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];

	pshot[num][9] = pshot[num][13] / 16;
	pshot[num][10] = pshot[num][14] / 16;
	if (playershotgraphic[num] == playershotgraphic2[num] + 60)
		playershotgraphic[num] = playershotgraphic2[num];
	else playershotgraphic[num] += 20;

	if (pshot[num][9] < 0 || pshot[num][9] > 320 || pshot[num][10] < 0 || pshot[num][10] > 192)
		pshot[num][8] = 1;
}

// lines 1080-1088
void plasmashotcontrol(char num)
{
	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];
	pshot[num][9] = pshot[num][13] >> 4;
	pshot[num][10] = pshot[num][14] >> 4;
	if (pshot[num][9] < 0 || pshot[num][9] > 320 || pshot[num][10] < 0 || pshot[num][10] > 192)
		pshot[num][8] = 1;
}

// lines 1089-1100
void beamshotcontrol(char num)
{
	pshot[num][13] += pshot[num][11];
	pshot[num][14] += pshot[num][12];
	pshot[num][9] = pshot[num][13] >> 4;
	pshot[num][10] = pshot[num][14] >> 4;

	if (random(10) < 5) playershotgraphic[num] = playershotgraphic2[num] + 260;
	else playershotgraphic[num] = playershotgraphic2[num];
	if (pshot[num][9] < 0 || pshot[num][9] > 320 || pshot[num][10] < 0 || pshot[num][10] > 192)
		pshot[num][8] = 1;
}

// lines 1101-1128
void bombshotcontrol(char num)
{
	if (playershotgraphic2[num] == spritebuffer + bomboffset)
	{
		playershotgraphic[num] += 40;
		if (playershotgraphic[num] == playershotgraphic2[num] + 160)
			playershotgraphic[num] = playershotgraphic2[num];
		pshot[num][13] += pshot[num][11];
		pshot[num][14] += pshot[num][12];
		pshot[num][9] = pshot[num][13] >> 4;
		pshot[num][10] = pshot[num][14] >> 4;
		if (pshot[num][9] < 0 || pshot[num][9] > 320 || pshot[num][10] < 0 || pshot[num][10] > 192)
			pshot[num][8] = 1;

		if (pshot[num][20]++ == pshot[num][21])
		{
			sys_event(SYS_EV_EXPLODE, pshot[num][9] + 3, pshot[num][10] + 3, 32 | 512);  // PORT: effects
			soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo

			playershotgraphic2[num] = playershotgraphic[num] = spritebuffer + explo32offset;
			pshot[num][2] = pshot[num][3] = 40;
			pshot[num][4] = pshot[num][5] = 0;
			pshot[num][6] = pshot[num][7] = 39;
			pshot[num][9] -= 17;
			pshot[num][10] -= 17;
		}
	}
	else
	{
		playershotgraphic[num] += 1604;
		if (playershotgraphic[num] == playershotgraphic2[num] + 11228) pshot[num][8] = 1;
	}
}

// lines 1129-1158
void shotcontrol(char num)
{

	sd[num][13] += sd[num][11];
	sd[num][14] += sd[num][12];

	sd[num][9] = sd[num][13] / 16;
	sd[num][10] = sd[num][14] / 16;

	if (sd[num][18]++ == sd[num][19])
	{
		sd[num][18] = 0;
		if (sd[num][16]++ == sd[num][17])
		{
			if (graphicsize[num] == 260 && sd[num][19] == 1)
				sd[num][8] = 1;
			else
			{
				sd[num][16] = 0;
				graphic[num] = graphic2[num];
			}
		}
		else
		{
			graphic[num] += graphicsize[num];
		}
	}
	boundscheck(num);
}

// lines 1160-1196
void explocontrol(char num)
{
	char count4;

	if (++sd[num][11] == sd[num][12])
	{
		if (graphic[num] == spritebuffer + bloodexplooffset && sd[num][39] == 0)
		{
			count4 = random(4) + 4;
			bkgsprite(graphic[num] + count4 * 1028, sd[num][9], sd[num][10], 192);
		}
		sd[num][11] = 0;
		if (sd[num][13]++ == sd[num][14])
		{
			if (sd[num][22] == 1)
			{
				graphic[num] = graphic2[num];
				sd[num][13] = 0;
				if (sd[num][23]++ == 3)
				{
					graphic2[num] = graphic[num] = graphic2[num] + 1176;
					graphicsize[num] = 112;
					sd[num][22] = 0;
					sd[num][10] += 5;
					sd[num][14] = 3;
				}
			}
			else
			{
				sd[num][8] = 1;
			}
		}
		else
		{
			graphic[num] += graphicsize[num];
		}
	}
}

// lines 1197-1208
void splitterexplocontrol(char num)
{

	if (++sd[num][11] == sd[num][12])
	{
		if (sd[num][41]++ == 10)
		{
			sd[num][8] = 1;
		}
		sd[num][11] = 0;
	}
}

// lines 1209-1244
void guidedcontrol(char num)
{
	if (player_dying != 2)
	{
		if (sd[num][9] - 6 < sd[0][9]) sd[num][11] += sd[num][15] * 2;
		if (sd[num][9] - 6 > sd[0][9]) sd[num][11] -= sd[num][15] * 2;
		if (sd[num][10] - 6 < sd[0][10]) sd[num][12] += sd[num][15] * 2;
		if (sd[num][10] - 6 > sd[0][10]) sd[num][12] -= sd[num][15] * 2;

		if (sd[num][11] > sd[num][15] * 20) sd[num][11] = sd[num][15] * 20;
		if (sd[num][12] > sd[num][15] * 20) sd[num][12] = sd[num][15] * 20;
		if (sd[num][11] < sd[num][15] * -20) sd[num][11] = -sd[num][15] * 20;
		if (sd[num][12] < sd[num][15] * -20) sd[num][12] = -sd[num][15] * 20;

		sd[num][13] += sd[num][11];
		sd[num][14] += sd[num][12];
		sd[num][9] = sd[num][13] / 16;
		sd[num][10] = sd[num][14] / 16;

		if (sd[num][18]++ == sd[num][19])
		{
			sd[num][18] = 0;
			if (sd[num][16]++ == sd[num][17])
			{
				sd[num][16] = 0;
				graphic[num] = graphic2[num];
			}
			else
			{
				graphic[num] += graphicsize[num];
			}
		}
	}
	else
	{
		blowup4(num);
	}
}

// lines 1245-1287
void objectcontrol(char num)
{
	sd[num][9] += sd[num][11];
	sd[num][10] += sd[num][12];
	if (sd[num][11] != 0 || sd[num][12] != 0) ;
	if (sd[num][14] != 0)
		if (sd[num][13]++ == sd[num][14])
		{
			sd[num][13] = 0;
			if (sd[num][25] == 0)
			{
				if (++sd[num][15] > sd[num][16]) sd[num][15] = sd[num][17];
			}
			else
			{
				if (++sd[num][15] > sd[num][16]) { sd[num][15]--; sd[num][8] = 1; }
			}
			graphic[num] = graphic2[num] + sd[num][15] * graphicsize[num];
		}

	if (sd[num][48] == 2 && difficulty > 0)
	{
		if (difficulty == 1)
		{
			if (sd[num][20]++ > 750)
			{
				if ((sd[num][20] & 8) == 0) graphic[num] = emptysprite;
				else graphic[num] = graphic2[num];
				if (sd[num][20] > 800) sd[num][8] = 1;
			}
		}
		else
		{
			if (sd[num][20]++ > 250)
			{
				if ((sd[num][20] & 8) == 0) graphic[num] = emptysprite;
				else graphic[num] = graphic2[num];
				if (sd[num][20] > 300) sd[num][8] = 1;
			}
		}
	}

	if (sd[num][48] == 2)
		if (monsterwallcheck(num) == 1) blowup(num, 0);
}

// lines 1288-1343
void traincontrol(char num)
{
	char locflag;

	locflag = 0;

	if (sd[num][25] == 1)
		if (sd[num][27]++ == sd[num][26])
		{
			sd[num][27] = 0;
			locflag = 1;

			if (sd[num][26]++ == 10) sd[num][11] = sd[num][12] = 0;
		}

	if (sd[num][25] == 0 || locflag == 1)
	{
		sd[num][10] += sd[num][12];
		sd[num][9] += sd[num][11];
		locflag = 0;
	}
	if (sd[num][28] == 1)
	{
		if (++sd[num][18] == sd[num][17])
		{
			sd[num][18] = 0;

			if (sd[num][10] > sd[num][29] && sd[num][10] < sd[num][30] &&
			    sd[num][9] > sd[num][31] && sd[num][9] < sd[num][32])
				if (sd[num][19] == 1)
					initsharpshot(sd[num][9] + sd[num][21], sd[num][10] + sd[num][22], sd[num][20]);
				else initguided(sd[num][9] + sd[num][21], sd[num][10] + sd[num][22], sd[num][20]);
		}
	}

	if (sd[num][13] == 1)
	{
		if (sd[num][43] < sd[num][16])
		{
			if (sd[num][28] != 2)
			{
				scoremax += sd[num][44] >> 1;

				graphic[num] = graphic2[num] + graphicsize[num];
				sd[num][28] = 2;
				initexplo32(sd[num][9] + sd[num][14], sd[num][10] + sd[num][15]);
				soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
			}
		}
	}

	if ((sd[num][10] > 220 && sd[num][12] > 0) || (sd[num][10] < -80 && sd[num][12] < 0) ||
	    (sd[num][9] < -80 && sd[num][11] < 0) || (sd[num][9] > 340 && sd[num][11] > 0)) sd[num][8] = 1;

	if (sd[num][23] != 0)
		if (--sd[num][23] == 0) { sd[num][25] = 1; sd[num][26] = 1; }
}

// lines 1344-1375
void monstermakercontrol(char num)
{
	if (sd[num][15] == 1)
	{
		if (++sd[num][11] == sd[num][12])
		{
			sd[num][11] = 0;

			if (nofs < 19)
			{
				maketbg(sd[num][17], sd[num][18], sd[num][19], sd[num][20]);

				if (sd[num][21] != 0)
					maketbg(sd[num][21], sd[num][22], sd[num][23], sd[num][24]);

				if (++sd[num][16] == sd[num][13])
				{
					sd[num][16] = 0;
					sd[num][15] = 0;

					if (sd[num][49] == 0) sd[num][8] = 1;
				}
			}
		}
	}
	else
	{
		if (++sd[num][11] == sd[num][14])
		{
			sd[num][11] = 0;
			sd[num][15] = 1;
		}
	}
}

// lines 1376-1402
void maketbg(i16 num, i16 x, i16 y, i16 g)
{
	char count;

	sys_event(SYS_EV_SPAWN, x + (generated[num - 1][2] >> 1), y + (generated[num - 1][3] >> 1), 0);  // PORT: effects
	graphic[nofs] = graphic2[nofs] = roomspritebuffer + gengraphic[num - 1];
	graphicsize[nofs] = gengraphicsize[num - 1];
	graphic[nofs] += g * graphicsize[nofs];
	for (count = 0; count < 50; count++)
		sd[nofs][count] = generated[num - 1][count];

	sd[nofs][9] = x;
	sd[nofs][10] = y;

	if (sd[nofs][1] == 11)
	{
		sd[nofs][32] = sd[nofs][9] * 16;
		sd[nofs][33] = sd[nofs][10] * 16;
	}

	if (sd[nofs][1] == 12 || sd[nofs][1] == 17 || sd[nofs][1] == 18)
	{
		sd[nofs][13] = sd[nofs][9] * 16;
		sd[nofs][14] = sd[nofs][10] * 16;
	}

	if (sd[nofs][1] == 15)
	{
		sd[nofs][20] = sd[nofs][9];
		sd[nofs][21] = sd[nofs][10];
	}
	nofs++;
}

// lines 1403-1556
void waspcontrol(char num)
{
	char rotation;

	if (sd[num][17] < 2)
	{
		if (sd[num][12] == 0)
		{
			sd[num][12] = 1;
			graphic[num] += graphicsize[num];
		}
		else if (sd[num][12] == 1)
		{
			sd[num][12] = 0;
			graphic[num] -= graphicsize[num];
		}
	}

	sd[num][32] += sd[num][13];
	sd[num][33] += sd[num][14];
	sd[num][9] = sd[num][32] >> 4;
	sd[num][10] = sd[num][33] >> 4;

	if (sd[num][17] == 0)
	{
		if (sd[num][9] < sd[num][25])
		{
			if (sd[num][13] < 0) sd[num][15]++;
			sd[num][13] += sd[num][27] * 2;
		}
		if (sd[num][10] < sd[num][26])
		{
			if (sd[num][14] < 0) sd[num][15]++;
			sd[num][14] += sd[num][27] * 2;
		}
		if (sd[num][9] > sd[num][25])
		{
			if (sd[num][13] > 0) sd[num][15]++;
			sd[num][13] -= sd[num][27] * 2;
		}
		if (sd[num][10] > sd[num][26])
		{
			if (sd[num][14] > 0) sd[num][15]++;
			sd[num][14] -= sd[num][27] * 2;
		}

		if (sd[num][13] > sd[num][27] * 20) sd[num][13] = sd[num][27] * 20;
		if (sd[num][14] > sd[num][27] * 20) sd[num][14] = sd[num][27] * 20;
		if (sd[num][13] < sd[num][27] * -20) sd[num][13] = -sd[num][27] * 20;
		if (sd[num][14] < sd[num][27] * -20) sd[num][14] = -sd[num][27] * 20;

		if ((sd[num][15] & 4) == 4)
		{
			sd[num][23] = 0;
			sd[num][15] = 0;
			sd[num][17] = 1;
			sd[num][25] = sd[num][9];
			sd[num][26] = sd[num][10];
		}
	}
	else if (sd[num][17] == 1)
	{
		if (sd[num][24]++ == 2)
		{
			sd[num][24] = 0;
			rotation = getrotation8(num, sd[0][9], sd[0][10]);
			rotation -= sd[num][11];
			if (rotation > 4 || rotation < -4) rotation = -rotation;
			if (rotation < 0)
			{
				sd[num][11]--;
				graphic[num] -= graphicsize[num] * 2;
			}
			else if (rotation > 0)
			{
				sd[num][11]++;
				graphic[num] += graphicsize[num] * 2;
			}

			if (sd[num][11] == 8)
			{
				sd[num][11] = 0;
				graphic[num] -= graphicsize[num] * 16;
			}
			if (sd[num][11] == -1)
			{
				sd[num][11] = 7;
				graphic[num] += graphicsize[num] * 16;
			}
		}

		if (sd[num][9] < sd[num][25]) sd[num][13] += 4;
		if (sd[num][10] < sd[num][26]) sd[num][14] += 4;
		if (sd[num][9] > sd[num][25]) sd[num][13] -= 4;
		if (sd[num][10] > sd[num][26]) sd[num][14] -= 4;

		if (sd[num][13] > sd[num][27] * 20) sd[num][13] = sd[num][27] * 20;
		if (sd[num][14] > sd[num][27] * 20) sd[num][14] = sd[num][27] * 20;
		if (sd[num][13] < sd[num][27] * -20) sd[num][13] = -sd[num][27] * 20;
		if (sd[num][14] < sd[num][27] * -20) sd[num][14] = -sd[num][27] * 20;

		if (sd[num][19]++ == sd[num][20])
		{
			sd[num][19] = 0;
			initsharpshot(sd[num][9] + 12, sd[num][10] + 12, sd[num][22]);
		}

		if (++sd[num][15] == sd[num][16])
		{
			sd[num][15] = 0;
			sd[num][25] = sd[num][28] + random(sd[num][30] - sd[num][28]);
			sd[num][26] = sd[num][29] + random(sd[num][31] - sd[num][29]);
			if ((sd[num][11] & 1) == 0 && random(8) == 1 && sd[num][34] != 1)
			{
				sd[num][17] = 2;
				graphic[num] = graphic2[num] + graphicsize[num] * 16 + (sd[num][11] >> 1) * 3 * graphicsize[num] + graphicsize[num] * 2;
				sd[num][24] = 0;
			}
			else
			{
				sd[num][17] = 0;
			}
		}
	}
	else if (sd[num][17] == 2)
	{
		if (sd[num][24]++ == 2)
		{
			sd[num][24] = 0;
			sd[num][13] = 0;
			sd[num][14] = 0;
			if (sd[num][15]++ == 2)
			{
				sd[num][0] = 2;
				sd[num][17] = 3;
				sd[num][15] = 0;
			}
			else
				graphic[num] -= graphicsize[num];
		}
	}
	else if (sd[num][17] == 3)
	{
		if (++sd[num][15] == 20)
		{
			sd[num][15] = 0;
			sd[num][17] = 4;
		}
	}
	else if (sd[num][17] == 4)
	{
		if (sd[num][24]++ == 2)
		{
			sd[num][24] = 0;
			sd[num][13] = 0;
			sd[num][14] = 0;
			if (sd[num][15]++ == 2)
			{
				if (random(3) == 1 || sd[num][23] == 1)
				{
					sd[num][17] = 0;
					sd[num][0] = 5;
					sd[num][15] = 0;
					sd[num][12] = 0;
					graphic[num] = graphic2[num] + sd[num][11] * (graphicsize[num] * 2);
				}
				else
				{
					sd[num][17] = 2;
					sd[num][15] = 0;
				}
			}
			else
				graphic[num] += graphicsize[num];
		}
	}
}

// lines 1558-1653
void thingcontrol(char num)
{
	char rotation;
	i16 count3;

	if (sd[num][15] != 0)
		if (sd[num][39] == 0 && difficulty == 3 && sd[num][15] < 2) sd[num][15] = 2;

	if (sd[num][39] == 0)
	{
		if (sd[num][9] - 6 < sd[0][9]) sd[num][11] += random(3);
		if (sd[num][9] - 6 > sd[0][9]) sd[num][11] -= random(3);
		if (sd[num][10] - 6 < sd[0][10]) sd[num][12] += random(3);
		if (sd[num][10] - 6 > sd[0][10]) sd[num][12] -= random(3);
	}

	if (sd[num][11] > sd[num][15] * 20) sd[num][11] = sd[num][15] * 20;
	if (sd[num][12] > sd[num][15] * 20) sd[num][12] = sd[num][15] * 20;
	if (sd[num][11] < sd[num][15] * -20) sd[num][11] = -sd[num][15] * 20;
	if (sd[num][12] < sd[num][15] * -20) sd[num][12] = -sd[num][15] * 20;

	if (sd[num][39] == 0)
	{
		sd[num][13] += sd[num][11];
		sd[num][9] = sd[num][13] >> 4;
		if (monsterwallcheck(num) == 1)
		{
			sd[num][11] = -sd[num][11];
			sd[num][13] += sd[num][11];
			sd[num][9] = sd[num][13] >> 4;
		}

		sd[num][14] += sd[num][12];
		sd[num][10] = sd[num][14] >> 4;
		if (monsterwallcheck(num) == 1)
		{
			sd[num][12] = -sd[num][12];
			sd[num][14] += sd[num][12];
			sd[num][10] = sd[num][14] >> 4;
		}
	}
	else
	{
		sd[num][13] += sd[num][11];
		sd[num][9] = sd[num][13] >> 4;
		sd[num][14] += sd[num][12];
		sd[num][10] = sd[num][14] >> 4;
	}

	rotation = getrotation8(num, sd[num][9] + sd[num][11], sd[num][10] + sd[num][12]);
	if (++sd[num][16] == sd[num][17])
	{
		sd[num][16] = 0;
		if (sd[num][21] == 0 || sd[num][1] == 18)
		{
			if (sd[num][18]++ < sd[num][20]) graphic[num] += graphicsize[num];
			else
			{
				sd[num][18] = sd[num][19];
				graphic[num] = graphic2[num] + sd[num][18] * graphicsize[num];
			}
		}
		else
		{
			if (++sd[num][22] == 4) sd[num][22] = 0;
			if (sd[num][22] == 0 || sd[num][22] == 2)
				graphic[num] = graphic2[num] + rotation * graphicsize[num] * 3;
			else if (sd[num][22] == 1)
				graphic[num] = graphic2[num] + rotation * graphicsize[num] * 3 + graphicsize[num];
			else if (sd[num][22] == 3)
				graphic[num] = graphic2[num] + rotation * graphicsize[num] * 3 + graphicsize[num] * 2;
		}
	}

	if (sd[num][1] == 18 && effect != 3 && effect != 4)
		if (sd[num][21]++ == sd[num][22])
		{
			sd[num][21] = 0;
			if (sd[num][23] == 1)
				initsharpshot(sd[num][9] + 6, sd[num][10] + 6, sd[num][24]);
			else initguided(sd[num][9] + 6, sd[num][10] + 6, sd[num][24]);
		}

	count3 = sd[num][38];
	if (count3 != 0)
	{
		if (sd[num][21] == 0)
		{
			sd[count3][9] = sd[num][9];
			sd[count3][10] = sd[num][10] - 5;
		}
		else
		{
			sd[count3][9] = sd[num][9] + firepoffset[rotation][0];
			sd[count3][10] = sd[num][10] + firepoffset[rotation][1];
		}
	}
}

// lines 1654-1682
void walkercontrol(char num)
{
	if (sd[num][17] == 1)
		if (sd[num][16]++ == 1)
		{
			sd[num][16] = 0;
			sd[num][10] += walkerfeet[sd[num][11]];

			if (sd[num][11]++ == 13) sd[num][11] = 0;
			if (sd[num][11] == 6 || sd[num][11] == 0) sd[num][17] = 0;
			graphic[num] = graphic2[num] + sd[num][11] * graphicsize[num];
		}

	if (sd[num][17] == 0)
		if (sd[num][16]++ == 10)
		{
			sd[num][16] = 0;
			sd[num][17] = 1;
			if (effect == 0) soundplay_at(sd[num][9] + (sd[num][2] >> 1), 4, 0, sound_walkeroffset, 600, 1);  // PORT: stereo
		}

	if (sd[num][10] > 200) sd[num][8] = 1;

	if (sd[num][12]++ == sd[num][13])
	{
		sd[num][12] = 0;
		if (sd[num][15] == 1) initsharpshot(sd[num][9] + 14, sd[num][10] + 10, sd[num][14]);
		else initguided(sd[num][9] + 14, sd[num][10] + 10, sd[num][14]);
	}
}

// lines 1683-1735
void choppercontrol(char num)
{
	i16 newx, newy;

	if (sd[num][29]++ == 2)
	{
		sd[num][29] = 0;
		graphic[num + 1] += graphicsize[num + 1];
		if (++sd[num][12] == 3)
		{
			if (effect == 0) soundplay_at(sd[num][9] + (sd[num][2] >> 1), 4, 0, sound_chopperoffset, 750, 1);  // PORT: stereo
			sd[num][12] = 0;
			graphic[num + 1] = graphic2[num + 1];
		}
	}

	sd[num][26] += sd[num][13];
	sd[num][27] += sd[num][14];

	newx = sd[num][26] >> 4;
	newy = sd[num][27] >> 4;
	sd[num + 1][9] += newx - sd[num][9];
	sd[num + 1][10] += newy - sd[num][10];
	sd[num][9] = newx;
	sd[num][10] = newy;

	if (sd[num][9] < sd[num][19])
	{
		if (sd[num][13] < 0) sd[num][28]++;
		sd[num][13] += sd[num][21] * 2;
	}
	if (sd[num][10] < sd[num][20])
	{
		if (sd[num][14] < 0) sd[num][28]++;
		sd[num][14] += sd[num][21] * 2;
	}
	if (sd[num][9] > sd[num][19])
	{
		if (sd[num][13] > 0) sd[num][28]++;
		sd[num][13] -= sd[num][21] * 2;
	}
	if (sd[num][10] > sd[num][20])
	{
		if (sd[num][14] > 0) sd[num][28]++;
		sd[num][14] -= sd[num][21] * 2;
	}

	if (sd[num][13] > sd[num][21] * 20) sd[num][13] = sd[num][21] * 20;
	if (sd[num][14] > sd[num][21] * 20) sd[num][14] = sd[num][21] * 20;
	if (sd[num][13] < sd[num][21] * -20) sd[num][13] = -sd[num][21] * 20;
	if (sd[num][14] < sd[num][21] * -20) sd[num][14] = -sd[num][21] * 20;

	if ((sd[num][28] & 8) == 8)
	{
		sd[num][28] = 0;
		sd[num][19] = sd[num][22] + random(sd[num][23] - sd[num][22]);
		sd[num][20] = sd[num][24] + random(sd[num][25] - sd[num][24]);
	}

	if (sd[num][16]++ == sd[num][15])
	{
		sd[num][16] = 0;
		initsharpshot(sd[num][9] + 12, sd[num][10] + 12, sd[num][18]);
	}
}

// lines 1736-1773
void cannoncontrol(char num)
{
	i16 oldrotation, oldx, oldy;

	oldrotation = sd[num][19];
	oldx = sd[num][9];
	oldy = sd[num][10];
	if (difficulty == 2 && sd[num][18] < 2) sd[num][18] = 2;
	if (difficulty == 3 && sd[num][18] < 3) sd[num][18] = 3;

	sd[num][9] = sd[num][20];
	sd[num][10] = sd[num][21];
	sd[num][19] = getrotation8(num, sd[0][9], sd[0][10]);
	sd[num][9] = oldx;
	sd[num][10] = oldy;

	graphic[num] = graphic2[num] + sd[num][19] * graphicsize[num];

	sd[num][9] -= cannonshift[sd[num][19]][0] - cannonshift[oldrotation][0];
	sd[num][10] -= cannonshift[sd[num][19]][1] - cannonshift[oldrotation][1];

	if (sd[num][11] == 0)
	{
		if (sd[num][12]++ == sd[num][13])
		{
			sd[num][12] = 0;
			sd[num][11] = 1;
		}
	}
	else
	{
		if (sd[num][12]++ == sd[num][14])
		{
			sd[num][12] = 0;
			sd[num][11] = 0;
		}
		if (sd[num][15]++ == sd[num][16])
		{
			sd[num][15] = 0;

			initenemyshot(sd[num][9] + cannonshift[sd[num][19]][0] - 2, sd[num][10] + cannonshift[sd[num][19]][1] - 2,
				adddeltx[sd[num][19] * 2] << sd[num][18], adddelty[sd[num][19] * 2] << sd[num][18]);
		}
	}
}

// lines 1774-1828
void tankcontrol(char num)
{
	i16 oldx, oldy;

	oldx = sd[num][9];
	oldy = sd[num][10];
	if (sd[num][14] == 0)
	{
		if (sd[num][17]++ == sd[num][18])
		{
			sd[num][17] = 0;
			sd[num][14] = 1;
			if (sd[num][11] & 1)
			{
				if (sd[num][9] < sd[0][9] && sd[num][9] < sd[num][16]) sd[num][12] = 1;
				else sd[num][12] = -1;
			}
			else
			{
				if (sd[num][10] < sd[0][10] && sd[num][10] < sd[num][16]) sd[num][12] = 1;
				else sd[num][12] = -1;
			}
		}
	}
	else
	{
		if (sd[num][11] & 1)
		{
			sd[num][9] += sd[num][12];
			if ((sd[num][12] > 0 && sd[num][9] > sd[num][16]) ||
				(sd[num][12] < 0 && sd[num][9] < sd[num][15]) ||
				sd[num][17] == sd[num][19])
			{
				sd[num][14] = 0;
				sd[num][17] = 0;
			}
		}
		else
		{
			sd[num][10] += sd[num][12];
			if ((sd[num][12] > 0 && sd[num][10] > sd[num][16]) ||
				(sd[num][12] < 0 && sd[num][10] < sd[num][15]) ||
				sd[num][17] == sd[num][19])
			{
				sd[num][14] = 0;
				sd[num][17] = 0;
			}
		}
	}

	if (sd[num][13] == 0 && sd[num][43] < 5)
		if (sd[num + 1][1] == 15)
		{
			blowup(num + 1, 0);
			graphic[num] += graphicsize[num] * 4;
			sd[num][13] = 1;
		}

	if (sd[num][13] == 0 && sd[num + 1][1] == 15)
	{
		sd[num + 1][9] -= oldx - sd[num][9];
		sd[num + 1][10] -= oldy - sd[num][10];
		sd[num + 1][20] -= oldx - sd[num][9];
		sd[num + 1][21] -= oldy - sd[num][10];
	}
}

// lines 1829-1943
void hovertankcontrol(char num)
{
	i16 total, dx, dy;

	if (sd[num][24]++ == sd[num][25])
	{
		sd[num][24] = 0;
		if (++sd[num][22] == sd[num][23]) sd[num][22] = 0;
		graphic[num] = graphic2[num] + sd[num][22] * graphicsize[num];
	}

	sd[num][36] = 0;
	if (sd[num][18] == 0)
	{
		if (sd[num][13]++ == sd[num][14])
		{
			sd[num][13] = 0;

			if (abs(sd[num][9] - sd[0][9]) < abs(sd[num][10] - sd[0][10]))
			{
				if (sd[num][10] > sd[0][10]) sd[num][12] = -1;
				else sd[num][12] = 1;
			}
			else
			{
				if (sd[num][9] > sd[0][9]) sd[num][11] = -1;
				else sd[num][11] = 1;
			}
			sd[num][18] = 1;
		}
	}
	else if (sd[num][18] == 1)
	{
		sd[num][9] += sd[num][11];
		sd[num][10] += sd[num][12];

		if (monsterwallcheck(num) == 1)
		{
			sd[num][9] -= sd[num][11];
			sd[num][10] -= sd[num][12];
			sd[num][18] = 2;
			sd[num][19] = sd[num][11];
			sd[num][20] = sd[num][12];

			if (sd[num][11] != 0)
			{
				sd[num][11] = 0;
				if (sd[num][10] > sd[0][10]) sd[num][12] = -1;
				else sd[num][12] = 1;
			}
			else
			{
				sd[num][12] = 0;
				if (sd[num][9] > sd[0][9]) sd[num][11] = -1;
				else sd[num][11] = 1;
			}
		}

		if ((sd[num][11] == 1 && sd[num][9] >= sd[0][9]) ||
			(sd[num][12] == 1 && sd[num][10] >= sd[0][10]) ||
			(sd[num][11] == -1 && sd[num][9] <= sd[0][9]) ||
			(sd[num][12] == -1 && sd[num][10] <= sd[0][10]))
		{
			sd[num][18] = 0;
			sd[num][11] = 0;
			sd[num][12] = 0;
		}
	}
	else if (sd[num][18] == 2)
	{
		sd[num][9] += sd[num][11];
		sd[num][10] += sd[num][12];

		if (monsterwallcheck(num) == 1)
		{
			if (sd[num][21] == 1)
			{
				sd[num][21] = 0;
				sd[num][18] = 0;
				sd[num][9] -= sd[num][11];
				sd[num][10] -= sd[num][12];
			}
			else
			{
				sd[num][21] = 1;
				sd[num][11] = -sd[num][11];
				sd[num][12] = -sd[num][12];
				sd[num][9] += sd[num][11];
				sd[num][10] += sd[num][12];
			}
		}

		sd[num][9] += sd[num][19];
		sd[num][10] += sd[num][20];
		if (monsterwallcheck(num) == 0)
		{
			sd[num][11] = sd[num][19];
			sd[num][12] = sd[num][20];
			sd[num][21] = 0;
			sd[num][18] = 1;
		}
		else
		{
			sd[num][9] -= sd[num][19];
			sd[num][10] -= sd[num][20];
		}
	}

	if (++sd[num][15] == sd[num][16])
	{
		sd[num][15] = 0;

		dx = sd[0][13] - (sd[num][9] << 4);
		dy = sd[0][14] - (sd[num][10] << 4);
		total = (abs(dx) + abs(dy)) / (sd[num][17] << 6);
		if (total != 0)
		{
			initenemyshot2(sd[num][9] + 6, sd[num][10] + 6, dx / total, dy / total + 10);
			initenemyshot2(sd[num][9] + 6, sd[num][10] + 6, dx / total + 10, dy / total);
			initenemyshot2(sd[num][9] + 6, sd[num][10] + 6, dx / total - 10, dy / total - 10);
			initenemyshot2(sd[num][9] + 6, sd[num][10] + 6, dx / total + 10, dy / total - 10);
		}
	}
}

// lines 1945-1973
void pulsecannoncontrol(char num)
{
	if (sd[num][15] == 0)
	{
		if (sd[num][17]++ == sd[num][16])
		{
			sd[num][17] = 0;
			sd[num][15] = 1;
		}
	}
	else if (sd[num][15] == 1)
	{
		if (sd[num][14]++ == 7)
		{
			sd[num][15] = 2;
			if (sd[num][11] == 0) initenemyshot1(sd[num][9] + 5, sd[num][10] + 5, 0, -(30 << sd[num][18]));
			if (sd[num][11] == 1) initenemyshot1(sd[num][9] + 5, sd[num][10] + 5, 30 << sd[num][18], 0);
			if (sd[num][11] == 2) initenemyshot1(sd[num][9] + 5, sd[num][10] + 5, 0, 30 << sd[num][18]);
			if (sd[num][11] == 3) initenemyshot1(sd[num][9] + 5, sd[num][10] + 5, -(30 << sd[num][18]), 0);
		}

		graphic[num] += graphicsize[num];
	}
	else if (sd[num][15] == 2)
	{
		if (sd[num][14]-- == 1)
			sd[num][15] = 0;

		graphic[num] -= graphicsize[num];
	}
}

// lines 1976-2051
void oberschwebcontrol(char num)
{
	i16 newx, newy;
	char type;

	if (obermotzcounter > 0) obermotzcounter--;
	sd[num][26] += sd[num][11];
	sd[num][27] += sd[num][12];

	newx = sd[num][26] >> 4;
	newy = sd[num][27] >> 4;
	sd[num][9] = newx;
	sd[num][10] = newy;

	if (sd[num][9] < sd[num][19])
	{
		if (sd[num][11] < 0) sd[num][30]++;
		sd[num][11] += sd[num][21] * 2;
	}
	if (sd[num][10] < sd[num][20])
	{
		if (sd[num][12] < 0) sd[num][30]++;
		sd[num][12] += sd[num][21] * 2;
	}
	if (sd[num][9] > sd[num][19])
	{
		if (sd[num][11] > 0) sd[num][30]++;
		sd[num][11] -= sd[num][21] * 2;
	}
	if (sd[num][10] > sd[num][20])
	{
		if (sd[num][12] > 0) sd[num][30]++;
		sd[num][12] -= sd[num][21] * 2;
	}

	if (sd[num][11] > sd[num][21] * 20) sd[num][11] = sd[num][21] * 20;
	if (sd[num][12] > sd[num][21] * 20) sd[num][12] = sd[num][21] * 20;
	if (sd[num][11] < sd[num][21] * -20) sd[num][11] = -sd[num][21] * 20;
	if (sd[num][12] < sd[num][21] * -20) sd[num][12] = -sd[num][21] * 20;

	if ((sd[num][30] & 8) == 8)
	{
		sd[num][30] = 0;
		sd[num][19] = sd[num][22] + random(sd[num][24] - sd[num][22]);
		sd[num][20] = sd[num][23] + random(sd[num][25] - sd[num][23]);
	}

	if (graphicsize[num] == 13264 && (sd[num][35] != 0 || random(90) == 1) && obermotzcounter == 0 && effect != 3 && effect != 4)
	{
		initenemyshotflame(sd[num][9] + 64, sd[num][10] + 52);
	}
	else if (random(sd[num][18]) <= difficulty + 1 && effect != 1 && effect != 3 && obermotzcounter == 0)
	{
		type = random(5);
		if (type == 0 && sd[num][13] != 0)
			initenemyshot2(sd[num][9] + sd[num][13], sd[num][10] + sd[num][14], 0, sd[num][15] << 6);
		if (type == 1 && sd[num][16] != 0)
			initenemyshot2(sd[num][9] + sd[num][16], sd[num][10] + sd[num][17], 0, sd[num][15] << 6);
		if (type == 2 && sd[num][28] != 0)
			initsharpshot(sd[num][9] + sd[num][28], sd[num][10] + sd[num][29], sd[num][15]);
		if (type == 3 && sd[num][31] != 0)
			initsharpshot(sd[num][9] + sd[num][31], sd[num][10] + sd[num][32], sd[num][15]);
		if (type == 4 && sd[num][33] != 0)
			initguided(sd[num][9] + sd[num][33], sd[num][10] + sd[num][34], sd[num][15]);
	}

	if (motzflag == 0 && motzpoints * 2 / 3 > sd[1][43])
	{
		soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
		for (newx = 0; newx < 5; newx++)
			initexplo32(sd[1][9] + random(sd[1][2] - 40), sd[1][10] + random(sd[1][3] - 40));

		motzflag = 1;
		transferfromXMS(graphicsize[1], motzXMShandle, 0, 0, graphic2[1]);
	}
	if (motzflag == 1 && motzpoints / 3 > sd[1][43])
	{
		soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
		for (newx = 0; newx < 10; newx++)
			initexplo32(sd[1][9] + random(sd[1][2] - 40), sd[1][10] + random(sd[1][3] - 40));

		motzflag = 2;
		transferfromXMS(graphicsize[1], motzXMShandle, graphicsize[1], 0, graphic2[1]);
	}
}

// lines 2052-2106
void wallcannoncontrol(char num)
{
	i16 modx, mody;

	if ((sd[num][11] & 1) == 0)
	{
		if (sd[num][15] == 0)
		{
			sd[num][9] += sd[num][12];
			if (sd[num][9] == sd[num][13] || sd[num][9] == sd[num][14])
				sd[num][12] = -sd[num][12];
		}
		else
		{
			if (sd[num][9] == sd[0][9]);
			if (sd[num][9] > sd[0][9] && sd[num][9] > sd[num][13]) sd[num][9]--;
			else if (sd[num][9] < sd[num][14]) sd[num][9]++;
		}
	}
	else
	{
		if (sd[num][15] == 0)
		{
			sd[num][10] += sd[num][12];
			if (sd[num][10] == sd[num][13] || sd[num][10] == sd[num][14])
				sd[num][12] = -sd[num][12];
		}
		else
		{
			if (sd[num][10] == sd[0][10]) ;
			else if (sd[num][10] > sd[0][10] && sd[num][10] > sd[num][13]) sd[num][10]--;
			else if (sd[num][10] < sd[num][14]) sd[num][10]++;
		}
	}

	if (++sd[num][17] == sd[num][18])
	{
		sd[num][17] = 0;

		modx = 0; mody = 0;
		if (sd[num][11] == 0) mody = -10;
		if (sd[num][11] == 1) modx = 10;
		if (sd[num][11] == 2) mody = 10;
		if (sd[num][11] == 3) modx = -10;
		if (sd[num][19] == 2)
			initguided(sd[num][9] + modx + 9, sd[num][10] + mody + 9, sd[num][16]);
		else
		{
			if (sd[num][11] == 0)
				initenemyshot2(sd[num][9] + modx + 8, sd[num][10] + mody + 8, 0, -(sd[num][16] << 5));
			if (sd[num][11] == 2)
				initenemyshot2(sd[num][9] + modx + 8, sd[num][10] + mody + 8, 0, sd[num][16] << 5);
			if (sd[num][11] == 1)
				initenemyshot2(sd[num][9] + modx + 8, sd[num][10] + mody + 8, sd[num][16] << 5, 0);
			if (sd[num][11] == 3)
				initenemyshot2(sd[num][9] + modx + 8, sd[num][10] + mody + 8, -(sd[num][16] << 5), 0);
		}
	}
}

// lines 2109-2214
void starcontrol(char num)
{
	char balls, count;
	i16 x, y, dx, dy;

	if (num == 2) sd[num][47] = 0;
	if (effect == 3 || effect == 4) graphic[num] = graphic2[num];
	if (num == 1 && effect != 3)
	{
		sd[num][6] = 28;

		balls = 0;
		for (count = 1; count < 20; count++)
			if (sd[count][1] == 18) balls++;

		if (sd[num][12] == 0) sd[num][12] = 150;
		if (sd[num][11] == 0)
			if (--sd[num][12] == 0)
			{
				sd[num][11] = 1;
				sd[num][12] = 6;
				sd[num][16] = 0;
			}

		if (sd[num][11] == 1)
		{
			if (sd[num][14] == 1)
			{
				graphic[num] += graphicsize[num];
				graphic[num + 1] += graphicsize[num];
				if (--sd[num][12] == 0)
				{
					graphic[num + 1] = graphic[num] = graphic2[num];
					if (sd[num][16]++ >= 2)
					{
						sd[num][11] = 2;
						sd[num][12] = random(10) + 5;
						if (sd[0][9] < 130) sd[num][15] = 1;
						else if (sd[0][9] > 190) sd[num][15] = 3;
						else sd[num][15] = 2;
					}
					else
						sd[num][12] = 6;
				}
				sd[num][14] = 0;
			}
			else
				sd[num][14] = 1;
		}

		if (sd[num][11] == 2)
		{
			if (--sd[num][12] == 0)
			{
				sd[num][11] = 0;
				sd[num][12] = random(balls * 20 + 20) + balls * 5 + 5;
			}
			else
			{
				if (sd[num][14] == 1)
				{
					if (sd[num][15] == 1)
					{
						dx = -140;
						dy = 140;
						x = sd[1][9] - 8;
						y = sd[1][10] + 5;
					}
					else if (sd[num][15] == 2)
					{
						dx = 0;
						dy = 160;
						x = sd[1][9] + 2;
						y = sd[1][10] + 5;
					}
					else
					{
						dx = 140;
						dy = 140;
						x = sd[1][9] + 5;
						y = sd[1][10] + 5;
					}

					initenemyshot3(x, y, dx / 2, dy / 2, sd[num][15]);
					x = x + sd[2][9] - sd[1][9];
					initenemyshot3(x, y, dx / 2, dy / 2, sd[num][15]);
					sd[num][14] = 0;
				}
				else
					sd[num][14] = 1;
			}
		}

		if (balls == 0 && sd[1][49] == 0)
		{
			sd[1][49] = 1;
			sd[1][45] = 99;
			sd[1][44] = 5000;
			sd[1][43] = 30;
		}
		if (sd[1][49] == 1)
		{
			for (count = 0; count < 8; count++)
				if (motzflag == count && 30 - count * 4 > sd[1][43])
				{
					for (balls = 0; balls < 4; balls++)
						initbloodexplo(random(20) + 135, random(20) + 14);
					bkgsprite(roomspritebuffer + motzflag * 3588 + 2036, 129, 19, 192);
					erasesprite(129, 19, 64, 56, 192, 0);
					motzflag++;
				}
		}
	}
}

// lines 2215-2280
void bluebosscontrol(char num)
{
	char newx, count;

	if (sd[6][1] != 18 && sd[7][1] != 18 && sd[8][1] != 18 && sd[9][1] != 18)
	{
		sd[num][47] = sd[num][49] = 1;
		if (random(10 - difficulty * 2) == 1 && effect != 3)
			initenemyshot2(sd[num][9] + 86, sd[num][10] + random(5) * 10 + 40, random(128) - 64, random(5) + 82);

		if (motzflag == 0 && motzpoints * 2 / 3 > sd[1][43])
		{
			soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
			for (newx = 0; newx < 5; newx++)
				initexplo32(random(32) + 124, random(25) + 7);

			motzflag = 1;
			bkgsprite(roomspritebuffer + 35000U, 134, 27, 192);
		}
		if (motzflag == 1 && motzpoints / 3 > sd[1][43])
		{
			soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
			for (newx = 0; newx < 10; newx++)
				initexplo32(random(32) + 124, random(25) + 7);

			motzflag = 2;
			bkgsprite(roomspritebuffer + 37500U, 134, 27, 192);
		}
	}

	if (sd[num][11] == 0)
	{
		if (sd[num][13]++ == sd[num][12])
		{
			sd[num][11] = 1;
			sd[num][14] = random(4) + 2;
			sd[num][12] = 53;
			sd[num][13] = 0;
		}
	}
	else if (sd[num][11] == 1)
	{
		for (count = 2; count < 6; count++)
			if (count != sd[num][14])
				sd[count][9] += sd[num][count + 13] * 3;

		if (sd[num][13]++ == sd[num][12])
		{
			sd[num][11] = 2;
			sd[num][12] = 53;
			sd[num][13] = 0;
			if (effect == 0) soundplay_at(sd[num][9] + (sd[num][2] >> 1), 4, 0, sound_walkeroffset, 600, 1);  // PORT: stereo
		}
	}
	else if (sd[num][11] == 2)
	{
		for (count = 2; count < 6; count++)
			if (count != sd[num][14])
				sd[count][9] -= sd[num][count + 13] * 3;

		if (sd[num][13]++ == sd[num][12])
		{
			sd[num][11] = 0;
			sd[num][12] = random(40) + 10;
			sd[num][13] = 0;
		}
	}
}

// lines 2281-2371
void bigzugcontrol(char num)
{
	i16 count;

	if (sd[num][10] + 60 > sd[0][10]) sd[num][11]--;
	else if (sd[num][10] + 80 < sd[0][10]) sd[num][11]++;
	else
	{
		if (sd[num][11] > 0) sd[num][11]--;
		if (sd[num][11] < 0) sd[num][11]++;
	}

	if (sd[num][11] > 16) sd[num][11] = 16;
	if (sd[num][11] < -16) sd[num][11] = -16;

	sd[num][12] += sd[num][11];
	if (sd[num][12] > 16) { sd[num][10]++; sd[num][12] -= 16; }
	if (sd[num][12] < -16) { sd[num][10]--; sd[num][12] += 16; }

	if (sd[num][13] == 0)
	{
		graphic[num + 1] = graphic2[num + 1];
		sd[num + 1][9] = sd[num][9] - 2;
		sd[num + 1][10] = sd[num][10] + 57;
	}

	if (sd[num][18] == 0)
	{
		for (count = 0; graphicsize[count] != 1936; count++);
		sd[count][9] = sd[1][9] + 11;
		sd[count][10] = sd[1][10] + 13;
	}
	if (sd[num][19] == 0)
	{
		for (count = 0; graphicsize[count] != 4294; count++);
		sd[count][9] = sd[1][9] + 18;
		sd[count][10] = sd[1][10] + 66;
	}

	if (sd[num][10] > -80 && sd[num][10] < 100 &&
		effect != 3)
		if (sd[num][13] == 0)
		{

			if (sd[num][14]++ >= 50 - difficulty * 3)
				sd[num][14] = 0;

			if (sd[num][14] < difficulty * 3 + 20)
			{
				graphic[num + 1] = graphic2[num + 1] + graphicsize[num + 1];
				soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 1, sound_lightoffset, 600, 1);  // PORT: stereo
				initenemyshot3(sd[num][9] - 10, sd[num][10] + 62, -160, 0, 4);
			}

			if (sd[num][43] < 20)
			{
				sd[num][43] += 50;
				sd[num][5] = 10;
				sd[num][7] = 134;
				sd[num][13] = 1;
				sd[num + 1][8] = 1;
				initexplo32(sd[num][9] - 3, sd[num][10] + 49);
				soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
			}
		}
		else
		{
			if (random(20 - difficulty * 3) == 1)
				initsharpshot(sd[num][9] + 40, sd[num][10] + random(7) * 15 + 37, 2);
		}

	if (sd[num][13] == 1)
	{
		if (sd[num][43] < 45 && sd[num][18] == 0)
		{
			sd[num][18] = 1;
			for (count = 0; graphicsize[count] != 1936; count++);
			blowup(count, 0);
		}
		if (sd[num][43] < 25 && sd[num][19] == 0)
		{
			sd[num][19] = 1;
			for (count = 0; graphicsize[count] != 4294; count++);
			blowup(count, 0);
		}
	}
}

// lines 2372-2423
// The word at DGROUP 0x6864 (initial value 1) has no debug-info name; it makes
// the first call copy the brain's HP into brainpoints.
void braincontrol(char count)
{
	static i16 brainpoints = 0, unnamed_6864 = 1;
	if (--unnamed_6864 == 0)
		brainpoints = sd[count][43];
	if (sd[count][43] != brainpoints)
	{
		brainpoints = sd[count][43];
		brainsetter = 1;
	}
	if (sd[count][11] == 0)
	{
		sd[count][49] = 0;
		if (sd[count][12]++ == sd[count][13])
		{
			sd[count][12] = 0;
			sd[count][13] = 3;
			sd[count][11] = 1;
		}
	}
	else if (sd[count][11] == 1)
	{
		sd[count][49] = 1;
		if (++sd[count][12] == sd[count][13])
		{
			sd[count][12] = 0;
			sd[count][13] = random(10) + 10;
			sd[count][11] = 2;
		}
		graphic[2] += graphicsize[2];
	}
	else if (sd[count][11] == 2)
	{
		if (++sd[count][12] == sd[count][13])
		{
			sd[count][12] = 0;
			sd[count][13] = 3;
			sd[count][11] = 3;
		}
		if (effect != 3)
			initsharpshot(sd[1][9] + random(20) + 40, sd[1][10] + random(25) + 25, 2);
	}
	else if (sd[count][11] == 3)
	{
		if (++sd[count][12] == sd[count][13])
		{
			sd[count][12] = 0;
			sd[count][13] = random(100) + 50;
			sd[count][11] = 0;
		}
		graphic[2] -= graphicsize[2];
	}
	if (sd[count][14]++ == sd[count][15] && effect != 3)
	{
		sd[count][14] = 0;
		sd[count][15] = random(50) + 300 - difficulty * 30;

		if (nofs < 20)
		{
			maketbg(1, sd[1][9] + 8, sd[1][10] + 62, 0);
			maketbg(1, sd[1][9] + 81, sd[1][10] + 59, 0);
		}
	}
}

// lines 2424-2501
void crabcontrol(char num)
{
	char count2;
	static char leftcount[2] = {0, 0};

	if (motzflag == 0 && motzpoints * 2 / 3 > sd[1][43])
	{
		motzflag = 1;
		for (count2 = 0; count2 < 5; count2++) initbloodexplo(random(20) + 123, random(20) + 38);
		bkgsprite(roomspritebuffer + 3408, 123, 38, 192);
	}

	if (motzflag == 1 && motzpoints / 3 > sd[1][43])
	{
		motzflag = 2;
		for (count2 = 0; count2 < 5; count2++) initbloodexplo(random(20) + 153, random(20) + 38);
		bkgsprite(roomspritebuffer + 4852, 162, 38, 192);
	}

	if (sd[10][1] != 18 && sd[11][1] != 18 && sd[12][1] != 18 && sd[13][1] != 18)
	{
		if (sd[1][47] == 0)
		{
			sd[1][47] = sd[1][49] = 1;
			sd[1][43] = motzpoints = 100;
		}
		if (effect != 3 && random(10) <= difficulty)
			initsharpshot(sd[1][9] + random(40) - 10, sd[1][10] + random(20) + 60, 2);
	}
	else
	{
		sd[1][47] = sd[1][49] = 0;
	}
	for (count2 = 0; count2 < 2; count2++)
	{

		if (sd[num][count2 * 2 + 11] == 0)
			if (sd[num][count2 * 2 + 12]-- <= 0)
			{
				leftcount[count2] = 0;
				sd[num][count2 * 2 + 11] = 1;
				sd[num][count2 * 2 + 12] = 12;
			}

		if (sd[num][count2 * 2 + 11] == 1)
		{
			leftcount[count2]++;

			sd[count2 * 4 + 2][9] = crab[count2][leftcount[count2]][0];
			sd[count2 * 4 + 2][10] = crab[count2][leftcount[count2]][1];
			sd[count2 * 4 + 3][9] = crab[count2][leftcount[count2] * 2 / 3][0];
			sd[count2 * 4 + 3][10] = crab[count2][leftcount[count2] * 2 / 3][1];
			sd[count2 * 4 + 4][9] = crab[count2][leftcount[count2] / 3][0];
			sd[count2 * 4 + 4][10] = crab[count2][leftcount[count2] / 3][1];
			sd[count2 * 4 + 5][9] = sd[count2 * 4 + 2][9] - 6;
			sd[count2 * 4 + 5][10] = sd[count2 * 4 + 2][10] + 14;

			if (--sd[num][count2 * 2 + 12] == 0)
			{
				sd[num][count2 * 2 + 11] = 2;
				sd[num][count2 * 2 + 12] = 12;
			}
		}

		if (sd[num][count2 * 2 + 11] == 2)
		{
			leftcount[count2]--;

			sd[count2 * 4 + 2][9] = crab[count2][leftcount[count2]][0];
			sd[count2 * 4 + 2][10] = crab[count2][leftcount[count2]][1];
			sd[count2 * 4 + 3][9] = crab[count2][leftcount[count2] * 2 / 3][0];
			sd[count2 * 4 + 3][10] = crab[count2][leftcount[count2] * 2 / 3][1];
			sd[count2 * 4 + 4][9] = crab[count2][leftcount[count2] / 3][0];
			sd[count2 * 4 + 4][10] = crab[count2][leftcount[count2] / 3][1];
			sd[count2 * 4 + 5][9] = sd[count2 * 4 + 2][9] - 6;
			sd[count2 * 4 + 5][10] = sd[count2 * 4 + 2][10] + 14;

			if (--sd[num][count2 * 2 + 12] == 0)
			{
				sd[num][count2 * 2 + 11] = 0;
				sd[num][count2 * 2 + 12] = random(60) + 20;
			}
		}
	}
}

// lines 2503-2541

char getrotation8(char num, i16 x, i16 y)
{
	i16 dx, dy;
	char rotation;

	dx = x - sd[num][9];
	dy = sd[num][10] - y;
	if (dx == 0 && dy == 0) rotation = 0;
	else if (dx == 0 && dy < 0) rotation = 4;
	else if (dx == 0 && dy > 0) rotation = 0;
	else if (dy == 0 && dx < 0) rotation = 6;
	else if (dy == 0 && dx > 0) rotation = 2;
	else if (dx > 0 && dy > 0)
	{
		if (dx * 16 <= dy * 6.5) rotation = 0;
		else if (dx <= dy * 2.41) rotation = 1;
		else rotation = 2;
	}
	else if (dx < 0 && dy > 0)
	{
		dx = -dx;
		if (dx <= dy * 0.41) rotation = 0;
		else if (dx <= dy * 2.41) rotation = 7;
		else rotation = 6;
	}
	else if (dx < 0 && dy < 0)
	{
		dx = -dx;
		dy = -dy;
		if (dx <= dy * 0.41) rotation = 4;
		else if (dx <= dy * 2.41) rotation = 5;
		else rotation = 6;
	}
	else
	{
		dy = -dy;
		if (dx <= dy * 0.41) rotation = 4;
		else if (dx <= dy * 2.41) rotation = 3;
		else rotation = 2;
	}
	return rotation;
}

// lines 2542-2580
i16 monsterwallcheck(char num)
{
	i16 x1, x2, y1, y2, a1, a2, b1, b2;
	char count;

	a1 = sd[num][9] + sd[num][4];
	b1 = sd[num][10] + sd[num][5];
	a2 = sd[num][9] + sd[num][6];
	b2 = sd[num][10] + sd[num][7];
	for (count = 0; count < nofwalls; count++)
	{
		x1 = wall[count][0];
		y1 = wall[count][1];
		x2 = wall[count][2];
		y2 = wall[count][3];

		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
			    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
			return 1;
	}

	if (sd[num][48] == 2)
		for (count = 0; count < nofwater; count++)
		{
			x1 = water[count][0];
			y1 = water[count][1];
			x2 = water[count][2];
			y2 = water[count][3];

			if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
			    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
				return 1;
		}
	return 0;
}

// lines 2581-2641
void satelitecontrol(void)
{
	char count;
	i16 x1, x2, y1, y2, a1, a2, b1, b2;

	if (++satcount > 27) satcount = 0;
	if (++satcount2 == 32) satcount2 = 0;
	if (supermario == 0)
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[satcount2 * 2] - 8, sd[0][10] + satelitedat[satcount2 * 2 + 1] - 10, 192, 0);
	else
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[satcount2 * 2], sd[0][10] + satelitedat[satcount2 * 2 + 1], 192, 0);

	count = satcount2;
	count += 10;
	if (count > 31) count -= 32;
	if (supermario == 0)
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[count * 2] - 8, sd[0][10] + satelitedat[count * 2 + 1] - 10, 192, 0);
	else
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[count * 2], sd[0][10] + satelitedat[count * 2 + 1], 192, 0);

	count += 11;
	if (count > 31) count -= 32;
	if (supermario == 0)
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[count * 2] - 8, sd[0][10] + satelitedat[count * 2 + 1] - 10, 192, 0);
	else
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 200 + 3368, sd[0][9] + satelitedat[count * 2], sd[0][10] + satelitedat[count * 2 + 1], 192, 0);

	count = 0;

	x1 = sd[0][9] - 30;
	y1 = sd[0][10] - 30;
	x2 = sd[0][9] + 30;
	y2 = sd[0][10] + 30;
	for (count = 1; count < nofs; count++)
	{
		a1 = sd[count][9] + sd[count][4];
		b1 = sd[count][10] + sd[count][5];
		a2 = sd[count][9] + sd[count][6];
		b2 = sd[count][10] + sd[count][7];

		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
		    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
		{
			if (sd[count][49] == 1 || sd[count][1] == 2 || sd[count][1] == 5)
			{
				sd[count][43]--;
				if (sd[count][43] <= 0)
				{
					scoremax += sd[count][44];
					blowup(count, 0);
				}
			}
		}
	}
}

// lines 2642-2687
void killercontrol(void)
{
	i16 x1, y1, dx, dy, x2, y2, a1, a2, b1, b2;
	char count;

	if (++satcount == 32) satcount = 0;
	if ((satcount2 += 2) > 31) satcount2 = 0;
	if (supermario == 0)
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 148 + 4768, sd[0][9] + satelitedat[satcount2 * 2] - 8, sd[0][10] + satelitedat[satcount2 * 2 + 1] - 10, 192, 0);
	else
		setsprite(spritebuffer + extraanimoffset + (satcount >> 2) * 148 + 4768, sd[0][9] + satelitedat[satcount2 * 2], sd[0][10] + satelitedat[satcount2 * 2 + 1], 192, 0);

	dx = adddeltx[satcount2 >> 1] * 4;
	dy = adddelty[satcount2 >> 1] * 4;
	initpshot(sd[0][9] + satelitedat[satcount2 * 2] - 1, sd[0][10] + satelitedat[satcount2 * 2 + 1] - 3, dx, dy);

	count = 0;

	x1 = sd[0][9] + satelitedat[satcount2 * 2] - 1;
	y1 = sd[0][10] + satelitedat[satcount2 * 2 + 1] - 3;
	x2 = x1 + 14;
	y2 = y1 + 14;
	for (count = 1; count < nofs; count++)
	{
		a1 = sd[count][9] + sd[count][4];
		b1 = sd[count][10] + sd[count][5];
		a2 = sd[count][9] + sd[count][6];
		b2 = sd[count][10] + sd[count][7];

		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
		    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
		{
			if (sd[count][49] == 1 || sd[count][1] == 2 || sd[count][1] == 5)
			{
				sd[count][43]--;
				if (sd[count][43] <= 0)
				{
					scoremax += sd[count][44];
					blowup(count, 0);
				}
			}
		}
	}
}

// lines 2688-2711
void erasesatelite(void)
{
	char count;

	if (supermario == 0)
		erasesprite(sd[0][9] + satelitedat[satcount2 * 2] - 8, sd[0][10] + satelitedat[satcount2 * 2 + 1] - 10, 14, 14, 192, 0);
	else
		erasesprite(sd[0][9] + satelitedat[satcount2 * 2], sd[0][10] + satelitedat[satcount2 * 2 + 1], 14, 14, 192, 0);

	count = satcount2;
	count += 10;
	if (count > 31) count -= 32;
	if (supermario == 0)
		erasesprite(sd[0][9] + satelitedat[count * 2] - 8, sd[0][10] + satelitedat[count * 2 + 1] - 10, 14, 14, 192, 0);
	else
		erasesprite(sd[0][9] + satelitedat[count * 2], sd[0][10] + satelitedat[count * 2 + 1], 14, 14, 192, 0);

	count += 11;
	if (count > 31) count -= 32;
	if (supermario == 0)
		erasesprite(sd[0][9] + satelitedat[count * 2] - 8, sd[0][10] + satelitedat[count * 2 + 1] - 10, 14, 14, 192, 0);
	else
		erasesprite(sd[0][9] + satelitedat[count * 2], sd[0][10] + satelitedat[count * 2 + 1], 14, 14, 192, 0);
}

// lines 2712-2718
void erasekiller(void)
{
	if (supermario == 0)
		erasesprite(sd[0][9] + satelitedat[satcount2 * 2] - 8, sd[0][10] + satelitedat[satcount2 * 2 + 1] - 10, 14, 14, 192, 0);
	else
		erasesprite(sd[0][9] + satelitedat[satcount2 * 2], sd[0][10] + satelitedat[satcount2 * 2 + 1], 14, 14, 192, 0);
}

// lines 2719-2855
void initextra(i16 x, i16 y, i16 type)
{
	if (nofs < 35)
	{
		sd[nofs][0] = 1;
		sd[nofs][1] = 7;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][18] = type;
		sd[nofs][45] = 16;
		sd[nofs][46] = 1;
		sd[nofs][48] = 2;

		if (type == 2)
		{
			sd[nofs][2] = 10; sd[nofs][3] = 15;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = 9; sd[nofs][7] = 14;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset;
			graphicsize[nofs] = 154;
			sd[nofs][14] = 3;
			sd[nofs][16] = 3;
			sd[nofs][17] = 0;
		}
		if (type == 3)
		{
			sd[nofs][2] = 12; sd[nofs][3] = 13;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = 11; sd[nofs][7] = 12;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 616;
			graphicsize[nofs] = 160;
			sd[nofs][14] = 0;
			sd[nofs][16] = 0;
			sd[nofs][17] = 0;
		}
		if (type == 4)
		{
			powerupflag = 1;
			sd[nofs][2] = sd[nofs][3] = 12;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = sd[nofs][7] = 11;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 1888;
			graphicsize[nofs] = 148;
			sd[nofs][14] = 3;
			sd[nofs][16] = 4;
			sd[nofs][17] = 0;

		}
		if (type == 5)
		{
			powerupflag = 1;
			sd[nofs][2] = sd[nofs][3] = 12;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = sd[nofs][7] = 11;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 2628;
			graphicsize[nofs] = 148;
			sd[nofs][14] = 3;
			sd[nofs][16] = 4;
			sd[nofs][17] = 0;
		}
		if (type == 6)
		{
			powerupflag = 1;
			sd[nofs][2] = sd[nofs][3] = 14;
			sd[nofs][4] = sd[nofs][5] = 1;
			sd[nofs][6] = sd[nofs][7] = 12;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 3368;
			graphicsize[nofs] = 200;
			sd[nofs][14] = 2;
			sd[nofs][16] = 6;
			sd[nofs][17] = 0;
		}
		if (type == 7)
		{
			powerupflag = 1;
			sd[nofs][2] = sd[nofs][3] = 12;
			sd[nofs][4] = sd[nofs][5] = 1;
			sd[nofs][6] = sd[nofs][7] = 10;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 4768;
			graphicsize[nofs] = 148;
			sd[nofs][14] = 2;
			sd[nofs][16] = 7;
			sd[nofs][17] = 0;
		}
		if (type == 20)
		{
			sd[nofs][2] = 12; sd[nofs][3] = 10;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = 11; sd[nofs][7] = 9;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 776;
			graphicsize[nofs] = 124;
			sd[nofs][14] = 3;
			sd[nofs][16] = 2;
			sd[nofs][17] = 0;
		}
		if (type == 21)
		{
			sd[nofs][2] = 12; sd[nofs][3] = 12;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = 11; sd[nofs][7] = 11;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 1148;
			graphicsize[nofs] = 148;
			sd[nofs][14] = 3;
			sd[nofs][16] = 4;
			sd[nofs][17] = 0;
		}
		if (type == 22)
		{
			sd[nofs][2] = sd[nofs][3] = 12;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = sd[nofs][7] = 11;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 5952;
			graphicsize[nofs] = 148;
			sd[nofs][14] = 3;
			sd[nofs][16] = 5;
			sd[nofs][17] = 0;

		}
		if (type == 23)
		{
			sd[nofs][2] = sd[nofs][3] = 20;
			sd[nofs][4] = sd[nofs][5] = 2;
			sd[nofs][6] = sd[nofs][7] = 17;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + 6840;
			graphicsize[nofs] = 404;
			sd[nofs][14] = sd[nofs][16] = sd[nofs][17] = 0;
		}
		if (type == 24)
		{
			sd[nofs][2] = sd[nofs][3] = 8;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = sd[nofs][7] = 7;
			graphic[nofs] = graphic2[nofs] = var88[2];
			graphicsize[nofs] = 68;
			sd[nofs][14] = sd[nofs][16] = sd[nofs][17] = 0;
		}
		if (type == 25)
		{
			sd[nofs][2] = 10;
			sd[nofs][3] = 13;
			sd[nofs][4] = sd[nofs][5] = 0;
			sd[nofs][6] = 9;
			sd[nofs][7] = 12;
			graphic[nofs] = graphic2[nofs] = spritebuffer + extraanimoffset + random(4) * 134 + 7244;
			graphicsize[nofs] = 134;
			sd[nofs][14] = sd[nofs][16] = sd[nofs][17] = 0;
		}

		nofs++;
	}
}

// lines 2856-2939
void extrapickup(char num)
{
	char count2;

	if (extrapickupsound == 0 && effect == 0)
	{
		transferfromXMS(10000, voiceXMShandle, extrasound1[sd[num][18]], extrasound2[sd[num][18]], soundbufferb);
		soundplay_at(sd[num][9] + (sd[num][2] >> 1), 4, 1, 0, 999, 1);  // PORT: stereo
		extrapickupsound = 1;
	}
	if (sd[num][18] < 4)
	{
		ammo[sd[num][18]] += 160;
		if (ammo[sd[num][18]] > 1584) ammo[sd[num][18]] = 1584;
		if (weapon[sd[num][18]] == 0)
		{
			weapon[sd[num][18]] = 1;
			playerfiringconfig = sd[num][18];
		}
	}
	if (sd[num][18] == 4)
	{
		powerupcounter = 600;
		nextpowerup = 1;
		powerupflag = 0;
	}
	if (sd[num][18] == 5)
	{
		powerupcounter = 600;
		nextpowerup = 2;
		powerupflag = 0;
	}
	if (sd[num][18] == 6)
	{
		powerupcounter = 600;
		nextpowerup = 3;
		powerupflag = 0;
	}
	if (sd[num][18] == 7)
	{
		powerupcounter = 600;
		nextpowerup = 4;
		powerupflag = 0;
	}
	if (sd[num][18] == 20)
	{
		if (difficulty < 2)
		{
			if (++health > 10) health = 10;
		}
		else
		{
			if (++health > 6) health = 6;
		}
	}
	if (sd[num][18] == 21)
		if (++lives > 9) lives = 9;

	if (sd[num][18] == 22)
		if (++bombs > 9) bombs = 9;

	if (sd[num][18] == 23)
		if (effect == 0)
		{
			effect = 2;
			fxcounter = 0;
			sys_event(SYS_EV_NUKE, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), 0);  // PORT: effects
			for (count2 = 2; count2 < nofs; count2++)
				if (sd[count2][49] == 1 || sd[count2][1] == 2 || sd[count2][1] == 5)
				{
					sd[count2][43] -= 6;
					if (sd[count2][43] <= 0)
					{
						scoremax += sd[count2][44];
						blowup(count2, 0);
					}
				}
		}

	if (sd[num][18] == 24)
	{
		initexplo32(sd[0][9] - 11, sd[0][10] - 11);
		supermario = 1;
		transferfromXMS(9888, player2XMShandle, 0, 0, spritebuffer);
		sd[0][2] = sd[0][3] = 30;
		sd[0][4] = sd[0][5] = 4;
		sd[0][6] = sd[0][7] = 25;
		sd[0][9] -= 6; sd[0][10] -= 6;
		health = 10;
		mariorotation = rotation;
	}

	if (sd[num][18] == 25)
		scoremax += 100;
}

// lines 2941-2975
char checkplayerwall(void)
{
	i16 count, x1, x2, y1, y2, a1, a2, b1, b2;

	a1 = sd[0][9] + sd[0][4];
	b1 = sd[0][10] + sd[0][5];
	a2 = sd[0][9] + sd[0][6];
	b2 = sd[0][10] + sd[0][7];
	for (count = 0; count < nofwalls; count++)
	{
		x1 = wall[count][0];
		y1 = wall[count][1];
		x2 = wall[count][2];
		y2 = wall[count][3];

		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
		    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
			return 1;
	}
	for (count = 0; count < nofwater; count++)
	{
		x1 = water[count][0];
		y1 = water[count][1];
		x2 = water[count][2];
		y2 = water[count][3];

		if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
		    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
			return 1;
	}
	return 0;
}
