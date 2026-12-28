// Deletes from the card only what a list names, by exact path and size; a folder only when listed and empty. No undo.
// usage: mtpdel dry|go <storage hex> <list>    list lines: "size<TAB>path" file, "D<TAB>path" folder to remove, "A<TAB>path" folder to look into
#include <libmtp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static LIBMTP_mtpdevice_t *d; static uint32_t st; static int go, files, dirs, kept, bad; static unsigned long long bytes; static char **L; static int nL;
static int cmp(const void*a,const void*b){ return strcmp(*(char*const*)a,*(char*const*)b); }
static int in(const char*k){ return bsearch(&k,L,nL,sizeof*L,cmp)!=0; }
static int del(uint32_t id,const char*p){ if(!go) return 0; if(!LIBMTP_Delete_Object(d,id)) return 0; printf("FAIL %s\n",p); LIBMTP_Clear_Errorstack(d); bad++; return 1; }
static int walk(uint32_t id,const char*path){ // returns how many entries stay
  int stay=0; LIBMTP_file_t*f=LIBMTP_Get_Files_And_Folders(d,st,id),*n;
  for(;f;f=n){ n=f->next; char p[4096],k[4200]; snprintf(p,sizeof p,"%s/%s",path,f->filename);
    if(f->filetype==LIBMTP_FILETYPE_FOLDER){ snprintf(k,sizeof k,"D\t%s",p); int rm=in(k); snprintf(k,sizeof k,"A\t%s",p); if(!rm&&!in(k)) stay++; else { int left=walk(f->item_id,p); if(rm&&!left&&!del(f->item_id,p)) dirs++; else { stay++; if(rm){kept++;printf("KEPT folder %s (%d inside)\n",p,left);} } } }
    else { snprintf(k,sizeof k,"%llu\t%s",(unsigned long long)f->filesize,p); if(in(k)&&!del(f->item_id,p)){files++;bytes+=f->filesize;} else stay++; }
    LIBMTP_destroy_file_t(f); }
  return stay; }
int main(int c,char**v){ if(c!=4) return 2; go=!strcmp(v[1],"go"); st=strtoul(v[2],0,16); if(st!=0x00010001){puts("ERROR only the SD card");return 1;}
  FILE*f=fopen(v[3],"r"); if(!f) return 2; char b[4200]; L=malloc(sizeof*L*20000); while(nL<20000&&fgets(b,sizeof b,f)){ b[strcspn(b,"\n")]=0; if(*b) L[nL++]=strdup(b);} fclose(f); qsort(L,nL,sizeof*L,cmp);
  LIBMTP_Init(); LIBMTP_raw_device_t*r;int n; if(LIBMTP_Detect_Raw_Devices(&r,&n)||n<1){puts("ERROR no device");return 1;} d=LIBMTP_Open_Raw_Device_Uncached(&r[0]); if(!d){puts("ERROR open");return 1;}
  walk(LIBMTP_FILES_AND_FOLDERS_ROOT,""); printf("%s files=%d folders=%d MB=%llu kept=%d failed=%d\n",go?"DELETED":"WOULD DELETE",files,dirs,bytes>>20,kept,bad); LIBMTP_Release_Device(d); return bad||kept; }
