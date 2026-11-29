// author: Danila "akshin_" Axyonov

#ifndef PROC_H
#define PROC_H



#include <linux/types.h>

struct proc_file_snapshot {
    char*   data;
    size_t  length;
};

int proc_file_create(void);
void proc_file_remove(void);



#endif
