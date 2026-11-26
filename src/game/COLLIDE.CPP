// COLLIDE.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Functions are in original source order; each one is marked with its
// original line range and whether it byte-matches.

#include "compat.h"
#include "CARNAGE.H"

// lines 38-98
void playercollision(void)
{
	i16 x1, x2, y1, y2, a1, a2, b1, b2;
	char count;

	if (player_dying == 0)
	{
		x1 = sd[0][9] + sd[0][4];
		y1 = sd[0][10] + sd[0][5];
		x2 = sd[0][9] + sd[0][6];
		y2 = sd[0][10] + sd[0][7];
		for (count = 1; count < nofs; count++)
		{
			if (sd[count][48] != 0)
			{
				a1 = sd[count][9] + sd[count][4];
				b1 = sd[count][10] + sd[count][5];
				a2 = sd[count][9] + sd[count][6];
				b2 = sd[count][10] + sd[count][7];
				if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
				    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
				{
					if (sd[count][48] == 1)
					{
						if (!sys_cheat(CHEAT_GOD)) health -= sd[count][43];  // PORT: cheats
						sys_event(SYS_EV_HURT, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), sd[count][43]);  // PORT: effects
						blitz_red = 63;
						blitz_blue = blitz_green = 0;
						if (effect == 0) soundplay_at(sd[0][9] + (sd[0][2] >> 1), 4, 0, sound_ouhoffset, 800, 1);  // PORT: stereo
						if (health <= 0)
						{


							playerdeath();
						}

						if ((sd[count][43] -= 8) < 1)
						{
							if (sd[count][1] == 7 && sd[count][25] == 1)
							{
								sd[count][43] = 1;
								if (random(3)) health++;
							}
							else
							{
								blowup(count, 0);
								scoremax += sd[count][44];
							}
						}
					}
					else
					{
						sd[count][8] = 1;
						extrapickup(count);
					}
				}
			}
		}
	}
}

// lines 99-187
void pshotcollision(void)
{
	i16 x1, x2, y1, y2, a1, a2, b1, b2;
	char count, count2, hitflag;

	for (count2 = 0; count2 < nofpshot; count2++)
	{
		hitflag = 0;
		x1 = pshot[count2][9] + pshot[count2][4];
		y1 = pshot[count2][10] + pshot[count2][5];
		x2 = pshot[count2][9] + pshot[count2][6];
		y2 = pshot[count2][10] + pshot[count2][7];
		for (count = 1; count < nofs; count++)
		{
			a1 = sd[count][9] + sd[count][4];
			b1 = sd[count][10] + sd[count][5];
			a2 = sd[count][9] + sd[count][6];
			b2 = sd[count][10] + sd[count][7];
			if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
			    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
			{
				if (sd[count][47] == 1)
				{
					if (pshot[count2][1] == 6)
					{
						if (playershotgraphic2[count2] == spritebuffer + bomboffset)
						{
							sys_event(SYS_EV_EXPLODE, pshot[count2][9] + 3, pshot[count2][10] + 3, 32 | 256);  // PORT: effects (256: from the scatter bomb)
							soundplay(3, 0, sound_explo2offset, 500, 1);
							playershotgraphic2[count2] = playershotgraphic[count2] = spritebuffer + explo32offset;
							pshot[count2][2] = pshot[count2][3] = 40;
							pshot[count2][4] = pshot[count2][5] = 0;
							pshot[count2][6] = pshot[count2][7] = 39;
							pshot[count2][9] -= 17;
							pshot[count2][10] -= 17;
						}
					}
					else { pshot[count2][8] = 1; hitflag = 1; }
				}
				if (sd[count][49] == 1 || ((sd[count][1] == 2 || sd[count][1] == 5) && playerfiringconfig == 3))
				{
					hitflag = 1;
					if (sd[count][45] == 99 || (dstage == 6 && currentroom == 15) || (dstage == 3 && currentroom == 23))
					{
						blitz_blue = blitz_red = blitz_green = 63;
						if (effect != 3)
							initexplo10(pshot[count2][9] + random(20) - 10, pshot[count2][10] + random(20) - 10);
						if (effect == 0) soundplay_at(sd[0][9] + (sd[0][2] >> 1), 4, 0, sound_yehaoffset, 500, 1);  // PORT: stereo
					}
					if (sd[count][45] == 99 && pshot[count2][1] == 6)
					{
						if (random(2) == 0) sd[count][43]--;
					}
					else
					{
						sd[count][43] -= damage[pshot[count2][1]];
					}
					if (sd[count][43] <= 0 && effect != 3)
					{
						scoremax += sd[count][44];
						if (pshot[count2][1] == 2 || pshot[count2][1] == 5) blowup(count, 1);
						else if (pshot[count2][1] == 3) blowup(count, 2);
						else blowup(count, 0);
					}
					else if (pshot[count2][1] == 3 && sd[count][1] == 12 && sd[count][38] == 0)
					{
						initfire(count, sd[count][9] + ((16 - sd[count][2]) >> 1), sd[count][10] + ((12 - sd[count][3]) >> 1));
						soundplay_at(sd[count][9] + (sd[count][2] >> 1), 3, 0, sound_knisteroffset, 750, 0);  // PORT: stereo
					}
				}
				if (hitflag == 1)
				{
					sys_event(SYS_EV_HIT, pshot[count2][9] + ((pshot[count2][4] + pshot[count2][6]) >> 1),
						pshot[count2][10] + ((pshot[count2][5] + pshot[count2][7]) >> 1), sd[count][45]);  // PORT: effects (value: how it blows up, 25 = blood)
					// enemies that take damage; not explosions, shots, the spawn tunnels, or the wall turrets (their sprites carry a piece of the wall)
					if (sd[count][49] == 1 && sd[count][1] > 5 && sd[count][1] != 10 && sd[count][1] != 20 && sd[count][1] != 22)
						sys_hit_flash(count);  // PORT: effects, hit flash
					count = nofs;
				}
			}
		}
	}
}

