// ir_symtbl.h
#ifndef __IR_SYMTBL_H__
#define __IR_SYMTBL_H__

#include "hashtbl.h"
#include "tac.h" 

typedef enum {
    ENTRY_LOCAL,   // Local variable (alloca instruction)
    ENTRY_GLOBAL   // Global variable (Value)
} EntryKind;

typedef struct ir_hashnode_s {
    char *key;
    
    EntryKind kind;
    union {
        Instruction *alloca_inst;  // For locals
        Value *global_val;         // For globals
    } data;
    
    int scope;  
    struct ir_hashnode_s *next;
} ir_hashnode;

typedef struct ir_hashtbl {
    hash_size size;
    ir_hashnode **nodes;
    hash_size (*hashfunc)(const char *);
} IR_HASHTBL;

// IR-specific symbol table operations
IR_HASHTBL *ir_symtbl_create(hash_size size, hash_size (*hashfunc)(const char *));
void ir_symtbl_destroy(IR_HASHTBL *hashtbl);

// Insert local variable (alloca)
ir_hashnode* ir_symtbl_insert_local(IR_HASHTBL *hashtbl, const char *key, 
                                     Instruction *inst, int scope);

// Insert global variable
ir_hashnode* ir_symtbl_insert_global(IR_HASHTBL *hashtbl, const char *key, 
                                      Value *global);

// Unified lookup - returns the node (check kind to determine what's in data)
ir_hashnode* ir_symtbl_lookup(IR_HASHTBL *hashtbl, const char *key, int scope);

// Clear a specific scope (never clears globals at scope -1)
void ir_symtbl_clear_scope(IR_HASHTBL *hashtbl, int scope);

#endif