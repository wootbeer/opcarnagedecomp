// SOUND.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Sound effects and streamed music through the DiamondWare Sound ToolKit.

#include "compat.h"
#include "CARNAGE.H"
#include "DWS.H"

char soundhardware = 0;
char musicavailable = 0;
char musicon = 0;
char soundon = 0;
char far *soundbuffer = 0;
char far *musicbuffer = 0;
char far *soundbufferb = 0;
u16 sound_musicoffset[53][2] = {{0, 0}, {16000, 0}, {32000, 0}, {48000, 0}, {0, 1}, {16000, 1}, {32000, 1}, {48000, 1}, {0, 2}, {16000, 2}, {32000, 2}, {48000, 2}, {0, 3}, {16000, 3}, {32000, 3}, {48000, 3}, {0, 4}, {16000, 4}, {32000, 4}, {48000, 4}, {0, 5}, {16000, 5}, {32000, 5}, {48000, 5}, {0, 6}, {16000, 6}, {32000, 6}, {48000, 6}, {0, 7}, {16000, 7}, {32000, 7}, {48000, 7}, {0, 8}, {16000, 8}, {32000, 8}, {48000, 8}, {0, 9}, {16000, 9}, {32000, 9}, {48000, 9}, {0, 10}, {16000, 10}, {32000, 10}, {48000, 10}, {0, 11}, {16000, 11}, {32000, 11}, {48000, 11}, {0, 12}, {16000, 12}, {32000, 12}, {48000, 12}, {0, 13}};
u16 sound_explo1offset = 0;
u16 sound_splitteroffset = 5936;
u16 sound_plasma1offset = 10272;
u16 sound_plasma2offset = 11692;
u16 sound_eshotoffset = 14092;
u16 sound_chopperoffset = 20940;
u16 sound_dooroffset = 23372;
u16 sound_ouhoffset = 28812;
u16 sound_explo2offset = 30858;
u16 sound_gun1offset = 37388;
u16 sound_gun2offset = 38372;
u16 sound_flame1offset = 39460;
u16 sound_flame2offset = 41444;
u16 sound_flame3offset = 43332;
u16 sound_yehaoffset = 45060;
u16 sound_eshot2offset = 49620;
u16 sound_knisteroffset = 52118;
u16 sound_screamaoffset = 55766;
u16 sound_screamboffset = 58358;
u16 sound_walkeroffset = 61102;
u16 sound_rapidoffset = 12000;
u16 sound_flamerxoffset = 12644;
u16 sound_lightoffset = 13655;
u16 sound_wooshoffset = 0;
u16 sound_breatheoffset = 10512;
dws_DETECTOVERRIDES dov = {0};
dws_DETECTRESULTS dres = {0};
dws_IDEAL ideal = {0};
dws_DPLAY dplay1a = {0};
dws_DPLAY dplay1b = {0};
dws_DPLAY dplay2 = {0};
dws_DPLAY dplay3 = {0};
dws_DPLAY dplay4 = {0};
char currentloadedsong = 0;
char roommusic[200] = {0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 7, 7, 7, 7, 7, 7, 7, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 5, 5, 5, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
char neededmusic[10][15] = {{43, 44, 45, 46, 51, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 6, 7, 8, 13, 14, 15, 16, 22, 0, 0}, {37, 38, 39, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {30, 31, 32, 33, 34, 35, 36, 47, 48, 49, 50, 51, 52, 0, 0}, {2, 3, 4, 5, 6, 7, 8, 9, 10, 19, 20, 21, 0, 0, 0}, {21, 24, 25, 26, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {4, 5, 6, 7, 8, 21, 22, 23, 24, 25, 26, 27, 28, 41, 42}, {54, 55, 56, 57, 58, 59, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
char musicsequence[10][100] = {{1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 4, 3, 3, 3, 4, 2, 2, 3, 4, 2, 2, 3, 4, 5, 5, 5, 4, 5, 5, 5, 4, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 6, 5, 6, 5, 6, 5, 6, 7, 8, 7, 8, 7, 8, 7, 13, 7, 8, 7, 8, 7, 8, 7, 13, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 12, 7, 8, 7, 8, 7, 8, 7, 13, 7, 8, 7, 8, 7, 8, 7, 13, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {16, 16, 16, 16, 16, 16, 16, 17, 16, 16, 16, 17, 16, 16, 16, 18, 18, 18, 18, 18, 18, 18, 18, 18, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {11, 11, 11, 11, 12, 12, 12, 12, 1, 1, 1, 2, 1, 1, 1, 2, 3, 3, 3, 2, 3, 3, 3, 2, 5, 6, 5, 6, 5, 6, 5, 6, 4, 4, 4, 2, 4, 4, 4, 2, 5, 6, 5, 6, 5, 6, 5, 6, 10, 10, 10, 7, 10, 10, 10, 7, 10, 10, 10, 7, 10, 10, 10, 2, 8, 8, 8, 9, 8, 8, 8, 9, 13, 13, 13, 13, 13, 13, 13, 13, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 4, 5, 4, 5, 4, 5, 6, 7, 6, 7, 6, 7, 6, 12, 6, 7, 6, 7, 6, 7, 6, 12, 10, 11, 10, 11, 10, 11, 10, 12, 10, 11, 10, 11, 10, 11, 10, 12, 8, 9, 8, 9, 8, 9, 8, 9, -1, 23, 23, 23, 21, 23, 23, 23, 21, 23, 23, 23, 21, 24, 24, 24, 24, 25, 25, 25, 25, 26, 26, 26, 26, 26, 26, 26, 26, 25, 25, 25, 25, 26, 26, 26}, {2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 1, 5, 5, 5, 1, 4, 4, 4, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 5, 3, 3, 5, 5, 3, 3, 5, 1, 5, 5, 5, 1, 5, 5, 5, 1, -1, 24, 24, 24, 24, 24, 24, 24, 24, 25, 25, 25, 25, 25, 25, 25, 26, 25, 25, 25, 25, 26, 26, 26, 26, 27, 27, 27, 21, 27, 27, 27, 21, 26, 26, 26}, {13, 13, 13, 6, 13, 13, 13, 6, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 2, 3, 2, 3, 2, 3, 4, 5, 4, 5, 4, 5, 4, 7, 8, 8, 8, 6, 8, 8, 8, 6, 14, 14, 14, 6, 15, 15, 15, 6, 9, 9, 10, 10, 9, 9, 10, 10, 11, 11, 11, 11, 12, 12, 12, 7, -1, 24, 24, 25, 25, 24, 24, 25, 25, 26, 26, 26, 26, 27, 27, 27, 21, 29, 21, 29, 21, 29, 21, 29, 21, 28, 28, 28, 21, 28, 28, 28, 22, 28, 28, 28}, {1, 1, 1, 2, 1, 1, 1, 2, 4, 4, 4, 3, 4, 4, 4, 3, 1, 2, 1, 2, 1, 2, 1, 2, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, -1, 2, 3, 2, 3, 2, 3, 4, 5, 4, 5, 4, 5, 4, 7, 8, 8, 8, 6, 8, 8, 8, 6, 14, 14, 14, 6, 15, 15, 15, 6, 9, 9, 10, 10, 9, 9, 10, 10, 11, 11, 11, 11, 12, 12, 12, 7, 24, 24, 25, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
char endmusicsequence[20] = {1, 1, 1, 2, 2, 3, 3, 3, 3, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
char current_musicsequence = 0;
char musicplaying = 0;
char musicflag = 0;
char musicpageswitch = 0;

// lines 213-305: detect and start the sound card; returns 1 for 'No Sound'
i16 soundsetup(void)
{
	dov.baseport = manual_port;
	dov.digdma = manual_dma;
	dov.digirq = manual_irq;

	if (!dws_DetectHardWare(&dov, &dres))
	{
		cout << "\n\nAUTODETECT ERROR\n";
		cout << "\nPlease run SETUP.EXE and configure the correct parameters, for your";
		cout << "\nSoundcard, or run Carnage with the 'No Sound' option.";
		cout << "\nConsult your Soundboard manual for the correct settings.";
		cout << "\n'No Sound' is now selected.";
		return 1;
	}

	cout << "\nDiagnosed Sound Parameters:";

	if ((dres.capability & 1) || (dres.baseport != 0x388 && dres.baseport != 0xFFFF))
	{
		if (dres.mixtyp > 1)
			cout << "  Mixer. ";
		else
			cout << "  Software Mixer. ";

		cout << "\nPort: " << dres.baseport << " (dec). ";

		if (dres.capability & 2)
		{
			cout << "IRQ: " << dres.digirq << ". DMA: " << dres.digdma;
		}
		else
		{
			if (dres.baseport != 0x388 && dres.baseport != 0xFFFF)
			{
				cout << "\n\nYour Soundcard hardware supports digitized sound playback";
				cout << "\nbut the autodetect couldn't find the DMA channel and/or IRQ level.";
				cout << "\nPlease run SETUP.EXE and configure the correct parameters, for your";
				cout << "\nSoundcard, or run Carnage with the 'No Sound' option.";
				cout << "\nConsult your Soundboard manual for the correct settings.";
				cout << "\n'No Sound' is now selected.";
				return 1;
			}
			else
			{
				cout << "\nSupport for digitized playback not found.";
			}
		}
	}
	else
	{
		cout << "\nNo sound hardware detected. 'No Sound' Selected.";
		return 1;
	}

	ideal.musictyp = 1;
	ideal.digtyp = 8;
	ideal.digrate = 8000;
	ideal.dignvoices = 4;
	ideal.dignchan = 1;
	dws_Init(&dres, &ideal);

	dws_DSetRate(8000);

	return 0;
}

// lines 306-314
void soundshutdown(void)
{
	if (soundhardware == 1)
	{
		cout << "Shutting down Sound...";
		dws_DClear();
		dws_Kill();
	}
}

// lines 315-386: play a sound on one of the four channels. page 0 = soundbuffer,
// otherwise soundbufferb; offset into that buffer, count = times to play.
void soundplay(char channel, char page, u16 offset, i16 priority, i16 count)
{
	u16 status;

	if (soundhardware == 1 && soundon == 1 && demomode == 0)
	{
		if (channel == 1)
		{
			do ; while (!dws_DSoundStatus(dplay1a.soundnum, &status));
			if (status != 0)
				dws_DDiscard(dplay1a.soundnum);

			if (page == 0) dplay1a.snd = soundbuffer + offset;
			else dplay1a.snd = soundbufferb + offset;
			dplay1a.count = count;
			dplay1a.priority = priority;
			dplay1a.presnd = 0;
			dws_DPlay(&dplay1a);
		}
		else if (channel == 2)
		{
			do ; while (!dws_DSoundStatus(dplay2.soundnum, &status));
			if (status != 0)
				dws_DDiscard(dplay2.soundnum);

			if (page == 0) dplay2.snd = soundbuffer + offset;
			else dplay2.snd = soundbufferb + offset;
			dplay2.count = count;
			dplay2.priority = priority;
			dplay2.presnd = 0;
			dws_DPlay(&dplay2);
		}
		else if (channel == 3)
		{
			do ; while (!dws_DSoundStatus(dplay3.soundnum, &status));
			if (status != 0)
				sys_sound_replaced(dplay3.soundnum);  // PORT: More voices

			if (page == 0) dplay3.snd = soundbuffer + offset;
			else dplay3.snd = soundbufferb + offset;
			dplay3.count = count;
			dplay3.priority = priority;
			dplay3.presnd = 0;
			dws_DPlay(&dplay3);
		}
		else if (channel == 4)
		{
			do ; while (!dws_DSoundStatus(dplay4.soundnum, &status));
			if (status != 0)
				sys_sound_replaced(dplay4.soundnum);  // PORT: More voices

			if (page == 0) dplay4.snd = soundbuffer + offset;
			else dplay4.snd = soundbufferb + offset;
			dplay4.count = count;
			dplay4.priority = priority;
			dplay4.presnd = 0;
			dws_DPlay(&dplay4);
		}
	}
}

// lines 387-393
void soundstop(void)
{
	if (soundhardware == 1)
	{
		dws_DClear();
		musicplaying = 0;
	}
}

// lines 395-418: start song num (2 = the current room's song); the song is
// streamed from XMS in two 16000-byte halves of musicbuffer
void musicstart(char num)
{
	if (soundhardware == 1 && musicavailable == 1 && musicon == 1)
	{
		current_musicsequence = 0;
		musicpageswitch = 0;
		if (demomode == 1) num = 1;

		if (num == 2)
			num = roommusic[(dstage - 1) * 25 + currentroom] + 1;

		// The arguments are evaluated right to left, so the low word comes from
		// the chunk after the one whose high word is used (as in the original).
		{	// PORT: Borland evaluated these arguments right to left; keep that order
			u16 hi = *(sound_musicoffset[musicsequence[num - 1][current_musicsequence++] - 1] + 1);
			u16 lo = sound_musicoffset[musicsequence[num - 1][current_musicsequence] - 1][0];
			transferfromXMS(16000, music1XMShandle, lo, hi, musicbuffer);
		}
		{	// PORT: Borland evaluated these arguments right to left; keep that order
			u16 hi = *(sound_musicoffset[musicsequence[num - 1][current_musicsequence++] - 1] + 1);
			u16 lo = sound_musicoffset[musicsequence[num - 1][current_musicsequence] - 1][0];
			transferfromXMS(16000, music1XMShandle, lo, hi, musicbuffer + 16000);
		}

		dplay1a.snd = musicbuffer;
		dplay1a.count = 1;
		dplay1a.priority = 1000;
		dplay1a.presnd = 0;
		dws_DPlay(&dplay1a);
		musicplaying = num;
		musicflag = 0;
	}
}

// lines 419-540: called every frame: keep the music stream going and loop the
// player's weapon sound while firing
void musicupdate(void)
{
	u16 status;
	static i16 firingsoundflag = 0;

	if (soundhardware == 1)
	{
		if (endmusic != 0)
		{
			if (dws_DSoundStatus(dplay1a.soundnum, &status))
			{

				if (status != 1)
				{
					status = endmusicsequence[++endmusic];
					if (status == 0xFFFF)
					{
						endmusic = 1;
						status = 1;
					}

					if (status == 1) dplay1a.snd = soundbuffer;
					if (status == 2) dplay1a.snd = spritebuffer;
					if (status == 3) dplay1a.snd = soundbufferb;
					dplay1a.count = 1;
					dws_DPlay(&dplay1a);
				}
			}

		}
		else if (musicplaying != 0 && musicavailable == 1)
		{

			if (dws_DSoundStatus(dplay1a.soundnum, &status))
			{

				if (status != 1)
				{
					musicflag = 0;
					status = musicsequence[musicplaying - 1][current_musicsequence] - 1; current_musicsequence++;
					if (status == 0xFFFE)
					{
						current_musicsequence = 1;
						if (demomode == 0) musicplaying = roommusic[(dstage - 1) * 25 + currentroom] + 1;
						else musicplaying = 1;
						status = musicsequence[musicplaying - 1][0] - 1;
					}

					musicpageswitch = 1 - musicpageswitch;

					dplay1a.snd = musicbuffer + musicpageswitch * 16000;
					dplay1a.count = 1;
					dws_DPlay(&dplay1a);
					musicflag = 1;
					transferfromXMS(16000, music1XMShandle, sound_musicoffset[status][0], sound_musicoffset[status][1], musicbuffer + (1 - musicpageswitch) * 16000);
				}
			}
		}

		if ((firing_sound != 0 || firingsoundflag != 0) && soundon == 1)
		{
			firingsoundflag = 1;
			if (dws_DSoundStatus(dplay2.soundnum, &status))
			{

				if (status != 1)
				{
					if (playerfiringconfig == 1)
					{
						if (firing_sound != 0)
							if (sys_power(2) /* PORT: cheats */)
								dplay2.snd = soundbufferb + sound_rapidoffset;
							else
								dplay2.snd = soundbuffer + sound_gun1offset;
						else
						{
							dplay2.snd = soundbuffer + sound_gun2offset;
							firingsoundflag = 0;
						}
						dws_DPlay(&dplay2);
					}
					else if (playerfiringconfig == 2)
					{
						if (firing_sound != 0)
							if (sys_power(2) /* PORT: cheats */)
								dplay2.snd = soundbufferb + sound_lightoffset;
							else
								dplay2.snd = soundbuffer + sound_plasma1offset;
						else
						{
							dplay2.snd = soundbuffer + sound_plasma2offset;
							firingsoundflag = 0;
						}
						dws_DPlay(&dplay2);
					}
					else if (playerfiringconfig == 3)
					{
						if (firing_sound != 0)
							if (sys_power(2) /* PORT: cheats */)
								dplay2.snd = soundbufferb + sound_flamerxoffset;
							else
								dplay2.snd = soundbuffer + sound_flame2offset;
						else
						{
							dplay2.snd = soundbuffer + sound_flame3offset;
							firingsoundflag = 0;
						}
						dws_DPlay(&dplay2);
					}
				}
			}
		}
	}
}

// lines 541-546
void musicstop(void)
{
	if (soundhardware == 1 && musicavailable == 1)
	{
		musicplaying = 0;
		dws_DDiscard(dplay1a.soundnum);
	}
}

// lines 547-551
void updatestk(void)
{
	if (soundhardware == 1)
		dws_Update();
}

// lines 553-563: a debugging aid, unused
void setsoundvolume(i16 volume)
{
	if (soundhardware == 1)
	{
		cout << dws_XMaster(volume);
		cout << dws_ErrNo();
		pallette[0] = 63;
		setpallette(pallette, 0, 256);
		delay(50000U);
	}
}

// lines 565-584: wait until channels 1-4 are quiet (or 10 s without sound)
void waitforsoundstop(void)
{
	u16 status;

	if (soundhardware == 1 && soundon == 1)
	{
		do { if (sys_skip_active()) break; } while (!dws_DSoundStatus(dplay1a.soundnum, &status) ||  // PORT: Skip waits
			status == 1);
		do { if (sys_skip_active()) break; } while (!dws_DSoundStatus(dplay2.soundnum, &status) ||  // PORT: Skip waits
			status == 1);
		do { if (sys_skip_active()) break; } while (!dws_DSoundStatus(dplay3.soundnum, &status) ||  // PORT: Skip waits
			status == 1);
		do { if (sys_skip_active()) break; } while (!dws_DSoundStatus(dplay4.soundnum, &status) ||  // PORT: Skip waits
			status == 1);
	}
	else
		delay(10000);
}