// lines 189-219
void wallcollision(void)
{
	i16 x1, x2, y1, y2, a1, a2, b1, b2;
	char count, count2;

	for (count2 = 0; count2 < nofwalls; count2++)
	{
		x1 = wall[count2][0];
		y1 = wall[count2][1];
		x2 = wall[count2][2];
		y2 = wall[count2][3];
		for (count = 1; count < nofs; count++)
		{
			if (sd[count][46] == 1 && sd[count][39] == 0)
			{
				a1 = sd[count][9] + sd[count][4];
				b1 = sd[count][10] + sd[count][5];
				a2 = sd[count][9] + sd[count][6];
				b2 = sd[count][10] + sd[count][7];
				if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
				    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
				{
					blowup(count, 0);
				}
			}
		}
	}
}

// lines 220-258
void pshotwallcollision(void)
{
	i16 x1, x2, y1, y2, a1, a2, b1, b2;
	char count, count2;

	for (count2 = 0; count2 < nofwalls; count2++)
	{
		x1 = wall[count2][0];
		y1 = wall[count2][1];
		x2 = wall[count2][2];
		y2 = wall[count2][3];
		for (count = 0; count < nofpshot; count++)
		{
			a1 = pshot[count][9] + pshot[count][4];
			b1 = pshot[count][10] + pshot[count][5];
			a2 = pshot[count][9] + pshot[count][6];
			b2 = pshot[count][10] + pshot[count][7];
			if (((x1 >= a1 && x1 <= a2) || (x2 >= a1 && x2 <= a2) || (x1 <= a1 && x2 >= a2)) &&
			    ((y1 >= b1 && y1 <= b2) || (y2 >= b1 && y2 <= b2) || (y1 <= b1 && y2 >= b2)))
			{
				if (pshot[count][1] != 6)
				{
					if (pshot[count][8] == 0)  // PORT: effects, wall marks
						sys_event(SYS_EV_WALLHIT, sys_clamp((a1 + a2) >> 1, x1 + 1, x2 - 1), sys_clamp((b1 + b2) >> 1, y1 + 1, y2 - 1), pshot[count][1]);
					pshot[count][8] = 1;
				}
				else if (playershotgraphic2[count] == spritebuffer + bomboffset)
				{
					sys_event(SYS_EV_EXPLODE, pshot[count][9] + 3, pshot[count][10] + 3, 32 | 256);  // PORT: effects (256: from the scatter bomb)
					soundplay(3, 0, sound_explo2offset, 500, 1);

					playershotgraphic2[count] = playershotgraphic[count] = spritebuffer + explo32offset;
					pshot[count][2] = pshot[count][3] = 40;
					pshot[count][4] = pshot[count][5] = 0;
					pshot[count][6] = pshot[count][7] = 39;
					pshot[count][9] -= 17;
					pshot[count][10] -= 17;
				}
			}
		}
	}
}

