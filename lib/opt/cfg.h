#ifndef __CFG_H__
#define __CFG_H__

#include "utils.h"
#include "tac.h"
#include <string.h>

typedef struct ir_program      program;
typedef struct global_entry    global_entry;

// ========== Function ========== //

struct Function {
    Value base;            
    ValueType return_type;

    Value **params;       
    int num_params;
    
    BasicBlock *head;      
    BasicBlock *tail;     
    
    Function *next;
};

// ========== BasicBlock ========== //

struct BasicBlock {
    Value base;            // operand for instructions
    
    Function *parent;      
    
    Instruction *head;
    Instruction *tail;
    
    BasicBlock *next;      

    BasicBlock *successors[2];   
    int num_successors;
    
    BasicBlock **predecessors;  
    int num_predecessors;
};

// ========== Data Sections ========== //
typedef enum {
    SECTION_DATA,
    SECTION_BSS,
    SECTION_RODATA
} DataSection;

typedef struct global_entry {
    Value *global_val;
    DataSection section;
    struct global_entry *next;
} global_entry;

// ========== IR Program ========== //
struct ir_program {
    Function *functions;        
    Function *main_func;        
    global_entry *data_globals;   
    global_entry *bss_globals;     
    global_entry *rodata_globals;  
    int string_counter;
    int float_counter;
};

// ========== BasicBlock Operations ========== //
BasicBlock* create_basic_block(Function *parent, const char *name);
void bb_append_instruction(BasicBlock *bb, Instruction *inst);
void bb_remove_instruction(BasicBlock *bb, Instruction *inst);

// ========== Function Operations ========== //
Function* create_function(const char *name, ValueType return_type, int num_params);
void function_add_basic_block(Function *f, BasicBlock *bb);
void function_set_param(Function *f, int index, Value *param);

// ========== CFG Construction ========== //
void build_cfg(Function *func);
void build_program_cfg(program *prog);

// ========== CFG Edge Recomputation ========== //
void recompute_cfg_edges(Function *func);

// ========== CFG Simplification Passes ========== //

// Remove blocks with no predecessors
bool cfg_eliminate_dead_blocks(Function *func);

// If A's only successor is B, and B's only predecessor is A,
// merge B's instructions into A and remove B.
bool cfg_merge_blocks(Function *func);

// If A jumps to B, and B contains only a single JUMP to C,
// rewrite A to jump directly to C.
bool cfg_thread_jumps(Function *func);

// Wrapper: runs all passes in a loop until no more changes.
void cfg_simplify(Function *func);
void cfg_simplify_program(program *prog);

// Simplify constant/degenerate branches:
//   br 1, X, Y  →  jump X   
//   br 0, X, Y  →  jump Y   
//   br c, X, X  →  jump X   
bool cfg_simplify_branches(Function *func);

// ========== CFG Debug Printing ========== //
void print_cfg_edges(Function *func);

// ========== Program Destruction ========== //
void program_destroy(program *prog);

#endif