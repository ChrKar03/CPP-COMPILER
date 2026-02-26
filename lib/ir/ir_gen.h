#ifndef __IR_GEN_H__
#define __IR_GEN_H__

#include "ast.h"
#include "cfg.h"
#include "tac.h"
#include "ir_symtbl.h"
#include "types.h"

// IR Generation Context
typedef struct ir_gen_context {
    program *prog;               // IR program being built
    IR_HASHTBL *symtbl;          // Symbol table (locals + globals)
    Function *current_func;      // Current function being generated
    BasicBlock *current_bb;      // Current basic block (flat list)
    int current_scope;           // Current scope level
    int tmp_counter;             // Counter for temporary variables
    int label_counter;           // Counter for labels
    
    // Control flow
    BasicBlock *break_target;    // For break statements
    BasicBlock *continue_target; // For continue statements
} ir_gen_context;

// ========== Main IR generation entry point ========== //
/**
 *
 * Usage from parser:
 *   program *prog = generate_ir(ast_prog);   // flat instruction lists
 *   build_program_cfg(prog);                  // split into BBs + edges
 *   print_program(prog);                      // print final CFG
 *
 */
program* generate_ir(ast_program ast_prog);

// Context management
ir_gen_context* create_ir_context();
void destroy_ir_context(ir_gen_context *ctx);
char* gen_tmp_name(ir_gen_context *ctx);
char* gen_label_name(ir_gen_context *ctx);

// Program-level generation
void gen_program(ast_program ast_prog, ir_gen_context *ctx);
void gen_global_declarations(list gdcls, ir_gen_context *ctx);
void gen_main_function(ast_block main_block, ir_gen_context *ctx);

// Global declaration generation
void gen_global_declaration(ast_global_dcl gdcl, ir_gen_context *ctx);
void gen_typedef(ast_typedef_dcl typedef_dcl, ir_gen_context *ctx);
void gen_global_const(ast_const_dcl const_dcl, ir_gen_context *ctx);
void gen_global_var(ast_var_dcl var_dcl, ir_gen_context *ctx);
void gen_function(ast_full_func_dcl func_dcl, ir_gen_context *ctx);

// Variable initialization
Value* gen_init_value(ast_init_value init_val, ir_gen_context *ctx);
void gen_global_initializer(Value *global, ast_initializer initializer, ir_gen_context *ctx);

// Function generation
Function* gen_function_header(ast_func_header_start func_header, 
                               list param_list, 
                               ir_gen_context *ctx);
void gen_function_body(Function *func, ast_block body, ir_gen_context *ctx);
void gen_parameters(Function *func, list param_list, ir_gen_context *ctx);

// Block generation
void gen_block(ast_block block, ir_gen_context *ctx);
void gen_declarations(list dcls, ir_gen_context *ctx);
void gen_statements(list stmts, ir_gen_context *ctx);

// Local declaration generation
void gen_declaration(ast_dcl dcl, ir_gen_context *ctx);
void gen_local_variabledef(ast_variabledef vardef, type typename, ir_gen_context *ctx);

// Statement generation
void gen_statement(ast_stmt stmt, ir_gen_context *ctx);
void gen_stmt_expr(ast_gen_expr gen_expr, ir_gen_context *ctx);
void gen_stmt_if(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch, ir_gen_context *ctx);
void gen_stmt_while(ast_gen_expr cond, ast_stmt body, ir_gen_context *ctx);
void gen_stmt_for(ast_gen_expr init, ast_gen_expr cond, ast_gen_expr update, ast_stmt body, ir_gen_context *ctx);
void gen_stmt_return(ast_gen_expr optexpr, ir_gen_context *ctx);
void gen_stmt_io(list io_lst, bool is_read, ir_gen_context *ctx);
void gen_stmt_break(ir_gen_context *ctx);
void gen_stmt_continue(ir_gen_context *ctx);

// Expression generation
Value* gen_gen_expr(ast_gen_expr gen_expr, ir_gen_context *ctx);
Value* gen_expr(ast_expr expr, ir_gen_context *ctx);
Value* gen_binary_op(ast_binop op, ast_expr left, ast_expr right, ir_gen_context *ctx);
Value* gen_unary_op(ast_unop op, ast_expr operand, ir_gen_context *ctx);
Value* gen_incdec(ast_expr expr, ir_gen_context *ctx);
Value* gen_sizeof(ast_expr operand, ir_gen_context *ctx);
Value* gen_variable(ast_variable variable, ir_gen_context *ctx);
Value* gen_func_call(ast_variable func_var, ast_gen_expr param_list, ir_gen_context *ctx);
Value* gen_constant(ast_constant constant, ir_gen_context *ctx);

// Assignment generation
Value* gen_assignment(ast_assignment assignment, ir_gen_context *ctx);

// Variable access
Value* gen_variable_addr(ast_variable variable, ir_gen_context *ctx);
Value* gen_variable_load(ast_variable variable, ir_gen_context *ctx);

// Array/field access
Value* gen_array_access(ast_variable base, ast_gen_expr index, ir_gen_context *ctx);

// Type/operator mapping
ValueType ast_type_to_ir_type(type ast_type);
ir_op binop_to_ir_op(ast_binop op, ValueType type);
ir_op unop_to_ir_op(ast_unop op, ValueType type);

// Helpers
Value* create_string_literal(const char *str, ir_gen_context *ctx);
void gen_conditional_branch(Value *cond, BasicBlock *true_bb, BasicBlock *false_bb, ir_gen_context *ctx);
void add_global_to_section(program *prog, Value *global, bool is_const, Value *initializer);
Value* emit(ir_gen_context *ctx, Instruction *inst);

// Print
void print_program(program *prog);
void print_function(Function *func);
void print_basic_block(BasicBlock *bb);

#endif