// Renames one folder (pass the word folder as size), never overwrites. usage: mtprename <storage hex> <folder path> <expected size> <old name> <new name>
#include <libmtp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
int main(int c,char**v){ if(c<6) return 2; uint32_t st=strtoul(v[1],0,16),p=LIBMTP_FILES_AND_FOLDERS_ROOT; LIBMTP_Init(); LIBMTP_raw_device_t*r;int n; if(LIBMTP_Detect_Raw_Devices(&r,&n)||n<1){puts("ERROR no device");return 1;}
  LIBMTP_mtpdevice_t*d=LIBMTP_Open_Raw_Device_Uncached(&r[0]); if(!d){puts("ERROR open");return 1;} int rc=1;
  for(char*t=strtok(v[2],"/");t;t=strtok(0,"/")){ LIBMTP_file_t*f=LIBMTP_Get_Files_And_Folders(d,st,p); for(;f&&strcasecmp(f->filename,t);f=f->next); if(!f){printf("ERROR not found %s\n",t);goto end;} p=f->item_id; }
  { LIBMTP_file_t*l=LIBMTP_Get_Files_And_Folders(d,st,p),*o=0; for(LIBMTP_file_t*f=l;f;f=f->next){ if(!strcasecmp(f->filename,v[5])){puts("ERROR new name already exists");goto end;} if(!strcmp(f->filename,v[4])) o=f; }
    if(!o||o->filetype!=LIBMTP_FILETYPE_FOLDER){puts("ERROR old file missing or unexpected size");goto end;}
    if(LIBMTP_Set_File_Name(d,o,v[5])){puts("ERROR rename refused");LIBMTP_Dump_Errorstack(d);goto end;} puts("RENAMED");rc=0; }
end: LIBMTP_Release_Device(d); return rc; }
