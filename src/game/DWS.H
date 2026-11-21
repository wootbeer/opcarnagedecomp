// DWS.H -- the parts of the DiamondWare Sound ToolKit (STK 2.21) interface
// that Operation Carnage uses, as recorded in CARNAGE.EXE's debug info
// (the STK's WORD fields are unsigned short; its functions return i16).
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
	char far *snd;  // PORT: the game assigns char pointers
	unsigned short count;
	unsigned short priority;
	unsigned short presnd;
	unsigned short soundnum;
	unsigned char reserved[20];
};

extern "C"
{
i16 dws_DetectHardWare(dws_DETECTOVERRIDES far *dov, dws_DETECTRESULTS far *dres);
i16 dws_Init(dws_DETECTRESULTS far *dres, dws_IDEAL far *ideal);
i16 dws_Kill(void);
i16 dws_ErrNo(void);
i16 dws_XMaster(u16 volume);
i16 dws_DSetRate(u16 frequency);
i16 dws_DPlay(dws_DPLAY far *dplay);
i16 dws_DDiscard(u16 soundnum);
i16 dws_DSoundStatus(u16 soundnum, u16 far *result);
i16 dws_DClear(void);
void dws_Update(void);
}

#endif