// lines 260-264
void boundscheck(char num)
{
	if (sd[num][9] < -50 || sd[num][9] > 350 || sd[num][10] < -50 || sd[num][10] > 222)
		sd[num][8] = 1;
}

// lines 266-288
void removesprite(char num)
{
	char count2;
	char count;

	for (count = num + 1; count < nofs; count++)
	{
		graphic[count - 1] = graphic[count];
		graphic2[count - 1] = graphic2[count];
		graphicsize[count - 1] = graphicsize[count];
		for (count2 = 0; count2 < 50; count2++)
			sd[count - 1][count2] = sd[count][count2];
	}
	nofs--;
	for (count = 0; count < 50; count++)
		sd[nofs][count] = 0;
	for (count = 1; count < nofs; count++)
		if (sd[count][38] > num) sd[count][38]--;
}

// lines 289-306
void removepshot(char num)
{
	char count2;
	char count;

	for (count = num + 1; count < nofpshot; count++)
	{
		for (count2 = 0; count2 < 50; count2++)
			pshot[count - 1][count2] = pshot[count][count2];
		playershotgraphic[count - 1] = playershotgraphic[count];
		playershotgraphic2[count - 1] = playershotgraphic2[count];
	}
	nofpshot--;
	for (count = 0; count < 50; count++)
		pshot[nofpshot][count] = 0;
}

// lines 307-309
void pshotblowup(char count)
{
	pshot[count][8] = 1;
}

// lines 310-407
void blowup(char count, char type)
{
	i16 extra;
	char count2, extra2;

	sys_event(SYS_EV_KILL, sd[count][9] + (sd[count][2] >> 1), sd[count][10] + (sd[count][3] >> 1),
		sd[count][45] | (sd[count][2] << 8) | ((i32)sd[count][44] << 16));  // PORT: effects (how it blows up, its width, its points)
	if (sd[count][38] != 0) sd[sd[count][38]][8] = 1;

	if (sd[count][42] != 0)
		bkgsprite(graphic2[count] + sd[count][42] * graphicsize[count], sd[count][9], sd[count][10], 192);
	if (sd[count][1] > 5 && sd[count][45] != 99)
	{
		if (dstage == 1 || dstage == 5) extra = random(700) + 400;
		else extra = random(1100);
		extra2 = 0;
		if (extra > 1085) extra2 = 23;

		else if (extra > 1000) extra2 = 25;
		else if (extra > 950) extra2 = 2;
		else if (extra > 900) extra2 = 3;
		else if (extra > 860) extra2 = 4;
		else if (extra > 835) extra2 = 5;
		else if (extra > 825) extra2 = 6;
		else if (extra > 800) extra2 = 7;
		else if (extra > 780) extra2 = 20;
		else if (extra > 777) extra2 = 21;
		else if (extra > 760) extra2 = 22;

		if (extra2 > 3 && extra2 < 8 && powerupflag == 1) extra2 = 0;
		if (extra2 > 0) initextra(sd[count][9], sd[count][10], extra2);
	}

	if (sd[count][1] == 14)
	{
		do {
			sd[count + 1][11] = (random(3) - 1) * 8;
			sd[count + 1][12] = (random(3) - 1) * 8;
		} while (sd[count + 1][11] == 0 && sd[count + 1][12] == 0);
		sd[count + 1][14] = 2;
		sd[count + 1][15] = 0;
		sd[count + 1][16] = 2;
		sd[count + 1][17] = 0;
	}


	if (sd[count][1] == 17)
	{
		initlilspinner(sd[count][9] + 4, sd[count][10] + 4, -50, -50);
		initlilspinner(sd[count][9] + 4, sd[count][10] + 4, 50, -50);
		initlilspinner(sd[count][9] + 4, sd[count][10] + 4, 50, 50);
		initlilspinner(sd[count][9] + 4, sd[count][10] + 4, -50, 50);
	}

	if (sd[count][1] == 16)
	{

		if (sd[count + 1][1] == 15) blowup(count + 1, 0);

		if (sd[count][11] == 0)
		{
			bkgsprite(graphic2[count] + graphicsize[count] * 8, sd[count][9] - 1, sd[count][10] - 14, 192);
			erasesprite(sd[count][9] - 1, sd[count][10] - 14, 38, 54, 192, 0);
		}
		else if (sd[count][11] == 2)
		{
			bkgsprite(graphic2[count] + graphicsize[count] * 6, sd[count][9] - 1, sd[count][10] - 14, 192);
			erasesprite(sd[count][9] - 1, sd[count][10] - 14, 38, 54, 192, 0);
		}
		else if (sd[count][11] == 1)
		{
			bkgsprite(graphic2[count] + graphicsize[count] * 9, sd[count][9] - 14, sd[count][10] - 1, 192);
			erasesprite(sd[count][9] - 14, sd[count][10] - 1, 54, 38, 192, 0);
		}
		else if (sd[count][11] == 3)
		{
			bkgsprite(graphic2[count] + graphicsize[count] * 7, sd[count][9] - 14, sd[count][10] - 1, 192);
			erasesprite(sd[count][9] - 14, sd[count][10] - 1, 54, 38, 192, 0);
		}
	}


	if (sd[count][40] == 1 && type == 1)
	{
		splitterblowup(count);
	}
	else if (type == 2 && sd[count][1] == 12)
	{


		burnblowup(sd[count][9] + ((sd[count][2] - 16) >> 1), sd[count][10] + ((sd[count][3] - 12) >> 1));
		sd[count][8] = 1;

	}
	else
	{

		if (sd[count][45] == 33) { sd[count + 1][8] = 1; blowup32(count); }

		if (sd[count][45] == 32) blowup32(count);
		if (sd[count][45] == 25) blowupblood(count);
		if (sd[count][45] == 16) blowup16(count);
		if (sd[count][45] == 4) blowup4(count);
		if (sd[count][45] == 99 && effect != 4 && effect != 3)
		{
			effect = 4; fxcounter = 100;

			for (count2 = 1; count2 < nofs; count2++)
				if (sd[count2][48] != 2) sd[count2][48] = 0;
		}
		if (sd[count][45] == 100) trainblowup(count);
	}
}

