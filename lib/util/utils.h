#ifndef __UTILS_H__
#define __UTILS_H__

#include <stdio.h>
#include "settings.h"

#define MAX_LEX_LEN                 256
#define MAX_CLASS_METHOD_LEN        (2 * MAX_LEX_LEN + 2)
#define MAX_MANGLED_NAME_LEN        1024

#define COLOR_ERROR                 "\x1b[1;31m"  // Red
#define COLOR_WARN                  "\x1b[1;35m"  // Magenta
#define COLOR_INFO                  "\x1b[1;34m"  // Blue
#define COLOR_BOLD                  "\x1b[1m"
#define COLOR_RESET                 "\x1b[0m"

#define INFO(fmt, ...)              info("Line %d: " fmt, yylineno, ##__VA_ARGS__);
#define WARNING(fmt, ...)           { if (enable_warnings) warning("Line %d: " fmt, yylineno, ##__VA_ARGS__); }
#if SEMANTICS_DEBUG
#define ERROR(fmt, ...)             { sem_error_count++; error(__FILE__, __LINE__, "Line %d: " fmt, yylineno, ##__VA_ARGS__); }
#else
#define ERROR(fmt, ...)             { sem_error_count++; error("Line %d: " fmt, yylineno, ##__VA_ARGS__); }
#endif
extern int yylineno;
extern int sem_error_count;

typedef struct list_s               *list;

struct list_s {
    void *data;
    list next;
    int lineno;
};

void *xxx_malloc(size_t size);
void *xxx_calloc(size_t bytes, size_t size);
list list_add(list list, void *data);
list list_concat(list l1, list l2);
int list_size(list lst);

void info(const char *fmt, ...);
void warning(const char *fmt, ...);
#if SEMANTICS_DEBUG
    void error(const char *filename, const int lineno, const char *fmt, ...);
#else 
    void error(const char *fmt, ...);
#endif

void soft_exit();

#endif