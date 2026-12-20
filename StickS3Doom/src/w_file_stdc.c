//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	WAD I/O functions.
//

#include <stdio.h>

#include "m_misc.h"
#include "w_file.h"
#include "z_zone.h"


#include <string.h>
#include "esp_partition.h"
#include "miniz.h"
extern wad_file_class_t stdc_wad_file;
static const unsigned char *blob;
static esp_partition_mmap_handle_t mapping;
static wad_file_t file;
static wad_file_t *open_flash(char *path){
    if(strcmp(path,"doom1.wad")) return NULL;
    const esp_partition_t *part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,0x40,"game");
    if(!part) return NULL;
    if(!blob && esp_partition_mmap(part,0,part->size,ESP_PARTITION_MMAP_DATA,(const void**)&blob,&mapping)!=ESP_OK) return NULL;
    file.file_class=&stdc_wad_file;
    file.mapped=NULL;
    file.length=part->size;
    return &file;
}
static void close_flash(wad_file_t *f){}
static size_t read_flash(wad_file_t *f,unsigned pos,void *dst,size_t len){
    extern size_t stick_sd_read(unsigned,void*,size_t);
    size_t sd=stick_sd_read(pos,dst,len);
    if(sd!=SIZE_MAX)return sd;
    unsigned off=pos&0x3fffffff;
    if(off>f->length)return 0;
    if(pos&0x40000000){
        unsigned n;
        if(f->length-off<4)return 0;
        memcpy(&n,blob+off,4);
        if(n>f->length-off-4)return 0;
        return tinfl_decompress_mem_to_mem(dst,len,blob+off+4,n,0)==len ? len:0;
    }
    if(len>f->length-off)return 0;
    memcpy(dst,blob+off,len);
    return len;
}
wad_file_class_t stdc_wad_file={open_flash,close_flash,read_flash};
