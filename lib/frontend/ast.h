#ifndef __AST_H__
#define __AST_H__

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "types.h"
#include "utils.h"

// ========== Ast Node Structs ========== //
typedef struct ast_program_s                    *ast_program;
typedef struct ast_global_dcl_s                 *ast_global_dcl;
typedef struct ast_block_s                      *ast_block;

typedef struct ast_typedef_dcl_s                *ast_typedef_dcl;
typedef struct ast_const_dcl_s                  *ast_const_dcl;
typedef struct ast_constdef_s                   *ast_constdef;

typedef struct ast_class_dcl_s                  *ast_class_dcl;
typedef struct ast_class_body_s                 *ast_class_body;
typedef struct ast_member_or_method_w_acc_s     *ast_member_or_method_w_acc;
typedef struct ast_member_or_method_s           *ast_member_or_method;

typedef struct ast_func_dcl_s                   *ast_func_dcl;
typedef struct ast_short_func_dcl_s             *ast_short_func_dcl;
typedef struct ast_short_par_func_header_s      *ast_short_par_func_header;
typedef struct ast_full_func_dcl_s              *ast_full_func_dcl;
typedef struct ast_full_par_func_header_s       *ast_full_par_func_header;
typedef struct ast_class_func_header_start_s    *ast_class_func_header_start;
typedef struct ast_func_header_start_s          *ast_func_header_start;

typedef struct ast_pass_variabledef_s           *ast_pass_variabledef;

typedef struct ast_variabledef_s                *ast_variabledef;

typedef struct ast_parameter_s                  *ast_parameter;

typedef struct ast_constant_s                   *ast_constant;

typedef struct ast_var_dcl_s                    *ast_var_dcl;
typedef struct ast_dcl_s                        *ast_dcl;

typedef struct ast_variable_s                   *ast_variable;

typedef struct ast_init_value_s                 *ast_init_value;
typedef struct ast_initializer_s                *ast_initializer;

typedef struct ast_init_variabledef_s           *ast_init_variabledef;

typedef struct ast_expr_s                       *ast_expr;

typedef struct ast_assignment_s                 *ast_assignment;

typedef struct ast_gen_expr_s                   *ast_gen_expr;

typedef struct ast_stmt_s                       *ast_stmt;

typedef struct ast_out_item_s                   *ast_out_item;

extern int yylineno;
extern ast_program ast;


struct ast_program_s {
    list gdcls;
    ast_block main_block;
    int lineno;
};

// SIMPLIFIED - only statements, no declarations
struct ast_block_s {
    enum {
        B_DCLS,
        B_STMTS,
        B_DCLS_STMTS,
        B_EMPTY
    } b_kind;
    union{
        struct{
            list dcls;
        } block_dcls;
        struct{
            list stmts;
        } block_stmts;
        struct{
            list dcls;
            list stmts;
        } block_dcls_stmts;
    } b_type;
    int lineno;
};

struct ast_global_dcl_s {
    enum {
        GDCL_TYPEDEF,
        GDCL_CONST,
        GDCL_CLASS,
        GDCL_GVAR,
        GDCL_FUNC,
    } gdcl_kind;
    union {
        struct { ast_typedef_dcl typedef_dcl; }     gdcl_typedef;
        struct { ast_const_dcl const_dcl; }         gdcl_const;
        struct { ast_class_dcl class_dcl; }         gdcl_class;
        struct { ast_var_dcl gvar_dcl; }            gdcl_gvar;
        struct { ast_full_func_dcl func_dcl; }      gdcl_func;
    } gdcl_type;
    int lineno;
};

struct ast_typedef_dcl_s {
    type typename;
    char* id; 
    type dims;
    int lineno;
};

// ( list -> [constdef] )
struct ast_const_dcl_s {
    type typename;                
    list constdefs;          
    int lineno;
};

struct ast_constdef_s {
    char* id;
    type dims;
    ast_init_value init_val;

