#ifndef SHELL_H
#define SHELL_H

#include "types.h"
#include "fat32.h"

#define MAX_CMD_LEN     256
#define MAX_ARGS        16
#define MAX_PATH_LEN    256

struct shell_state {
    struct fat32_fs *fs;
    int current_drive;
    char current_path[MAX_PATH_LEN];
    bool running;
};

void shell_init(struct shell_state *state, struct fat32_fs *fs);
void shell_run(struct shell_state *state);
int shell_execute(struct shell_state *state, const char *cmdline);

#endif
