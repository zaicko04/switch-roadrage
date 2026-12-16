#pragma once
#include "port/gfx.h"
void nx_frame_size(unsigned w,unsigned h);
void nx_finish_jobs(void);
void nx_frame_release(void);
int nx_map_rect(const float viewport[4],const int scissor[4],float mapped[4],unsigned clipped[4]);
void nx_clear_target(int color,int depth,const uint8_t rgba[4],float z,const unsigned rect[4]);
void nx_begin_target(void);
int nx_target_open(void);
float nx_frame_extent(void);
// Frees the movie texture ring (movie.c). Safe while a recording still uses a texture:
// destroy drops a reference and the storage is freed when that bank retires.
void nx_movie_release(void);