// lines 408-422
void splitterblowup(char num)
{
	blitz_red = 63;
	blitz_green = 63;
	blitz_blue = 63;
	soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_splitteroffset, 500, 1);  // PORT: stereo
	sd[num][0] = 3;
	sd[num][1] = 4;
	sd[num][11] = 0;
	sd[num][12] = 2;
	sd[num][46] = 0;
	sd[num][47] = 0;
	sd[num][48] = 0;
	sd[num][49] = 0;
}

// lines 423-447
void burnblowup(i16 x, i16 y)
{
	graphic[nofs] = graphic2[nofs] = spritebuffer + flameoffset;
	graphicsize[nofs] = 196;
	soundplay_at(x, 3, 0, sound_knisteroffset, 750, 4);  // PORT: stereo
	sd[nofs][0] = 9;
	sd[nofs][1] = 3;
	sd[nofs][2] = 12; sd[nofs][3] = 16;
	sd[nofs][9] = x;
	sd[nofs][10] = y;
	sd[nofs][11] = 0;
	sd[nofs][12] = 2;
	sd[nofs][13] = 0;
	sd[nofs][14] = 5;
	sd[nofs][15] = 196;
	sd[nofs][16] = 0;
	sd[nofs][46] = 0;
	sd[nofs][47] = 0;
	sd[nofs][48] = 0;
	sd[nofs][49] = 0;
	sd[nofs][22] = 1;
	nofs++;
}

// lines 448-452
void blowup4(char num)
{
	sd[num][8] = 1;
}

// lines 453-476
void blowup16(char num)
{
	soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo1offset, 500, 1);  // PORT: stereo
	sd[num][9] += (sd[num][2] - 20) / 2;
	sd[num][10] += (sd[num][3] - 20) / 2;
	graphic2[num] = graphic[num] = spritebuffer + explooffset;
	graphicsize[num] = 404;
	sd[num][2] = sd[num][3] = 20;
	sd[num][0] = 8;
	sd[num][1] = 3;
	sd[num][11] = 0;
	sd[num][12] = 2;
	sd[num][13] = 0;
	sd[num][14] = 9;
	sd[num][15] = 404;
	sd[num][16] = 0;
	sd[num][46] = 0;
	sd[num][47] = 0;
	sd[num][48] = 0;
	sd[num][49] = 0;
	sd[num][22] = 0;
}

