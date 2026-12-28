// Read-only recursive listing. usage: mtptree <storage hex> <path>...   prints "size<TAB>path" per file and "D<TAB>path" per folder
#include <libmtp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static LIBMTP_mtpdevice_t *d; static uint32_t st;
static void walk(uint32_t id,const char*path){ LIBMTP_file_t*f=LIBMTP_Get_Files_And_Folders(d,st,id),*n; for(;f;f=n){ n=f->next; char p[4096]; snprintf(p,sizeof p,"%s/%s",path,f->filename); if(f->filetype==LIBMTP_FILETYPE_FOLDER){ printf("D\t%s\n",p); walk(f->item_id,p);} else printf("%llu\t%s\n",(unsigned long long)f->filesize,p); LIBMTP_destroy_file_t(f);} }
int main(int c,char**v){ if(c<3) return 2; st=strtoul(v[1],0,16); LIBMTP_Init(); LIBMTP_raw_device_t*r;int n; if(LIBMTP_Detect_Raw_Devices(&r,&n)||n<1){puts("ERROR no device");return 1;} d=LIBMTP_Open_Raw_Device_Uncached(&r[0]); if(!d){puts("ERROR open");return 1;} int rc=0;
  for(int i=2;i<c;i++){ char b[2048]; snprintf(b,sizeof b,"%s",v[i]); uint32_t id=LIBMTP_FILES_AND_FOLDERS_ROOT; int ok=1; for(char*t=strtok(b,"/");t;t=strtok(0,"/")){ LIBMTP_file_t*f=LIBMTP_Get_Files_And_Folders(d,st,id); for(;f&&strcasecmp(f->filename,t);f=f->next); if(!f||f->filetype!=LIBMTP_FILETYPE_FOLDER){ok=0;break;} id=f->item_id; } if(!ok){printf("ERROR not found %s\n",v[i]);rc=1;continue;} walk(id,v[i]); }
  LIBMTP_Release_Device(d); return rc; }
