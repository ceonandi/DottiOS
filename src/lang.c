/* Languages: the English text is the key. Table is generated from tools/lang.txt. */
#include "lang.h"
static int LANG; static u16 lslot[2048];
void hal_log(const char *s);
static u32 shash(const char *s){ u32 h=2166136261u; while(*s){ h^=(u8)*s++; h*=16777619u; } return h; }
static int seq(const char *a,const char *b){ while(*a&&*a==*b){ a++; b++; } return *a==*b; }
static void lang_init(void){ for(int i=0;i<NLANG;i++){ u32 h=shash(LS[i][0])&2047; while(lslot[h]) h=(h+1)&2047; lslot[h]=i+1; } }
static const char *tr(const char *s){
  if(!LANG||!s[0]) return s; u32 h=shash(s)&2047; while(lslot[h]){ const char *const*e=LS[lslot[h]-1]; if(seq(e[0],s)) return e[LANG][0]?e[LANG]:s; h=(h+1)&2047; }
#ifdef TRLOG
  { int a=0; const char *p=s; while(*p){ if((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')) a++; p++; } if(a>1) hal_log(s); }
#endif
  return s;
}
static const char *LNAME[3]={"English","Magyar","Deutsch"};
