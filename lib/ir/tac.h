#ifndef __TAC_H__
#define __TAC_H__

#include <stdlib.h> 
#include <stdio.h>
#include <stdbool.h>

typedef struct BasicBlock BasicBlock;
typedef struct Function Function;

typedef struct Use Use;
typedef struct Value Value;
typedef struct User User;
typedef struct Instruction Instruction;

// ========== IR Opcodes ========== //

typedef enum {
    
    ALLOCA,         
    LOAD,           
    STORE,         

    ADD, SUB, MUL, DIV, MOD,     

    SHL, SHR,                     

    FADD, FSUB, FMUL, FDIV,     

    NEG, FNEG,                

    ITOF,           
    FTOI,        
        
    GET_PTR,       

    LT, LE, EQ, NE, GE, GT,
    FLT, FLE, FEQ, FNE, FGE, FGT,

    AND, OR, NOT,

    LABEL,
    JUMP,
    BR,

    PARAM,
    CALL,
    RET, 
    RETV,

    PHI,
} ir_op;

typedef enum {
    V_Global,
    V_Constant,  
    V_Function,
    V_Argument,
    V_Instruction,
    V_BasicBlock,       
} ValueKind;

typedef enum {
    TYPE_Void,
    TYPE_I32,      
    TYPE_I8,       
    TYPE_I1,        
    TYPE_F32,      
    TYPE_I32_Ptr,   
    TYPE_Char_Ptr   
} ValueType;

struct Use {
    Value *val;
    User *user;
    Use *next;
};

struct Value {
    ValueKind kind;
    ValueType type;
    char *name;
    Use *use_list;
    
    union {
        struct {
            union {
                int i_val;
                float f_val;
                char *str_val;
            } val;
        } constant;
        
        struct {
            Value *initializer;
            int is_constant;
        } global;
           
        struct {
            int arg_index;
            Function *parent;
        } argument;
    } data;
};

struct User {
    Value base;
    Use *operands;
    int num_operands;
};

struct Instruction {
    User base;
    ir_op opcode;
    BasicBlock *parent;
    Instruction *next;
    Instruction *prev;
};

// Value creation
Value* create_value(ValueKind kind, ValueType type, const char *name);
Value* create_constant_int(int val);
Value* create_constant_float(float val);
Value* create_argument(int index, ValueType type, const char *name);

// Instruction creation & access
Instruction* create_instruction(ir_op op, ValueType result_type, int num_ops, const char *name);
void instruction_set_operand(Instruction *inst, int index, Value *operand);
Value* instruction_get_operand(Instruction *inst, int index);

// Classification helpers
bool is_void_instruction(ir_op op);
bool is_terminator(ir_op op);

// Replace an operand, properly updating use-def chains
void instruction_replace_operand(Instruction *inst, int index, Value *new_operand);

// Replace all uses of old_val with new_val across the entire IR.
// Walks old_val's use_list and moves every Use to new_val.
void replace_all_uses_with(Value *old_val, Value *new_val);

// Detach all operand Uses from their respective value use_lists.
// Call before bb_remove_instruction to fully disconnect an instruction.
void instruction_detach_operands(Instruction *inst);

// String helpers
const char* ir_op_to_string(ir_op op);
const char* value_type_to_string(ValueType type);

// Print
void print_value(Value *v);
void print_instruction(Instruction *inst);

// Destruction
void value_free(Value *v);
void instruction_free(Instruction *inst);

#endif