    int lineno;
};

struct ast_class_dcl_s {
    char* id;
    ast_class_body class_body;
    int lineno; 
};

// ( list -> [member_or_method_w_acc] )
struct ast_class_body_s {
    char* parent_id;
    list members_methods;
    int lineno;
};

typedef enum {
    ACCESS_PRIVATE,
    ACCESS_PROTECTED,
    ACCESS_PUBLIC,
    ACCESS_EMPTY
} access_tag;

struct ast_member_or_method_w_acc_s {
    access_tag acc;
    ast_member_or_method mom;
    int lineno;
};

struct ast_member_or_method_s {
    enum{
        MOM_MEMBER,
        MOM_METHOD,
    } mom_kind;
    union{
        struct{
            ast_short_func_dcl short_func_dcl;
        } method;
        struct {
            ast_var_dcl var_dcl;
        } member;
    } mom_type;
    int lineno;
};

struct ast_init_value_s {
    enum{
        INIT_EXPR,
        INIT_ARRAY,
        INIT_STRING,
    } init_kind;
    union{
        struct {
            ast_expr expr;
        } init_expr;
        struct {
            list init_values;
        } init_array;
        struct {
            char* str;
        } init_str;
    } init_type;
    int lineno;
};

struct ast_initializer_s {
    enum{
        INIT_VALUE,
        INIT_EMPTY,
    } init_kind;
    union{
        struct {
            ast_init_value init_value;
        } init_value;
    } init_type;
    int lineno;
};

typedef enum {
    AST_BINOP_PLUS,    
    AST_BINOP_MINUS,    
    AST_BINOP_MUL,      
    AST_BINOP_DIV,      
    AST_BINOP_MOD,      
    AST_BINOP_EQ,       
    AST_BINOP_NE,
    AST_BINOP_LT,
    AST_BINOP_GT,
    AST_BINOP_LE,
    AST_BINOP_GE,
    AST_BINOP_AND,    
    AST_BINOP_OR,     
} ast_binop;

typedef enum {
    AST_UNOP_PLUS,   // int / float 
    AST_UNOP_MINUS,  // int / float 
    AST_UNOP_NOT,    // int 
    AST_UNOP_SIZEOP, 
    AST_UNOP_INC,
    AST_UNOP_DEC,
} ast_unop;
 
struct ast_expr_s {
    enum {
        EXPR_BINARY_OP,
        EXPR_UNARY_OP,
        EXPR_INCDEC,
        EXPR_VARIABLE,
        EXPR_FUNC_CALL,
        EXPR_CONSTANT,
        EXPR_GEN_EXPR,
        EXPR_TYPECAST,
    } expr_kind;
    union {
        struct {
            ast_expr left; 
            ast_binop op_type; 
            ast_expr right; 
        } expr_binary_op;

        struct { 
            ast_unop op_type;
            ast_expr operand; 
        } expr_unary_op;

        struct{
            ast_variable variable;
            ast_unop op;
        } expr_incdec;

        struct { 
            ast_variable variable;        
        } expr_var;

        struct { 
            ast_variable variable; 
            ast_gen_expr param_list; 
        } expr_func_call;

        struct {
            ast_constant constant;
        } expr_constant;

        struct {
            ast_gen_expr gen_expr;
        } expr_gen_expr;

        struct  {
            type typecast;
        } expr_typecast;
    } expr_type;
    int lineno;
};

struct ast_variable_s {
    enum{
        VAR_ARRAY,
        VAR_FIELD,
        VAR_DCLTYPE,
        VAR_THIS,
    } var_kind;
    union{
        struct{
            ast_variable variable;
            ast_gen_expr gen_expr;
        } array;
        struct{
            ast_variable variable;
            char* id;
        } field;
        struct{
            bool is_static;
            char* id;
        } dcltype;
    } var_type;
    int lineno;
};

