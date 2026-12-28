// Create-only MTP upload: never deletes or overwrites. usage: mtppush push|verify <storage hex> <local dir>
// Copies the contents of <local dir> to the storage root. Existing folders are reused, existing files of the same size are
// skipped (resume), an existing file with another size stops the run.
#include <libmtp.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
static LIBMTP_mtpdevice_t *d; static uint32_t st; static int doPush, sent, same, bad; static unsigned long long bytes;
static void die(const char*m,const char*p){ printf("ERROR %s: %s\n",m,p); LIBMTP_Dump_Errorstack(d); LIBMTP_Release_Device(d); exit(1); }
static LIBMTP_file_t *find(LIBMTP_file_t *l,const char*n){ for(;l;l=l->next) if(!strcasecmp(l->filename,n)) return l; return 0; }
static void walk(const char*dir,uint32_t parent,int fresh){
  LIBMTP_file_t *l=fresh?0:LIBMTP_Get_Files_And_Folders(d,st,parent);
  struct dirent **e; int n=scandir(dir,&e,0,alphasort); if(n<0) die("local dir",dir);
  for(int i=0;i<n;i++){ char*nm=e[i]->d_name; if(!strcmp(nm,".")||!strcmp(nm,"..")||!strcmp(nm,".DS_Store")) continue;
    char p[4096]; snprintf(p,sizeof p,"%s/%s",dir,nm); struct stat s; if(lstat(p,&s)) die("stat",p);
    LIBMTP_file_t *r=find(l,nm);
    if(S_ISDIR(s.st_mode)){ uint32_t id=r?r->item_id:0; if(r&&r->filetype!=LIBMTP_FILETYPE_FOLDER) die("file where folder expected",p);
      if(!r){ if(!doPush){printf("MISSING %s\n",p);bad++;continue;} char*c=strdup(nm); id=LIBMTP_Create_Folder(d,c,parent,st); if(!id) die("create folder",p); if(strcmp(c,nm)) die("folder name changed by libmtp",p); free(c);}
      walk(p,id,!r); }
    else if(S_ISREG(s.st_mode)){ if(r){ if(r->filesize==(uint64_t)s.st_size) same++; else if(doPush) die("different file already exists",p); else {printf("SIZE %s\n",p);bad++;} continue; }
      if(!doPush){printf("MISSING %s\n",p);bad++;continue;}
      LIBMTP_file_t *f=LIBMTP_new_file_t(); f->filename=strdup(nm); f->filesize=s.st_size; f->filetype=LIBMTP_FILETYPE_UNKNOWN; f->parent_id=parent; f->storage_id=st;
      if(LIBMTP_Send_File_From_File(d,p,f,0,0)) die("send",p); LIBMTP_destroy_file_t(f); sent++; bytes+=s.st_size; if(sent%100==0){printf("%d files, %llu MB\n",sent,bytes>>20);fflush(stdout);} }
    else die("unsupported local entry",p); }
  while(l){LIBMTP_file_t*x=l->next;LIBMTP_destroy_file_t(l);l=x;} }
int main(int c,char**v){ if(c<4) return 2; doPush=!strcmp(v[1],"push"); st=strtoul(v[2],0,16);
  LIBMTP_Init(); LIBMTP_raw_device_t*raw;int n; if(LIBMTP_Detect_Raw_Devices(&raw,&n)||n<1){puts("ERROR no device");return 1;} d=LIBMTP_Open_Raw_Device_Uncached(&raw[0]); if(!d){puts("ERROR open");return 1;}
  walk(v[3],LIBMTP_FILES_AND_FOLDERS_ROOT,0); printf("%s DONE sent=%d (%llu MB) already-identical-size=%d bad=%d\n",v[1],sent,bytes>>20,same,bad); LIBMTP_Release_Device(d); return bad?5:0; }
