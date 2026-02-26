#ifndef __DEBUG_H__
#define __DEBUG_H__

#include "ast.h"
#include "dataspace.h"

// Dumps the entire AST to a file in a human-readable format
//
// @param prog The AST program node to dump
// @param filename The output file path
void AST_dump(ast_program prog, const char *filename);

// void IR_dump(ir_program prog, const char *filename);

// Print all data spaces (global + all registered functions)
// If filename is NULL, prints to stdout
void DS_dump(const char *filename);

#endif /* __DEBUG_H__ */