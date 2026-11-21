// DWS.H -- the parts of the DiamondWare Sound ToolKit (STK 2.21) interface
// that Operation Carnage uses, as recorded in CARNAGE.EXE's debug info
// (the STK's WORD fields are unsigned short; its functions return int).
// The STK itself is a separate commercial library; the port replaces it.

#ifndef DWS_H
#define DWS_H

struct dws_DETECTOVERRIDES
{
	unsigned short baseport;
	unsigned short digdma;
	unsigned short digirq;
	unsigned char reserved[10];
};

struct dws_DETECTRESULTS
{
	unsigned short baseport;
	unsigned short capability;
	unsigned short mustyp;
	unsigned short musnchan;
	unsigned short musnvoice;
	unsigned short dignbits;
	unsigned short dignchan;
	unsigned short digdma;
	unsigned short digirq;
	unsigned short mixtyp;
	unsigned char reserved[44];
};

struct dws_IDEAL
{
	unsigned short musictyp;
	unsigned short digtyp;
	unsigned short digrate;
	unsigned short dignvoices;
	unsigned short dignchan;
	unsigned char reserved[6];
};

struct dws_DPLAY
{
	unsigned char far *snd;
	unsigned short count;
	unsigned short priority;
	unsigned short presnd;
	unsigned short soundnum;
	unsigned char reserved[20];
};

extern "C"
{
int far pascal dws_DetectHardWare(dws_DETECTOVERRIDES far *dov, dws_DETECTRESULTS far *dres);
int far pascal dws_Init(dws_DETECTRESULTS far *dres, dws_IDEAL far *ideal);
int far pascal dws_Kill(void);
int far pascal dws_ErrNo(void);
int far pascal dws_XMaster(unsigned int volume);
int far pascal dws_DSetRate(unsigned int frequency);
int far pascal dws_DPlay(dws_DPLAY far *dplay);
int far pascal dws_DDiscard(unsigned int soundnum);
int far pascal dws_DSoundStatus(unsigned int soundnum, unsigned int far *result);
int far pascal dws_DClear(void);
void far pascal dws_Update(void);
}

#endif