// lines 477-502
void blowupblood(char num)
{
	char a;

	a = random(3);
	if (a == 0) soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_screamboffset, 500, 1);  // PORT: stereo
	else soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_screamaoffset, 500, 1);  // PORT: stereo

	sd[num][9] += (sd[num][2] - 32) / 2;
	sd[num][10] += (sd[num][3] - 32) / 2;
	graphic2[num] = graphic[num] = spritebuffer + bloodexplooffset;
	graphicsize[num] = 1028;
	sd[num][2] = sd[num][3] = 32;
	sd[num][0] = 8;

	sd[num][1] = 3;
	sd[num][11] = 0;
	sd[num][12] = 2;
	sd[num][13] = 0;
	sd[num][14] = 3;
	sd[num][15] = 1028;
	sd[num][16] = 0;
	sd[num][46] = 0;
	sd[num][47] = 0;
	sd[num][48] = 0;
	sd[num][49] = 0;
	sd[num][22] = 0;
}

// lines 503-526
void blowup32(char num)
{
	soundplay_at(sd[num][9] + (sd[num][2] >> 1), 3, 0, sound_explo2offset, 500, 1);  // PORT: stereo
	sd[num][9] += (sd[num][2] - 40) / 2;
	sd[num][10] += (sd[num][3] - 40) / 2;
	graphic2[num] = graphic[num] = spritebuffer + explo32offset;
	graphicsize[num] = 1604;
	sd[num][2] = sd[num][3] = 40;
	sd[num][0] = 8;
	sd[num][1] = 3;
	sd[num][11] = 0;
	sd[num][12] = 2;
	sd[num][13] = 0;
	sd[num][14] = 7;
	sd[num][15] = 1604;
	sd[num][16] = 0;
	sd[num][46] = 0;
	sd[num][47] = 0;
	sd[num][48] = 0;
	sd[num][49] = 0;
	sd[num][22] = 0;
}

// lines 527-532
void trainblowup(char num)
{
	initexplo32(sd[num][9] - 9, sd[num][10]);
	initexplo32(sd[num][9] - 9, sd[num][10] + 44);
	blowup32(num);
}

// lines 533-563
void blowupscatter3290(char num)
{
	graphic2[num] = graphic[num] = spritebuffer + explooffset;
	graphicsize[num] = 404;
	sd[num][0] = 8;
	sd[num][1] = 3;
	sd[num][2] = sd[num][3] = 20;
	sd[num][21] = sd[num][9];
	sd[num][22] = sd[num][10];
	sd[num][9] += (sd[num][2] - 20) >> 1;
	sd[num][10] += (sd[num][3] - 20) >> 1;
	sd[num][11] = 0;
	sd[num][12] = 1;
	sd[num][13] = 0;
	sd[num][14] = 7;
	sd[num][15] = 404;
	sd[num][16] = 1;
	sd[num][17] = 3;
	sd[num][18] = 0;
	sd[num][19] = 13;
	sd[num][20] = 0;


	sd[num][46] = 0;
	sd[num][47] = 0;
	sd[num][48] = 0;
	sd[num][49] = 0;
	sd[num][22] = 0;
}

// lines 564-587
void initexplo16(i16 x, i16 y)
{
	sys_event(SYS_EV_EXPLODE, x + 10, y + 10, 16);  // PORT: effects
	if (nofs < 30)
	{
		graphic2[nofs] = graphic[nofs] = spritebuffer + explooffset;
		graphicsize[nofs] = 404;
		sd[nofs][0] = 8;
		sd[nofs][1] = 3;
		sd[nofs][2] = sd[nofs][3] = 20;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 2;
		sd[nofs][13] = 0;
		sd[nofs][14] = 7;
		sd[nofs][15] = 404;
		sd[nofs][16] = 0;
		sd[nofs][46] = 0;
		sd[nofs][47] = 0;
		sd[nofs][48] = 0;
		sd[nofs][49] = 0;
		sd[nofs][22] = 0;
		nofs++;
	}
}

