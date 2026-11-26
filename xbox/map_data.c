#include "map_data.h"
#include <stdio.h>
#include <string.h>
#ifndef AC_HOST_TEST
#include <xboxkrnl/xboxkrnl.h>
#endif

static FILE *asset_file;
static long asset_base;
static unsigned asset_length;
int map_data_open(void) {
#ifdef AC_HOST_TEST
    asset_file=fopen("generated/rotation/map_data.bin","rb");
    if (!asset_file || fseek(asset_file,0,SEEK_END)) return 0;
    asset_length=(unsigned)ftell(asset_file);
#else
    char path[512];
    if (XeImageFileName->Length >= sizeof(path)) return 0;
    memcpy(path,XeImageFileName->Buffer,XeImageFileName->Length);
    path[XeImageFileName->Length]=0;
    const char *name=strrchr(path, '\\');
    char title_path[520];
    snprintf(title_path,sizeof(title_path),"D:\\%s",name?name+1:path);
    asset_file=fopen(title_path,"rb");
    struct { char magic[4]; unsigned length; } trailer;
    if (!asset_file || fseek(asset_file,-(long)sizeof(trailer),SEEK_END)) return 0;
    long end=ftell(asset_file);
    if (fread(&trailer,1,sizeof(trailer),asset_file)!=sizeof(trailer) ||
        memcmp(trailer.magic,"ACTX",4) || trailer.length>(unsigned)end) return 0;
    if (end<0) return 0;
    asset_length=trailer.length;
    asset_base=end-(long)trailer.length;
#endif
    return 1;
}

int map_data_read(unsigned offset, void *buffer, unsigned length) {
    return offset<=asset_length && length<=asset_length-offset && asset_file &&
        fseek(asset_file,asset_base+offset,SEEK_SET)==0 &&
        fread(buffer,1,length,asset_file)==length;
}
