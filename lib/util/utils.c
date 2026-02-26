#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include "utils.h"
#include "types.h"

void *xxx_malloc(size_t size) {
    void *tmp = malloc(size);

    if  (!tmp) {
        perror("malloc error:");
        exit(EXIT_FAILURE);
    }

    return tmp;
}

void *xxx_calloc(size_t bytes, size_t size) {
    void *tmp = calloc(bytes, size);

    if  (!tmp) {
        perror("calloc error:");
        exit(EXIT_FAILURE);
    }

    return tmp;
}

list list_add(list lst, void *data) {
    if (!data) return lst;
    list node = xxx_malloc(sizeof(struct list_s));

    node->data = data;
    node->next = NULL;
    node->lineno = yylineno;
    if(lst == NULL) 
        return node;

    list curr = lst;
	while(curr->next != NULL) 
		curr = curr->next;

    curr->next = node;
	
	return lst;
}

// used in gen_expr
list list_concat(list l1, list l2) {
    if (!l1) return l2;       // if first list is empty, return second
    if (!l2) return l1;       // if second list is empty, return first

    list curr = l1;
    while (curr->next) {      // traverse to the last node of l1
        curr = curr->next;
    }
    curr->next = l2;          // append l2 to the end of l1

    return l1;
}

int list_size(list lst) {
    int size = 0;
    list curr = lst;
    while (curr) {
        size++;
        curr = curr->next;
    }
    return size;
}

void info(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(stdout, COLOR_INFO "[INFO] ");
    fprintf(stdout, COLOR_RESET);
    fprintf(stdout, COLOR_BOLD);
    vfprintf(stdout, fmt, args);
    fprintf(stdout, COLOR_RESET);
    va_end(args);
}

void warning(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(stdout, COLOR_WARN "[WARNING] ");
    fprintf(stdout, COLOR_RESET);
    fprintf(stdout, COLOR_BOLD);
    vfprintf(stdout, fmt, args);
    fprintf(stdout, COLOR_RESET);
    va_end(args);
}

#if SEMANTICS_DEBUG
    void error(const char *filename, const int lineno, const char *fmt, ...) {
#else
    void error(const char *fmt, ...) {
#endif
    va_list args;
    va_start(args, fmt);
#if SEMANTICS_DEBUG
    fprintf(stderr, "%s:%d: ", filename, lineno);
#endif
    fprintf(stderr, COLOR_ERROR "[ERROR] " COLOR_RESET);
    fprintf(stderr, COLOR_BOLD);
    vfprintf(stderr, fmt, args);
    fprintf(stderr, COLOR_RESET);
    va_end(args);
    exit(EXIT_SUCCESS);
}

// This functions traverses all allocated memory and frees it
void soft_exit() {
    // free all
    exit(EXIT_SUCCESS);
}