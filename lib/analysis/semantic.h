#ifndef __SEMANTIC_H__
#define __SEMANTIC_H__

#include <stdbool.h>
#include "ast.h"
#include "symbols.h" 
#include "hashtbl.h"
#include "types.h"
#include "mangle.h"


#define increase_scope()  scope++ 
#define decrease_scope()  scope-- 

extern int sem_error_count;

typedef struct sem_context_s                *sem_context;

// void SEM_program_traverse(ast_program program);
// void SEM_gdcls_traverse(list gdcl_list);
// void SEM_gdcl_traverse(ast_global_dcl gdcl);

ast_block SEM_main_traverse(ast_block dcl_stmts);

void SEM_typedef_insert(ast_typedef_dcl typedef_dcl);

void SEM_const_insert(ast_const_dcl const_dcl);
    void SEM_constdefs_traverse(list constdefs, type typename);
    void SEM_constdef_traverse(ast_constdef constdef, type typename);

void SEM_class_insert(ast_class_dcl class_dcl);
    void SEM_class_body_traverse(
        ast_class_body class_body, 
        struct hashnode_s *class_node
    );
    void SEM_members_methods_traverse(
        list members_methods, 
        struct hashnode_s *class_node
    );
    void SEM_member_or_method_w_acc_traverse(
        access_tag acc, 
        ast_member_or_method mom, 
        struct hashnode_s *class_node
    );

list SEM_var_insert(ast_var_dcl var_dcl, char *class_id, sem_context ctx);

void SEM_init_variabledefs_traverse(list init_variabledefs, type typename);

list SEM_variabledefs_traverse(list variabledefs, type typename, char *class_id, bool is_static, sem_context ctx);

// void SEM_func_insert(ast_func_dcl *func_dcl);

struct hashnode_s* SEM_short_func_insert(ast_short_func_dcl short_func_dcl, char *class_id);

struct hashnode_s* SEM_short_par_func_header_traverse(ast_short_par_func_header sp_func_header, char *class_id);

// void SEM_full_func_dcl_traverse(ast_full_func_dcl full_func);

list SEM_full_func_insert(ast_full_func_dcl full_func);

void SEM_full_par_func_header_traverse(ast_full_par_func_header fp_func_header, sem_context ctx);
symtbl_entry SEM_class_func_header_start_traverse(ast_class_func_header_start class_func_header, list param_list, sem_context ctx);

struct hashnode_s *SEM_func_header_start_traverse (
    ast_func_header_start func_header,
    char *class_id,
    list param_list,
    bool is_declaration,
    sem_context ctx
);

void SEM_parameter_list_traverse(list parameter_list, sem_context ctx);
void SEM_parameter_traverse(ast_parameter param, sem_context ctx);
ast_block SEM_dcl_stmt_traverse(ast_block ast_block, sem_context ctx);
void SEM_dcls_traverse(list dcls, sem_context ctx);
void SEM_stmts_traverse(list stmts, sem_context ctx);
void SEM_dcl_traverse(ast_dcl dcl, sem_context ctx);
void SEM_stmt_traverse(ast_stmt stmt, sem_context ctx);
void SEM_if_traverse(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch, sem_context ctx);
void SEM_while_traverse(ast_gen_expr cond, ast_stmt body, sem_context ctx);
void SEM_for_traverse(ast_gen_expr init, ast_gen_expr condition, ast_gen_expr update, ast_stmt body, sem_context ctx);
void SEM_return_traverse(ast_gen_expr optexpr, sem_context ctx);
void SEM_io_traverse(list io_lst, bool is_read, sem_context ctx);
void SEM_out_item_traverse(ast_out_item out_item, sem_context ctx);
void SEM_init_variabledef_traverse(ast_init_variabledef init_var_def, type typename);

struct hashnode_s* SEM_variabledef_traverse(ast_variabledef var_def, type typename, char *class_id, bool is_static, sem_context ctx);

init_values SEM_init_values_traverse(list init_vals, type typenam, type dims);
init_value SEM_init_value_traverse(ast_init_value init_val, type typename, type dims);
init_value SEM_initializer_traverse(ast_initializer initializer, struct hashnode_s *node);

struct hashnode_s* SEM_variable_traverse(ast_variable var, sem_context ctx);
expr_eval SEM_assignment_traverse(ast_assignment assign, sem_context ctx);
list SEM_general_expr_traverse(ast_gen_expr gexpr, sem_context ctx);
expr_eval SEM_expr_traverse(ast_expr expr, sem_context ctx);
expr_eval SEM_constant_traverse(ast_constant constant);

#endif /* SEMANTIC_H */