struct ast_assignment_s {
    enum{
        ASSIGNMENT_REC,
        ASSIGNMENT_STR,
        ASSIGNMENT_EXPR,
    } ass_kind;
    union{
        struct {
            ast_variable variable;
            ast_assignment assignment;
        } rec;
        struct {
            ast_variable variable;
            char *str;
        } str;
        struct {
            ast_expr expr;
        } expr;
    } ass_type;
    int lineno;
};

struct ast_gen_expr_s{
    enum{
        GEN_EXPR_REC,
        GEN_EXPR_ASSIGNMENT,
        GEN_EXPR_EMPTY
    } gen_expr_kind;
    union{
        struct{
            ast_gen_expr general_expr1;
            ast_gen_expr general_expr2;
        } rec;
        struct{
            ast_assignment assignment;
        } assignment;
    } gen_expr_type;
    int lineno;
};

// init_variabledefs ( list -> [ast_init_variabledef] )
// variabledefs      ( list -> [ast_variabledef] )
struct ast_var_dcl_s {
    enum {
        VAR_DCL_GLOBAL,
        VAR_DCL_LOCAL
    } var_dcl_kind;
    union {
        struct {
            list init_variabledefs;  
        } global;
        struct {
            list variabledefs; 
        } local;
    } var_dcl_type;
    type typename;
    int lineno;
};

struct ast_init_variabledef_s {
    ast_variabledef variabledef;
    ast_initializer initializer;
    int lineno;
};

struct ast_func_dcl_s {
    enum{
        FD_SHORT,
        FD_FULL
    } fd_kind;
    union{
        struct{
            ast_short_func_dcl short_func_dcl;
        } fd_short;
        struct{
            ast_full_func_dcl full_func_dcl;
        } fd_full;
    } fd_type;
    int lineno;
};

struct ast_short_func_dcl_s {
    enum{
        SFD_SHORT_PAR,
        SFD_NOPAR,
    } sfd_kind;
    union{
        struct{
            ast_short_par_func_header sp_func_header;
        } short_par;
        struct{
            ast_func_header_start func_header;
        } nopar;
    } sfd_type;
    int lineno;
};

// ( list -> [ast_parameter] )
struct ast_short_par_func_header_s {
    ast_func_header_start func_header;
    list param_type_list;
    int lineno;
};

struct ast_full_func_dcl_s { 
    enum{
        FFD_FULL_PAR,
        FFD_NOPAR_CLASS,
        FFD_NOPAR,
    } ffd_kind;
    union{
        struct{
            ast_full_par_func_header fp_func_header;
        } full_par;
        struct{
            ast_class_func_header_start class_func_header;
        } nopar_class;
        struct{
            ast_func_header_start func_header;
        } nopar;
    } ffd_type;
    ast_block dcl_stmt;
    int lineno;
};

// ( list -> [ast_parameter] )
struct ast_full_par_func_header_s {
    enum {
        FPF_CLASS,
        FPF_NORMAL
    } fpf_kind;
    union {
        struct {
            ast_class_func_header_start class_func_header;
        } fpf_class;
        struct {
            ast_func_header_start func_header;
        } fpf_normal;
    } fpf_type;
    list param_list;
    int lineno;
};

struct ast_class_func_header_start_s {
    type return_type;
    char* class_id;
    char* id;
    int lineno;
};

struct ast_func_header_start_s {
    type return_type;
    char* id;
    int lineno;
};

struct ast_pass_variabledef_s {
    char* id;
    type dims_or_ref;
    int lineno;
};

struct ast_variabledef_s {
    char* id;
    type dims; 
    int lineno;
};

struct ast_parameter_s {
    type typename;
    type dims_or_ref;
    char* id;
    int lineno;
};

struct ast_constant_s {
    enum {
        C_CCONST,
        C_ICONST,
        C_FCONST,
    } c_kind;
    union {
        struct {
            char cconst;
        } c_cconst;
        struct {
            int iconst;
        } c_iconst;
        struct {
            float fconst;
        } c_fconst;
    } c_type;
    int lineno;
};

