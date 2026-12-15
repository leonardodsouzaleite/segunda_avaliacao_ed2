#ifndef VIDEO_REPO_H
#define VIDEO_REPO_H

#include <stddef.h>
#include <stdint.h>

int video_repo_init(const char *path);
int get_frame(int frame_id, uint8_t *buf, size_t buf_size);
void video_repo_close(void);

#endif
