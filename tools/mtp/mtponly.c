// Read-only MTP download of the files named in env ONLY (one name) from one folder, not recursive. usage: mtppull <storage hex> <path, trailing * = prefix> <new local dir>
#include <libmtp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
static LIBMTP_mtpdevice_t *d; static uint32_t st; static int bad;
static LIBMTP_file_t *ls(uint32_t p){ return LIBMTP_Get_Files_And_Folders(d,st,p); }
static void pull(uint32_t parent,const char*out){
  LIBMTP_file_t *f=ls(parent),*n; for(;f;f=n){ n=f->next; char p[4096]; snprintf(p,sizeof p,"%s/%s",out,f->filename);
    if(f->filetype==LIBMTP_FILETYPE_FOLDER||strcmp(f->filename,getenv("ONLY"))){} else if(strchr(f->filename,'/')||!strcmp(f->filename,"..")){bad++;}
    else if(f->filetype==LIBMTP_FILETYPE_FOLDER){ mkdir(p,0755); pull(f->item_id,p); }
    else { int r=LIBMTP_Get_File_To_File(d,f->item_id,p,0,0); struct stat s; int ok=!r&&!stat(p,&s)&&(uint64_t)s.st_size==f->filesize; if(!ok)bad++; printf("%s %s\n",ok?"ok  ":"FAIL",p); }
    LIBMTP_destroy_file_t(f);} }
int main(int c,char**v){ if(c<4)return 2; st=strtoul(v[1],0,16);
  LIBMTP_Init(); LIBMTP_raw_device_t *raw; int n; if(LIBMTP_Detect_Raw_Devices(&raw,&n)||n<1)return 1; d=LIBMTP_Open_Raw_Device_Uncached(&raw[0]); if(!d)return 1;
  uint32_t at=LIBMTP_FILES_AND_FOLDERS_ROOT; for(char*t=strtok(v[2],"/");t;t=strtok(0,"/")){ size_t L=strlen(t); LIBMTP_file_t *f=ls(at),*x; uint32_t id=0; for(;f;f=x){x=f->next; if(t[L-1]=='*'?!strncasecmp(f->filename,t,L-1):!strcasecmp(f->filename,t))id=f->item_id; LIBMTP_destroy_file_t(f);} if(!id){printf("NOT FOUND %s\n",t);LIBMTP_Release_Device(d);return 3;} at=id;}
  if(mkdir(v[3],0755)){perror(v[3]);LIBMTP_Release_Device(d);return 4;} pull(at,v[3]); LIBMTP_Release_Device(d); return bad?5:0; }