struct ast_dcl_s {
    int is_static;
    type typename;
    list variabledefs;
    int lineno;
};

struct ast_stmt_s {
    enum {
        STMT_EXPR,
        STMT_IF,
        STMT_WHILE,
        STMT_FOR,
        STMT_RETURN,
        STMT_IO,
        STMT_COMP,
        STMT_CONTINUE,
        STMT_BREAK,
        STMT_EMPTY,
    } stmt_kind;
    union {
        struct {
            ast_gen_expr gen_expr;
        } stmt_expr;
        struct {
            ast_gen_expr cond;
            ast_stmt then_branch;
            ast_stmt else_branch;
        } stmt_if;
        struct {
            ast_gen_expr cond;
            ast_stmt body;
        } stmt_while;
        struct {
            ast_gen_expr init; 
            ast_gen_expr cond;
            ast_gen_expr update;
            ast_stmt body;
        } stmt_for;
        struct {
            ast_gen_expr optexpr;
        } stmt_return;
        struct { 
            bool is_read;
            list io_lst;
        } stmt_io;
        struct {
            ast_block dcl_stmts;
        } stmt_comp;
    } stmt_type;
    int lineno;
};

struct ast_out_item_s {
    enum {
        O_ITEM_GEN_EXPR,
        O_ITEM_STRING,
    } o_item_kind;
    union {
        struct {
            ast_gen_expr gen_expr;
        } gen_expr;
        struct {
            char* str;
        } str;
    } o_item_type;
    int lineno;
};

// ========== Program Function ========== //
ast_program AST_program(list gdcl_list, ast_block main_func);

// ========== Global Decl Functions ========== //
ast_global_dcl AST_typedef_gdcl(ast_typedef_dcl typedef_dcl);
ast_global_dcl AST_const_gdcl(ast_const_dcl const_dcl);
ast_global_dcl AST_class_gdcl(ast_class_dcl class_dcl);
ast_global_dcl AST_gvar_gdcl(ast_var_dcl gvar_dcl);
ast_global_dcl AST_func_gdcl(ast_full_func_dcl func_dcl);

// ========== Dims Set Function ========== //
type AST_dims(type dims, type dim);

// ========== Struct Decl Functions ========== //
ast_typedef_dcl AST_typedef_dcl(type typename, char* id, type dims);
ast_const_dcl AST_const_dcl(type typename, list constdefs);
    ast_constdef AST_constdef(char* id, type dims, ast_init_value init_val);
ast_class_dcl AST_class_dcl(char* id, ast_class_body class_body);
    ast_class_body AST_class_body(char* parent_id, list members_methods);
    ast_member_or_method_w_acc AST_member_or_method_w_acc(access_tag acc, ast_member_or_method mom);
    ast_member_or_method AST_mom_member(ast_var_dcl var_dcl);
    ast_member_or_method AST_mom_method(ast_short_func_dcl short_func_dcl);
ast_var_dcl AST_gvar_dcl(type typename, list init_variabledefs);
ast_var_dcl AST_var_dcl(type typename, list variabledefs);

// SHORT FUNC DECL FUNCTIONS
ast_short_par_func_header AST_short_par_func_header(ast_func_header_start func_header, list param_type_list);
ast_short_func_dcl AST_short_func_dcl_short_par(ast_short_par_func_header sp_func_header);
ast_short_func_dcl AST_short_func_dcl_no_par(ast_func_header_start func_header);

// FULL FUNC DECL FUNCTIONS
ast_full_par_func_header AST_full_par_func_header_class(ast_class_func_header_start class_func_header, list param_list);
ast_full_par_func_header AST_full_par_func_header_normal(ast_func_header_start func_header, list param_list);
ast_full_func_dcl AST_full_func_dcl_full_par(ast_full_par_func_header fp_func_header, ast_block dcl_stmt);
ast_full_func_dcl AST_full_func_dcl_nopar_class(ast_class_func_header_start class_func_header, ast_block dcl_stmt);
ast_full_func_dcl AST_full_func_dcl_nopar(ast_func_header_start func_header, ast_block dcl_stmt);