// lines 589-612
void initexplo32(i16 x, i16 y)
{
	sys_event(SYS_EV_EXPLODE, x + 20, y + 20, 32);  // PORT: effects
	if (nofs < 32)
	{
		graphic2[nofs] = graphic[nofs] = spritebuffer + explo32offset;
		graphicsize[nofs] = 1604;
		sd[nofs][0] = 8;
		sd[nofs][1] = 3;
		sd[nofs][2] = sd[nofs][3] = 40;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 2;
		sd[nofs][13] = 0;
		sd[nofs][14] = 6;
		sd[nofs][15] = 1604;
		sd[nofs][16] = 0;
		sd[nofs][46] = 0;
		sd[nofs][47] = 0;
		sd[nofs][48] = 0;
		sd[nofs][49] = 0;
		sd[nofs][22] = 0;
		nofs++;
	}
}

// lines 613-636
void initbloodexplo(i16 x, i16 y)
{
	sys_event(SYS_EV_BLOOD, x + 16, y + 16, 32);  // PORT: effects
	if (nofs < 32)
	{
		graphic2[nofs] = graphic[nofs] = spritebuffer + bloodexplooffset;
		graphicsize[nofs] = 1028;
		sd[nofs][0] = 8;
		sd[nofs][1] = 3;
		sd[nofs][2] = sd[nofs][3] = 32;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 2;
		sd[nofs][13] = 0;
		sd[nofs][14] = 3;
		sd[nofs][15] = 1028;
		sd[nofs][16] = 0;
		sd[nofs][46] = 0;
		sd[nofs][47] = 0;
		sd[nofs][48] = 0;
		sd[nofs][49] = 0;
		sd[nofs][22] = 0;
		nofs++;
	}
}

// lines 637-660
void initexplo10(i16 x, i16 y)
{
	sys_event(SYS_EV_EXPLODE, x + 5, y + 5, 10);  // PORT: effects
	if (nofs < 20)
	{
		graphic2[nofs] = graphic[nofs] = aufexplo[0];
		graphicsize[nofs] = 104;
		sd[nofs][0] = 8;
		sd[nofs][1] = 3;
		sd[nofs][2] = sd[nofs][3] = 10;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 2;
		sd[nofs][13] = 0;
		sd[nofs][14] = 3;
		sd[nofs][15] = 104;
		sd[nofs][16] = 0;
		sd[nofs][46] = 0;
		sd[nofs][47] = 0;
		sd[nofs][48] = 0;
		sd[nofs][49] = 0;
		sd[nofs][22] = 0;
		nofs++;
	}
}

// lines 661-687
void initlilspinner(i16 x, i16 y, i16 dx, i16 dy)
{
	if (nofs < 20)
	{
		graphic[nofs] = graphic2[nofs] = spritebuffer + lilspinneroffset;
		graphicsize[nofs] = 68;
		sd[nofs][0] = 2;
		sd[nofs][1] = 12;
		sd[nofs][2] = sd[nofs][3] = 8;
		sd[nofs][4] = sd[nofs][5] = 1;
		sd[nofs][6] = sd[nofs][7] = 6;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = dx;
		sd[nofs][12] = dy;
		sd[nofs][13] = x * 16;
		sd[nofs][14] = y * 16;
		sd[nofs][15] = 1;
		sd[nofs][16] = 0;
		sd[nofs][17] = 2;
		sd[nofs][20] = 3;
		sd[nofs][40] = 1;
		sd[nofs][43] = 1;
		sd[nofs][44] = 50;
		sd[nofs][45] = 16;
		sd[nofs][46] = sd[nofs][47] = sd[nofs][48] = sd[nofs][49] = 1;
		nofs++;
	}
}

// lines 688-714
void initfire(i16 num, i16 x, i16 y)
{
	if (nofs < 25)
	{
		graphic[nofs] = graphic2[nofs] = spritebuffer + flameoffset;
		graphicsize[nofs] = 196;
		sd[nofs][0] = 9;
		sd[nofs][1] = 7;
		sd[nofs][2] = 12;
		sd[nofs][3] = 16;
		sd[nofs][9] = x;
		sd[nofs][10] = y;
		sd[nofs][11] = 0;
		sd[nofs][12] = 0;
		sd[nofs][13] = 0;
		sd[nofs][14] = 2;
		sd[nofs][15] = 0;
		sd[nofs][16] = 3;
		sd[nofs][17] = 0;
		sd[nofs][18] = 0;
		sd[nofs][40] = 1;
		sd[nofs][45] = 16;



		sd[num][38] = nofs;
		nofs++;
	}
}
