/* One press, one key. The pad's middle can come as two keys (134 and the return key), and a key that is held comes again and again:
   in the menus the second one already chose something on the next page (GAME FILES went straight on to LOAD GAME).
   1: this one counts. down: 1 pressed, 0 let go; t: ms */
static int hx_KeyCounts(int vk,int down,unsigned t){static unsigned char held[256],drop[256];static int okvk;static unsigned okt;int ok=vk==134||vk==13;
	vk&=255;
	if(!down){int d=drop[vk];held[vk]=drop[vk]=0;if(ok&&vk==okvk)okt=t;return !d;}
	if(held[vk])return !drop[vk]&&vk>=37&&vk<=40;	/* only the pad's directions may repeat: long lists */
	held[vk]=1;
	if(ok){if(okvk&&okvk!=vk&&t-okt<250){drop[vk]=1;return 0;}okvk=vk;okt=t;}
	return 1;}