// CLASS FUNC HEADER START FUNCTION
ast_class_func_header_start AST_class_func_header_start(type return_type, char* class_id, char* id);
// FUNC HEADER START FUNCTION
ast_func_header_start AST_func_header_start(type return_type, char* id);

// ========== Variable Type Functions ========== //
ast_variable AST_variable_array(ast_variable variable, ast_gen_expr general_expr);
ast_variable AST_variable_field(ast_variable variable, char* id);
ast_variable AST_variable_dcltype(bool is_static, char* id);
ast_variable AST_variable_this();

ast_variabledef AST_variabledef(char *id, type dims);
ast_pass_variabledef AST_pass_variabledef(ast_variabledef vardef, type ref, char *id);
ast_parameter AST_parameter(type typename, ast_pass_variabledef pass_var_def);
ast_parameter AST_parameter_type(type typename, type pass_dims);

// ========== Init Value Type Functions ========== //
ast_init_value AST_init_val_expr(ast_expr expr);
ast_init_value AST_init_val_array(list init_values);
ast_init_value AST_init_val_str(char* str);

ast_initializer AST_initializer_init_value(ast_init_value init_value);
ast_initializer AST_initializer_empty();

// ========== Expression Type Functions ========== //
ast_expr AST_expr_binary_op(char *op, ast_expr left, ast_expr right);
ast_expr AST_expr_unary_op(char *op, ast_expr operand);
ast_expr AST_expr_incdec(char *op, ast_variable variable);
ast_expr AST_expr_variable(ast_variable variable);
ast_expr AST_expr_func_call(ast_variable variable, ast_gen_expr expression_list);
ast_expr AST_expr_constant(ast_constant constant);
ast_expr AST_expr_gen_expr(ast_gen_expr gen_expr);
ast_expr AST_expr_typecast(type typecast);

// ========== Assignment Type Functions ========== //
ast_assignment AST_assignment_expr(ast_expr expr);
ast_assignment AST_assignment_rec(ast_variable variable, ast_assignment assignment);
ast_assignment AST_assignment_str(ast_variable variable, char  *str);

// ========== General Expr Type Functions ========== //
ast_gen_expr AST_gen_expr_rec(ast_gen_expr general_expr1, ast_gen_expr general_expr2);
ast_gen_expr AST_gen_expr_assignment(ast_assignment assignment);
ast_gen_expr AST_gen_expr_empty();

// ========== Block Functions ========== //
ast_block AST_dcl_stmt(list dcls, list stmts);
ast_dcl AST_dcl(bool is_static, type typename, list variabledefs);

// ========== Constant Type Functions ========== //
ast_constant AST_cconst(char cconst);
ast_constant AST_iconst(int iconst);
ast_constant AST_fconst(float fconst);

ast_init_variabledef AST_init_variabledef(ast_variabledef variabledef, ast_initializer initializer);

// ========== Statement Type Functions ========== //
ast_stmt AST_stmt_expr(ast_gen_expr gen_expr);
ast_stmt AST_stmt_if(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch);
ast_stmt AST_stmt_while(ast_gen_expr cond, ast_stmt body);
ast_stmt AST_stmt_for(ast_gen_expr init, ast_gen_expr cond, ast_gen_expr update, ast_stmt body);
ast_stmt AST_stmt_return(ast_gen_expr optexpr);
ast_stmt AST_stmt_io(list io_lst, bool is_read);
  ast_out_item AST_o_item_gen_expr(ast_gen_expr gen_expr);
  ast_out_item AST_o_item_str(char *str);
ast_stmt AST_stmt_comp(ast_block dcl_stmts);
ast_stmt AST_stmt_basic(int stmt_kind);

#endif /* AST_H */