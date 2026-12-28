// Read-only MTP lister. usage: mtpls <storage hex> <path> [max depth]
#include <libmtp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static LIBMTP_mtpdevice_t *d; static uint32_t st;
static LIBMTP_file_t *ls(uint32_t parent){ return LIBMTP_Get_Files_And_Folders(d, st, parent); }
static void show(uint32_t parent,int depth,int max){
  LIBMTP_file_t *f=ls(parent),*n;
  for(;f;f=n){ n=f->next; int dir=f->filetype==LIBMTP_FILETYPE_FOLDER;
    printf("%*s%s%s",depth*2,"",f->filename,dir?"/":""); if(!dir)printf("  (%llu)",(unsigned long long)f->filesize); puts("");
    if(dir&&depth+1<max)show(f->item_id,depth+1,max); LIBMTP_destroy_file_t(f);} }
int main(int c,char**v){
  if(c<3)return 2; st=strtoul(v[1],0,16); int max=c>3?atoi(v[3]):1;
  LIBMTP_Init(); LIBMTP_raw_device_t *raw; int n; if(LIBMTP_Detect_Raw_Devices(&raw,&n)||n<1){puts("no device");return 1;}
  d=LIBMTP_Open_Raw_Device_Uncached(&raw[0]); if(!d){puts("open failed");return 1;}
  uint32_t at=LIBMTP_FILES_AND_FOLDERS_ROOT; char *p=strdup(v[2]);
  for(char*t=strtok(p,"/");t;t=strtok(0,"/")){ LIBMTP_file_t *f=ls(at),*nx; uint32_t id=0; for(;f;f=nx){nx=f->next; size_t L=strlen(t); if(t[L-1]==42?!strncasecmp(f->filename,t,L-1):!strcasecmp(f->filename,t))id=f->item_id; LIBMTP_destroy_file_t(f);} if(!id){printf("NOT FOUND: %s\n",t);LIBMTP_Release_Device(d);return 3;} at=id; }
  show(at,0,max); LIBMTP_Release_Device(d); return 0; }
