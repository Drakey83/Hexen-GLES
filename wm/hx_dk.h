/* Deathkings of the Dark Citadel: hexdd.wad next to hexen.wad. The menu then offers it; choosing it starts that game inside the same program (hx_again.c). */
#ifndef HX_DK_H
#define HX_DK_H
extern int hx_dk,hx_restart;	/* playing it now; start the other one instead of quitting */
const char*hx_SavePath(void);int hx_HaveDK(void);void hx_MakeDir(const char*path);
void hx_Loading(void);	/* one step further with the bar on the loading picture */
#endif
