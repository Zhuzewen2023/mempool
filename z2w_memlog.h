#ifndef __Z2W_MEMLOG_H__
#define __Z2W_MEMLOG_H__

#include <stdio.h>

#define ENABLE_MEM_LOG 1

#if ENABLE_MEM_LOG
#define MEM_LOG(_fmt, ...) fprintf(stdout, "[%s: %d]: " _fmt, __FILE__, __LINE__, ##__VA_ARGS__)
#else
#define MEM_LOG(_fmt, ...)
#endif


#endif
