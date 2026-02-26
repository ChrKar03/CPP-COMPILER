#include "types.h"
#include "utils.h"
#include "ast.h"
#include "debug.h"
#include "dataspace.h"
#include <stdio.h>
#include <string.h>

static FILE *debug_file = NULL;
static int indent_level = 0;

#define INDENT_SIZE 2

// ========== Helper Functions ========== //

static void print_indent() {
    for (int i = 0; i < indent_level * INDENT_SIZE; i++) {
        fprintf(debug_file, " ");
    }
}

static void increase_indent() {
    indent_level++;
}

static void decrease_indent() {
    indent_level--;
}

// ========== Forward Declarations ========== //

static void dump_type(type t);
static void dump_expr(ast_expr expr);
static void dump_variable(ast_variable var);
static void dump_assignment(ast_assignment ass);
static void dump_gen_expr(ast_gen_expr gen_expr);
static void dump_stmt(ast_stmt stmt);
static void dump_block(ast_block block);
static void dump_constant(ast_constant c);
static void dump_init_value(ast_init_value init_val);
static void dump_initializer(ast_initializer init);
static void dump_global_dcl(ast_global_dcl gdcl);

// ========== Type Dump Functions ========== //

static void dump_type(type t) {
    if (!t) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "type {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "t_kind: ");
    switch(t->t_kind) {
        case TYPE_char: fprintf(debug_file, "TYPE_char\n"); break;
        case TYPE_int: fprintf(debug_file, "TYPE_int\n"); break;
        case TYPE_float: fprintf(debug_file, "TYPE_float\n"); break;
        case TYPE_void: fprintf(debug_file, "TYPE_void\n"); break;
        case TYPE_string: fprintf(debug_file, "TYPE_string\n"); break;
        case TYPE_unknown: fprintf(debug_file, "TYPE_unknown\n"); break;
        case TYPE_ref: fprintf(debug_file, "TYPE_ref\n"); break;
        case TYPE_alias: 
            fprintf(debug_file, "TYPE_alias\n");
            print_indent();
            fprintf(debug_file, "id: \"%s\"\n", t->t_type.t_alias.id);
            print_indent();
            fprintf(debug_file, "canonical: ");
            dump_type(t->t_type.t_alias.canonical);
            fprintf(debug_file, "\n");
            break;
        case TYPE_class:
            fprintf(debug_file, "TYPE_class\n");
            break;
        case TYPE_array:
            fprintf(debug_file, "TYPE_array\n");
            print_indent();
            fprintf(debug_file, "dim: %d\n", t->t_type.t_array.dim);
            print_indent();
            fprintf(debug_file, "inner_type: ");
            dump_type(t->t_type.t_array.inner_type);
            fprintf(debug_file, "\n");
            break;
        default: fprintf(debug_file, "UNKNOWN\n"); break;
    }
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Constant Dump Functions ========== //

static void dump_constant(ast_constant c) {
    if (!c) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_constant {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "c_kind: ");
    switch(c->c_kind) {
        case C_CCONST:
            fprintf(debug_file, "C_CCONST\n");
            print_indent();
            fprintf(debug_file, "cconst: '%c'\n", c->c_type.c_cconst.cconst);
            break;
        case C_ICONST:
            fprintf(debug_file, "C_ICONST\n");
            print_indent();
            fprintf(debug_file, "iconst: %d\n", c->c_type.c_iconst.iconst);
            break;
        case C_FCONST:
            fprintf(debug_file, "C_FCONST\n");
            print_indent();
            fprintf(debug_file, "fconst: %f\n", c->c_type.c_fconst.fconst);
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", c->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Init Value Dump Functions ========== //

static void dump_init_value(ast_init_value init_val) {
    if (!init_val) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_init_value {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "init_kind: ");
    switch(init_val->init_kind) {
        case INIT_EXPR:
            fprintf(debug_file, "INIT_EXPR\n");
            print_indent();
            fprintf(debug_file, "expr: ");
            dump_expr(init_val->init_type.init_expr.expr);
            fprintf(debug_file, "\n");
            break;
        case INIT_ARRAY:
            fprintf(debug_file, "INIT_ARRAY\n");
            print_indent();
            fprintf(debug_file, "init_values: [\n");
            increase_indent();
            list l = init_val->init_type.init_array.init_values;
            while (l) {
                print_indent();
                dump_init_value((ast_init_value)l->data);
                l = l->next;
                if (l) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
        case INIT_STRING:
            fprintf(debug_file, "INIT_STRING\n");
            print_indent();
            fprintf(debug_file, "str: \"%s\"\n", init_val->init_type.init_str.str);
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", init_val->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_initializer(ast_initializer init) {
    if (!init) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_initializer {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "init_kind: ");
    switch(init->init_kind) {
        case INIT_VALUE:
            fprintf(debug_file, "INIT_VALUE\n");
            print_indent();
            fprintf(debug_file, "init_value: ");
            dump_init_value(init->init_type.init_value.init_value);
            fprintf(debug_file, "\n");
            break;
        case INIT_EMPTY:
            fprintf(debug_file, "INIT_EMPTY\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", init->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Variable Dump Functions ========== //

static void dump_variable(ast_variable var) {
    if (!var) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_variable {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "var_kind: ");
    switch(var->var_kind) {
        case VAR_ARRAY:
            fprintf(debug_file, "VAR_ARRAY\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(var->var_type.array.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "gen_expr: ");
            dump_gen_expr(var->var_type.array.gen_expr);
            fprintf(debug_file, "\n");
            break;
        case VAR_FIELD:
            fprintf(debug_file, "VAR_FIELD\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(var->var_type.field.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "id: \"%s\"\n", var->var_type.field.id);
            break;
        case VAR_DCLTYPE:
            fprintf(debug_file, "VAR_DCLTYPE\n");
            print_indent();
            fprintf(debug_file, "is_static: %s\n", var->var_type.dcltype.is_static ? "true" : "false");
            print_indent();
            fprintf(debug_file, "id: \"%s\"\n", var->var_type.dcltype.id);
            break;
        case VAR_THIS:
            fprintf(debug_file, "VAR_THIS\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", var->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Expression Dump Functions ========== //

static void dump_expr(ast_expr expr) {
    if (!expr) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_expr {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "expr_kind: ");
    switch(expr->expr_kind) {
        case EXPR_BINARY_OP:
            fprintf(debug_file, "EXPR_BINARY_OP\n");
            print_indent();
            fprintf(debug_file, "left: ");
            dump_expr(expr->expr_type.expr_binary_op.left);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "op_type: ");
            switch(expr->expr_type.expr_binary_op.op_type) {
                case AST_BINOP_PLUS: fprintf(debug_file, "AST_BINOP_PLUS\n"); break;
                case AST_BINOP_MINUS: fprintf(debug_file, "AST_BINOP_MINUS\n"); break;
                case AST_BINOP_MUL: fprintf(debug_file, "AST_BINOP_MUL\n"); break;
                case AST_BINOP_DIV: fprintf(debug_file, "AST_BINOP_DIV\n"); break;
                case AST_BINOP_MOD: fprintf(debug_file, "AST_BINOP_MOD\n"); break;
                case AST_BINOP_EQ: fprintf(debug_file, "AST_BINOP_EQ\n"); break;
                case AST_BINOP_NE: fprintf(debug_file, "AST_BINOP_NE\n"); break;
                case AST_BINOP_LT: fprintf(debug_file, "AST_BINOP_LT\n"); break;
                case AST_BINOP_GT: fprintf(debug_file, "AST_BINOP_GT\n"); break;
                case AST_BINOP_LE: fprintf(debug_file, "AST_BINOP_LE\n"); break;
                case AST_BINOP_GE: fprintf(debug_file, "AST_BINOP_GE\n"); break;
                case AST_BINOP_AND: fprintf(debug_file, "AST_BINOP_AND\n"); break;
                case AST_BINOP_OR: fprintf(debug_file, "AST_BINOP_OR\n"); break;
            }
            print_indent();
            fprintf(debug_file, "right: ");
            dump_expr(expr->expr_type.expr_binary_op.right);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_UNARY_OP:
            fprintf(debug_file, "EXPR_UNARY_OP\n");
            print_indent();
            fprintf(debug_file, "op_type: ");
            switch(expr->expr_type.expr_unary_op.op_type) {
                case AST_UNOP_PLUS: fprintf(debug_file, "AST_UNOP_PLUS\n"); break;
                case AST_UNOP_MINUS: fprintf(debug_file, "AST_UNOP_MINUS\n"); break;
                case AST_UNOP_NOT: fprintf(debug_file, "AST_UNOP_NOT\n"); break;
                case AST_UNOP_SIZEOP: fprintf(debug_file, "AST_UNOP_SIZEOP\n"); break;
                case AST_UNOP_INC: fprintf(debug_file, "AST_UNOP_INC\n"); break;
                case AST_UNOP_DEC: fprintf(debug_file, "AST_UNOP_DEC\n"); break;
            }
            print_indent();
            fprintf(debug_file, "operand: ");
            dump_expr(expr->expr_type.expr_unary_op.operand);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_INCDEC:
            fprintf(debug_file, "EXPR_INCDEC\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(expr->expr_type.expr_incdec.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "op: ");
            switch(expr->expr_type.expr_incdec.op) {
                case AST_UNOP_INC: fprintf(debug_file, "AST_UNOP_INC\n"); break;
                case AST_UNOP_DEC: fprintf(debug_file, "AST_UNOP_DEC\n"); break;
                default: fprintf(debug_file, "UNKNOWN\n"); break;
            }
            break;
            
        case EXPR_VARIABLE:
            fprintf(debug_file, "EXPR_VARIABLE\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(expr->expr_type.expr_var.variable);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_FUNC_CALL:
            fprintf(debug_file, "EXPR_FUNC_CALL\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(expr->expr_type.expr_func_call.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "param_list: ");
            dump_gen_expr(expr->expr_type.expr_func_call.param_list);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_CONSTANT:
            fprintf(debug_file, "EXPR_CONSTANT\n");
            print_indent();
            fprintf(debug_file, "constant: ");
            dump_constant(expr->expr_type.expr_constant.constant);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_GEN_EXPR:
            fprintf(debug_file, "EXPR_GEN_EXPR\n");
            print_indent();
            fprintf(debug_file, "gen_expr: ");
            dump_gen_expr(expr->expr_type.expr_gen_expr.gen_expr);
            fprintf(debug_file, "\n");
            break;
            
        case EXPR_TYPECAST:
            fprintf(debug_file, "EXPR_TYPECAST\n");
            print_indent();
            fprintf(debug_file, "typecast: ");
            dump_type(expr->expr_type.expr_typecast.typecast);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", expr->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Assignment Dump Functions ========== //

static void dump_assignment(ast_assignment ass) {
    if (!ass) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_assignment {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "ass_kind: ");
    switch(ass->ass_kind) {
        case ASSIGNMENT_REC:
            fprintf(debug_file, "ASSIGNMENT_REC\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(ass->ass_type.rec.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "assignment: ");
            dump_assignment(ass->ass_type.rec.assignment);
            fprintf(debug_file, "\n");
            break;
        case ASSIGNMENT_STR:
            fprintf(debug_file, "ASSIGNMENT_STR\n");
            print_indent();
            fprintf(debug_file, "variable: ");
            dump_variable(ass->ass_type.str.variable);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "str: \"%s\"\n", ass->ass_type.str.str);
            break;
        case ASSIGNMENT_EXPR:
            fprintf(debug_file, "ASSIGNMENT_EXPR\n");
            print_indent();
            fprintf(debug_file, "expr: ");
            dump_expr(ass->ass_type.expr.expr);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", ass->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== General Expression Dump Functions ========== //

static void dump_gen_expr(ast_gen_expr gen_expr) {
    if (!gen_expr) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_gen_expr {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "gen_expr_kind: ");
    switch(gen_expr->gen_expr_kind) {
        case GEN_EXPR_REC:
            fprintf(debug_file, "GEN_EXPR_REC\n");
            print_indent();
            fprintf(debug_file, "general_expr1: ");
            dump_gen_expr(gen_expr->gen_expr_type.rec.general_expr1);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "general_expr2: ");
            dump_gen_expr(gen_expr->gen_expr_type.rec.general_expr2);
            fprintf(debug_file, "\n");
            break;
        case GEN_EXPR_ASSIGNMENT:
            fprintf(debug_file, "GEN_EXPR_ASSIGNMENT\n");
            print_indent();
            fprintf(debug_file, "assignment: ");
            dump_assignment(gen_expr->gen_expr_type.assignment.assignment);
            fprintf(debug_file, "\n");
            break;
        case GEN_EXPR_EMPTY:
            fprintf(debug_file, "GEN_EXPR_EMPTY\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", gen_expr->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Statement Dump Functions ========== //

static void dump_out_item(ast_out_item item) {
    if (!item) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_out_item {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "o_item_kind: ");
    switch(item->o_item_kind) {
        case O_ITEM_GEN_EXPR:
            fprintf(debug_file, "O_ITEM_GEN_EXPR\n");
            print_indent();
            fprintf(debug_file, "gen_expr: ");
            dump_gen_expr(item->o_item_type.gen_expr.gen_expr);
            fprintf(debug_file, "\n");
            break;
        case O_ITEM_STRING:
            fprintf(debug_file, "O_ITEM_STRING\n");
            print_indent();
            fprintf(debug_file, "str: \"%s\"\n", item->o_item_type.str.str);
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", item->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_stmt(ast_stmt stmt) {
    if (!stmt) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_stmt {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "stmt_kind: ");
    switch(stmt->stmt_kind) {
        case STMT_EXPR:
            fprintf(debug_file, "STMT_EXPR\n");
            print_indent();
            fprintf(debug_file, "gen_expr: ");
            dump_gen_expr(stmt->stmt_type.stmt_expr.gen_expr);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_IF:
            fprintf(debug_file, "STMT_IF\n");
            print_indent();
            fprintf(debug_file, "cond: ");
            dump_gen_expr(stmt->stmt_type.stmt_if.cond);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "then_branch: ");
            dump_stmt(stmt->stmt_type.stmt_if.then_branch);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "else_branch: ");
            dump_stmt(stmt->stmt_type.stmt_if.else_branch);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_WHILE:
            fprintf(debug_file, "STMT_WHILE\n");
            print_indent();
            fprintf(debug_file, "cond: ");
            dump_gen_expr(stmt->stmt_type.stmt_while.cond);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "body: ");
            dump_stmt(stmt->stmt_type.stmt_while.body);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_FOR:
            fprintf(debug_file, "STMT_FOR\n");
            print_indent();
            fprintf(debug_file, "init: ");
            dump_gen_expr(stmt->stmt_type.stmt_for.init);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "cond: ");
            dump_gen_expr(stmt->stmt_type.stmt_for.cond);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "update: ");
            dump_gen_expr(stmt->stmt_type.stmt_for.update);
            fprintf(debug_file, "\n");
            print_indent();
            fprintf(debug_file, "body: ");
            dump_stmt(stmt->stmt_type.stmt_for.body);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_RETURN:
            fprintf(debug_file, "STMT_RETURN\n");
            print_indent();
            fprintf(debug_file, "optexpr: ");
            dump_gen_expr(stmt->stmt_type.stmt_return.optexpr);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_IO:
            fprintf(debug_file, "STMT_IO\n");
            print_indent();
            fprintf(debug_file, "is_read: %s\n", stmt->stmt_type.stmt_io.is_read ? "true" : "false");
            print_indent();
            fprintf(debug_file, "io_lst: [\n");
            increase_indent();
            list io_list = stmt->stmt_type.stmt_io.io_lst;
            while (io_list) {
                print_indent();
                if (stmt->stmt_type.stmt_io.is_read) {
                    dump_variable((ast_variable)io_list->data);
                } else {
                    dump_out_item((ast_out_item)io_list->data);
                }
                io_list = io_list->next;
                if (io_list) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
            
        case STMT_COMP:
            fprintf(debug_file, "STMT_COMP\n");
            print_indent();
            fprintf(debug_file, "dcl_stmts: ");
            dump_block(stmt->stmt_type.stmt_comp.dcl_stmts);
            fprintf(debug_file, "\n");
            break;
            
        case STMT_CONTINUE:
            fprintf(debug_file, "STMT_CONTINUE\n");
            break;
            
        case STMT_BREAK:
            fprintf(debug_file, "STMT_BREAK\n");
            break;
            
        case STMT_EMPTY:
            fprintf(debug_file, "STMT_EMPTY\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", stmt->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Variable Definition Dump Functions ========== //

static void dump_variabledef(ast_variabledef vardef) {
    if (!vardef) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_variabledef {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", vardef->id);
    print_indent();
    fprintf(debug_file, "dims: ");
    dump_type(vardef->dims);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", vardef->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_init_variabledef(ast_init_variabledef init_vardef) {
    if (!init_vardef) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_init_variabledef {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "variabledef: ");
    dump_variabledef(init_vardef->variabledef);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "initializer: ");
    dump_initializer(init_vardef->initializer);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", init_vardef->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_parameter(ast_parameter param) {
    if (!param) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_parameter {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "typename: ");
    dump_type(param->typename);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "dims_or_ref: ");
    dump_type(param->dims_or_ref);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "id: %s\n", param->id ? param->id : "NULL");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", param->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Declaration Dump Functions ========== //

static void dump_dcl(ast_dcl dcl) {
    if (!dcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "is_static: %s\n", dcl->is_static ? "true" : "false");
    print_indent();
    fprintf(debug_file, "typename: ");
    dump_type(dcl->typename);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "variabledefs: [\n");
    increase_indent();
    list vars = dcl->variabledefs;
    while (vars) {
        print_indent();
        dump_variabledef((ast_variabledef)vars->data);
        vars = vars->next;
        if (vars) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", dcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_var_dcl(ast_var_dcl var_dcl) {
    if (!var_dcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_var_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "var_dcl_kind: ");
    switch(var_dcl->var_dcl_kind) {
        case VAR_DCL_GLOBAL:
            fprintf(debug_file, "VAR_DCL_GLOBAL\n");
            print_indent();
            fprintf(debug_file, "init_variabledefs: [\n");
            increase_indent();
            list init_vars = var_dcl->var_dcl_type.global.init_variabledefs;
            while (init_vars) {
                print_indent();
                dump_init_variabledef((ast_init_variabledef)init_vars->data);
                init_vars = init_vars->next;
                if (init_vars) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
        case VAR_DCL_LOCAL:
            fprintf(debug_file, "VAR_DCL_LOCAL\n");
            print_indent();
            fprintf(debug_file, "variabledefs: [\n");
            increase_indent();
            list vars = var_dcl->var_dcl_type.local.variabledefs;
            while (vars) {
                print_indent();
                dump_variabledef((ast_variabledef)vars->data);
                vars = vars->next;
                if (vars) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "typename: ");
    dump_type(var_dcl->typename);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", var_dcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_func_header_start(ast_func_header_start header) {
    if (!header) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_func_header_start {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "return_type: ");
    dump_type(header->return_type);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", header->id);
    print_indent();
    fprintf(debug_file, "lineno: %d\n", header->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_class_func_header_start(ast_class_func_header_start header) {
    if (!header) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_class_func_header_start {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "return_type: ");
    dump_type(header->return_type);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "class_id: \"%s\"\n", header->class_id);
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", header->id);
    print_indent();
    fprintf(debug_file, "lineno: %d\n", header->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_short_par_func_header(ast_short_par_func_header header) {
    if (!header) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_short_par_func_header {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "func_header: ");
    dump_func_header_start(header->func_header);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "param_type_list: [\n");
    increase_indent();
    list params = header->param_type_list;
    while (params) {
        print_indent();
        dump_parameter((ast_parameter)params->data);
        params = params->next;
        if (params) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", header->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_short_func_dcl(ast_short_func_dcl short_func) {
    if (!short_func) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_short_func_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "sfd_kind: ");
    switch(short_func->sfd_kind) {
        case SFD_SHORT_PAR:
            fprintf(debug_file, "SFD_SHORT_PAR\n");
            print_indent();
            fprintf(debug_file, "sp_func_header: ");
            dump_short_par_func_header(short_func->sfd_type.short_par.sp_func_header);
            fprintf(debug_file, "\n");
            break;
        case SFD_NOPAR:
            fprintf(debug_file, "SFD_NOPAR\n");
            print_indent();
            fprintf(debug_file, "func_header: ");
            dump_func_header_start(short_func->sfd_type.nopar.func_header);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", short_func->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_full_par_func_header(ast_full_par_func_header header) {
    if (!header) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_full_par_func_header {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "fpf_kind: ");
    switch(header->fpf_kind) {
        case FPF_CLASS:
            fprintf(debug_file, "FPF_CLASS\n");
            print_indent();
            fprintf(debug_file, "class_func_header: ");
            dump_class_func_header_start(header->fpf_type.fpf_class.class_func_header);
            fprintf(debug_file, "\n");
            break;
        case FPF_NORMAL:
            fprintf(debug_file, "FPF_NORMAL\n");
            print_indent();
            fprintf(debug_file, "func_header: ");
            dump_func_header_start(header->fpf_type.fpf_normal.func_header);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "param_list: [\n");
    increase_indent();
    list params = header->param_list;
    while (params) {
        print_indent();
        dump_parameter((ast_parameter)params->data);
        params = params->next;
        if (params) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", header->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_full_func_dcl(ast_full_func_dcl full_func) {
    if (!full_func) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_full_func_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "ffd_kind: ");
    switch(full_func->ffd_kind) {
        case FFD_FULL_PAR:
            fprintf(debug_file, "FFD_FULL_PAR\n");
            print_indent();
            fprintf(debug_file, "fp_func_header: ");
            dump_full_par_func_header(full_func->ffd_type.full_par.fp_func_header);
            fprintf(debug_file, "\n");
            break;
        case FFD_NOPAR_CLASS:
            fprintf(debug_file, "FFD_NOPAR_CLASS\n");
            print_indent();
            fprintf(debug_file, "class_func_header: ");
            dump_class_func_header_start(full_func->ffd_type.nopar_class.class_func_header);
            fprintf(debug_file, "\n");
            break;
        case FFD_NOPAR:
            fprintf(debug_file, "FFD_NOPAR\n");
            print_indent();
            fprintf(debug_file, "func_header: ");
            dump_func_header_start(full_func->ffd_type.nopar.func_header);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "dcl_stmt: ");
    dump_block(full_func->dcl_stmt);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", full_func->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Block Dump Functions ========== //

static void dump_block(ast_block block) {
    if (!block) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_block {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "b_kind: ");
    switch(block->b_kind) {
        case B_DCLS:
            fprintf(debug_file, "B_DCLS\n");
            print_indent();
            fprintf(debug_file, "dcls: [\n");
            increase_indent();
            list dcls = block->b_type.block_dcls.dcls;
            while (dcls) {
                print_indent();
                dump_dcl((ast_dcl)dcls->data);
                dcls = dcls->next;
                if (dcls) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
            
        case B_STMTS:
            fprintf(debug_file, "B_STMTS\n");
            print_indent();
            fprintf(debug_file, "stmts: [\n");
            increase_indent();
            list stmts = block->b_type.block_stmts.stmts;
            while (stmts) {
                print_indent();
                dump_stmt((ast_stmt)stmts->data);
                stmts = stmts->next;
                if (stmts) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
            
        case B_DCLS_STMTS:
            fprintf(debug_file, "B_DCLS_STMTS\n");
            print_indent();
            fprintf(debug_file, "dcls: [\n");
            increase_indent();
            dcls = block->b_type.block_dcls_stmts.dcls;
            while (dcls) {
                print_indent();
                dump_dcl((ast_dcl)dcls->data);
                dcls = dcls->next;
                if (dcls) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            print_indent();
            fprintf(debug_file, "stmts: [\n");
            increase_indent();
            stmts = block->b_type.block_dcls_stmts.stmts;
            while (stmts) {
                print_indent();
                dump_stmt((ast_stmt)stmts->data);
                stmts = stmts->next;
                if (stmts) fprintf(debug_file, ",");
                fprintf(debug_file, "\n");
            }
            decrease_indent();
            print_indent();
            fprintf(debug_file, "]\n");
            break;
            
        case B_EMPTY:
            fprintf(debug_file, "B_EMPTY\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", block->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Global Declaration Dump Functions ========== //

static void dump_typedef_dcl(ast_typedef_dcl typedef_dcl) {
    if (!typedef_dcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_typedef_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "typename: ");
    dump_type(typedef_dcl->typename);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", typedef_dcl->id);
    print_indent();
    fprintf(debug_file, "dims: ");
    dump_type(typedef_dcl->dims);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", typedef_dcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_constdef(ast_constdef constdef) {
    if (!constdef) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_constdef {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", constdef->id);
    print_indent();
    fprintf(debug_file, "dims: ");
    dump_type(constdef->dims);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "init_val: ");
    dump_init_value(constdef->init_val);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", constdef->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_const_dcl(ast_const_dcl const_dcl) {
    if (!const_dcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_const_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "typename: ");
    dump_type(const_dcl->typename);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "constdefs: [\n");
    increase_indent();
    list constdefs = const_dcl->constdefs;
    while (constdefs) {
        print_indent();
        dump_constdef((ast_constdef)constdefs->data);
        constdefs = constdefs->next;
        if (constdefs) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", const_dcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_member_or_method(ast_member_or_method mom) {
    if (!mom) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_member_or_method {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "mom_kind: ");
    switch(mom->mom_kind) {
        case MOM_MEMBER:
            fprintf(debug_file, "MOM_MEMBER\n");
            print_indent();
            fprintf(debug_file, "var_dcl: ");
            dump_var_dcl(mom->mom_type.member.var_dcl);
            fprintf(debug_file, "\n");
            break;
        case MOM_METHOD:
            fprintf(debug_file, "MOM_METHOD\n");
            print_indent();
            fprintf(debug_file, "short_func_dcl: ");
            dump_short_func_dcl(mom->mom_type.method.short_func_dcl);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", mom->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_member_or_method_w_acc(ast_member_or_method_w_acc mom_w_acc) {
    if (!mom_w_acc) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_member_or_method_w_acc {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "acc: ");
    switch(mom_w_acc->acc) {
        case ACCESS_PRIVATE: fprintf(debug_file, "ACCESS_PRIVATE\n"); break;
        case ACCESS_PROTECTED: fprintf(debug_file, "ACCESS_PROTECTED\n"); break;
        case ACCESS_PUBLIC: fprintf(debug_file, "ACCESS_PUBLIC\n"); break;
        case ACCESS_EMPTY: fprintf(debug_file, "ACCESS_EMPTY\n"); break;
        default: fprintf(debug_file, "UNKNOWN\n"); break;
    }
    
    print_indent();
    fprintf(debug_file, "mom: ");
    dump_member_or_method(mom_w_acc->mom);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", mom_w_acc->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_class_body(ast_class_body class_body) {
    if (!class_body) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_class_body {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "parent_id: %s\n", class_body->parent_id ? class_body->parent_id : "NULL");
    print_indent();
    fprintf(debug_file, "members_methods: [\n");
    increase_indent();
    list members = class_body->members_methods;
    while (members) {
        print_indent();
        dump_member_or_method_w_acc((ast_member_or_method_w_acc)members->data);
        members = members->next;
        if (members) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", class_body->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_class_dcl(ast_class_dcl class_dcl) {
    if (!class_dcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_class_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "id: \"%s\"\n", class_dcl->id);
    print_indent();
    fprintf(debug_file, "class_body: ");
    dump_class_body(class_dcl->class_body);
    fprintf(debug_file, "\n");
    print_indent();
    fprintf(debug_file, "lineno: %d\n", class_dcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

static void dump_global_dcl(ast_global_dcl gdcl) {
    if (!gdcl) {
        fprintf(debug_file, "NULL");
        return;
    }
    
    fprintf(debug_file, "ast_global_dcl {\n");
    increase_indent();
    
    print_indent();
    fprintf(debug_file, "gdcl_kind: ");
    switch(gdcl->gdcl_kind) {
        case GDCL_TYPEDEF:
            fprintf(debug_file, "GDCL_TYPEDEF\n");
            print_indent();
            fprintf(debug_file, "typedef_dcl: ");
            dump_typedef_dcl(gdcl->gdcl_type.gdcl_typedef.typedef_dcl);
            fprintf(debug_file, "\n");
            break;
        case GDCL_CONST:
            fprintf(debug_file, "GDCL_CONST\n");
            print_indent();
            fprintf(debug_file, "const_dcl: ");
            dump_const_dcl(gdcl->gdcl_type.gdcl_const.const_dcl);
            fprintf(debug_file, "\n");
            break;
        case GDCL_CLASS:
            fprintf(debug_file, "GDCL_CLASS\n");
            print_indent();
            fprintf(debug_file, "class_dcl: ");
            dump_class_dcl(gdcl->gdcl_type.gdcl_class.class_dcl);
            fprintf(debug_file, "\n");
            break;
        case GDCL_GVAR:
            fprintf(debug_file, "GDCL_GVAR\n");
            print_indent();
            fprintf(debug_file, "gvar_dcl: ");
            dump_var_dcl(gdcl->gdcl_type.gdcl_gvar.gvar_dcl);
            fprintf(debug_file, "\n");
            break;
        case GDCL_FUNC:
            fprintf(debug_file, "GDCL_FUNC\n");
            print_indent();
            fprintf(debug_file, "func_dcl: ");
            dump_full_func_dcl(gdcl->gdcl_type.gdcl_func.func_dcl);
            fprintf(debug_file, "\n");
            break;
    }
    
    print_indent();
    fprintf(debug_file, "lineno: %d\n", gdcl->lineno);
    
    decrease_indent();
    print_indent();
    fprintf(debug_file, "}");
}

// ========== Program Dump Functions ========== //

static void dump_program(ast_program prog) {
    if (!prog) {
        fprintf(debug_file, "NULL PROGRAM\n");
        return;
    }
    
    fprintf(debug_file, "ast_program [\n");
    increase_indent();
    
    list funcs = prog->gdcls;
    while (funcs) {
        print_indent();
        dump_global_dcl((ast_global_dcl)funcs->data);
        funcs = funcs->next;
        if (funcs) fprintf(debug_file, ",");
        fprintf(debug_file, "\n");
    }
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    
    print_indent();
    fprintf(debug_file, "main_stmts: [\n");
    increase_indent();
    if (prog->main_block) {
        print_indent();
        dump_block((ast_block)prog->main_block);
    } else
        fprintf(debug_file, ",");
        
    fprintf(debug_file, "\n");
    decrease_indent();
    print_indent();
    fprintf(debug_file, "]\n");
    
    print_indent();
}

// ========== Public API ========== //

void AST_dump(ast_program prog, const char *filename) {
    if (filename) {
        debug_file = fopen(filename, "w");
        if (!debug_file) {
            fprintf(stderr, "Error: Could not open file '%s' for writing\n", filename);
            return;
        }
    } else {
        debug_file = stdout;
    }
    
    indent_level = 0;
    dump_program(prog);
    
    if (filename) {
        fclose(debug_file);
        printf("AST dump written to '%s'\n", filename);
    }
    
    debug_file = NULL;
}

// ========== Debug Functions ========== //

static const char *ds_kind_str[] = {
    "VAR",
    "PARAM", 
    "TEMP",
    "SAVED_RA",
    "SAVED_FP",
    "SAVED_REG"
};

// List to store all function data spaces
static list all_data_spaces = NULL;

// Register a function's data space for later printing
void DS_register(data_space ds) {
    if (ds)
        all_data_spaces = list_add(all_data_spaces, ds);
}
// Helper function to print init_value
static void print_init_value_to_str(init_value init, type typename, char *out_str, size_t out_size) {
    if (!init) {
        snprintf(out_str, out_size, "-");
        return;
    }
    
    switch (init->init_kind) {
        case INIT_VALUE_EXPR:
            // Check the type to print correctly
            if (typename) {
                switch (typename->t_kind) {
                    case TYPE_float:
                        snprintf(out_str, out_size, "= %.4f", init->init_type.expr.val.float_value);
                        break;
                    case TYPE_char:
                        snprintf(out_str, out_size, "= '%c'", init->init_type.expr.val.char_value);
                        break;
                    case TYPE_int:
                    default:
                        snprintf(out_str, out_size, "= %d", init->init_type.expr.val.int_value);
                        break;
                }
            } else {
                snprintf(out_str, out_size, "= %d", init->init_type.expr.val.int_value);
            }
            break;
            
        case INIT_VALUE_ARRAY:
            snprintf(out_str, out_size, "= {...}");
            break;
        
        case INIT_VALUE_STRING:
            snprintf(out_str, out_size, "= \"%.8s%s\"", 
                     init->init_type.str.str.str_value,
                     strlen(init->init_type.str.str.str_value) > 8 ? "..." : "");
            break;
            
        default:
            snprintf(out_str, out_size, "= (?)");
            break;
    }
}

// Print a single function's data space
static void DS_print_function(FILE *out, data_space ds) {
    if (!ds) return;
    
    // Define column widths
    #define FUNC_LINE_WIDTH 71
    #define COL_KIND     10
    #define COL_NAME     16
    #define COL_SIZE     8
    #define COL_OFFSET   10
    #define COL_REG      6
    #define COL_INIT     16
    
    char line_buf[128];
    
    fprintf(out, "\n┌────────────────────────────────────────────────────────────────────────┐\n");
    
    snprintf(line_buf, sizeof(line_buf), "Function: %s", ds->func_name);
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    fprintf(out, "├────────────────────────────────────────────────────────────────────────┤\n");
    
    snprintf(line_buf, sizeof(line_buf), "Frame size: %d bytes (16-byte aligned)", ds->frame_size);
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), "Saved regs: %d bytes", ds->saved_regs_size);
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), "Locals:     %d bytes", ds->locals_size);
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), "Stack params: %d", ds->num_stack_params);
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    fprintf(out, "├────────────────────────────────────────────────────────────────────────┤\n");
    
    snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*s %-*s %-*s %-*s",
             COL_KIND, "Kind",
             COL_NAME, "Name", 
             COL_SIZE, "Size",
             COL_OFFSET, "Offset",
             COL_REG, "Reg",
             COL_INIT, "Init Value");
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    fprintf(out, "│ ---------- ---------------- -------- ---------- ------ ----------------│\n");
    
    // Print saved registers
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "--- Saved Registers ---");
    
    snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
             COL_KIND, "SAVED_RA",
             COL_NAME, "ra",
             COL_SIZE, 4,
             COL_OFFSET, "[FP-4]",
             COL_REG, "ra",
             COL_INIT, "-");
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
             COL_KIND, "SAVED_FP",
             COL_NAME, "s0",
             COL_SIZE, 4,
             COL_OFFSET, "[FP-8]",
             COL_REG, "s0",
             COL_INIT, "-");
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
    
    list curr = ds->saved_regs;
    while (curr) {
        ds_entry e = curr->data;
        char offset_str[16];
        snprintf(offset_str, sizeof(offset_str), "[FP%d]", e->offset);
        char reg_str[8];
        snprintf(reg_str, sizeof(reg_str), "s%d", e->reg);
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
                 COL_KIND, ds_kind_str[e->ds_kind],
                 COL_NAME, "-",
                 COL_SIZE, e->size,
                 COL_OFFSET, offset_str,
                 COL_REG, reg_str,
                 COL_INIT, "-");
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print parameters
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "--- Parameters ---");
    curr = ds->params;
    if (!curr) {
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "(none)");
    }
    while (curr) {
        ds_entry e = curr->data;
        char offset_str[16];
        char reg_str[8];
        if (e->reg >= 0) {
            snprintf(offset_str, sizeof(offset_str), "(reg)");
            snprintf(reg_str, sizeof(reg_str), "a%d", e->reg);
        } else {
            snprintf(offset_str, sizeof(offset_str), "[FP+%d]", e->offset);
            snprintf(reg_str, sizeof(reg_str), "-");
        }
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
                 COL_KIND, ds_kind_str[e->ds_kind],
                 COL_NAME, e->name ? e->name : "(null)",
                 COL_SIZE, e->size,
                 COL_OFFSET, offset_str,
                 COL_REG, reg_str,
                 COL_INIT, "-");
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print locals
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "--- Local Variables ---");
    curr = ds->locals;
    if (!curr) {
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "(none)");
    }
    while (curr) {
        ds_entry e = curr->data;
        char offset_str[16];
        char init_str[32] = "-";
        snprintf(offset_str, sizeof(offset_str), "[FP%d]", e->offset);
        print_init_value_to_str(e->init_val, e->typename, init_str, sizeof(init_str));
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
                 COL_KIND, ds_kind_str[e->ds_kind],
                 COL_NAME, e->name ? e->name : "(null)",
                 COL_SIZE, e->size,
                 COL_OFFSET, offset_str,
                 COL_REG, "-",
                 COL_INIT, init_str);
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print temps
    fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "--- Temporaries ---");
    curr = ds->temps;
    if (!curr) {
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, "(none)");
    }
    while (curr) {
        ds_entry e = curr->data;
        char offset_str[16];
        snprintf(offset_str, sizeof(offset_str), "[FP%d]", e->offset);
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*s %-*s %-*s",
                 COL_KIND, ds_kind_str[e->ds_kind],
                 COL_NAME, e->name ? e->name : "(null)",
                 COL_SIZE, e->size,
                 COL_OFFSET, offset_str,
                 COL_REG, "-",
                 COL_INIT, "-");
        fprintf(out, "│ %-*s│\n", FUNC_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    fprintf(out, "└────────────────────────────────────────────────────────────────────────┘\n");
    
    #undef FUNC_LINE_WIDTH
    #undef COL_KIND
    #undef COL_NAME
    #undef COL_SIZE
    #undef COL_OFFSET
    #undef COL_REG
    #undef COL_INIT
}

// Print global data space
static void DS_print_global_section(FILE *out, global_data_space gds) {
    if (!gds) return;
    
    #define GLOB_LINE_WIDTH 71
    #define GCOL_SECTION 10
    #define GCOL_NAME    24
    #define GCOL_SIZE    8
    #define GCOL_OFFSET  8
    #define GCOL_INIT    16
    
    char line_buf[128];
    
    fprintf(out, "\n┌────────────────────────────────────────────────────────────────────────┐\n");
    fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, "Global Data Space");
    fprintf(out, "├────────────────────────────────────────────────────────────────────────┤\n");
    
    snprintf(line_buf, sizeof(line_buf), ".data   (globals):         %d bytes", gds->globals_size);
    fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), ".bss    (uninitialized):   %d bytes", gds->statics_size);
    fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
    
    snprintf(line_buf, sizeof(line_buf), ".rodata (constants):       %d bytes", gds->constants_size);
    fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
    
    fprintf(out, "├────────────────────────────────────────────────────────────────────────┤\n");
    
    snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*s %-*s %-*s",
             GCOL_SECTION, "Section",
             GCOL_NAME, "Name",
             GCOL_SIZE, "Size",
             GCOL_OFFSET, "Offset",
             GCOL_INIT, "Init Value");
    fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
    
    fprintf(out, "│ ---------- ------------------------ -------- -------- ---------------- │\n");
    
    int has_entries = 0;
    
    // Print globals (.data)
    list curr = gds->globals;
    while (curr) {
        has_entries = 1;
        ds_entry e = curr->data;
        char init_str[32] = "-";
        print_init_value_to_str(e->init_val, e->typename, init_str, sizeof(init_str));
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*d %-*s",
                 GCOL_SECTION, ".data",
                 GCOL_NAME, e->name ? e->name : "(null)",
                 GCOL_SIZE, e->size,
                 GCOL_OFFSET, e->offset,
                 GCOL_INIT, init_str);
        fprintf(out,"│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print statics (.bss)
    curr = gds->statics;
    while (curr) {
        has_entries = 1;
        ds_entry e = curr->data;
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*d %-*s",
                 GCOL_SECTION, ".bss",
                 GCOL_NAME, e->name ? e->name : "(null)",
                 GCOL_SIZE, e->size,
                 GCOL_OFFSET, e->offset,
                 GCOL_INIT, "-");
        fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print constants (.rodata)
    curr = gds->constants;
    while (curr) {
        has_entries = 1;
        ds_entry e = curr->data;
        char init_str[32] = "-";
        print_init_value_to_str(e->init_val, e->typename, init_str, sizeof(init_str));
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*d %-*s",
                 GCOL_SECTION, ".rodata",
                 GCOL_NAME, e->name ? e->name : "(null)",
                 GCOL_SIZE, e->size,
                 GCOL_OFFSET, e->offset,
                 GCOL_INIT, init_str);
        fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    // Print string literals (.rodata)
    curr = gds->string_literals;
    while (curr) {
        has_entries = 1;
        ds_entry e = curr->data;
        char init_str[32] = "-";
        print_init_value_to_str(e->init_val, e->typename, init_str, sizeof(init_str));
        
        snprintf(line_buf, sizeof(line_buf), "%-*s %-*s %-*d %-*d %-*s",
                 GCOL_SECTION, ".rodata",
                 GCOL_NAME, e->name ? e->name : "(null)",
                 GCOL_SIZE, e->size,
                 GCOL_OFFSET, e->offset,
                 GCOL_INIT, init_str);
        fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, line_buf);
        curr = curr->next;
    }
    
    if (!has_entries) {
        fprintf(out, "│ %-*s│\n", GLOB_LINE_WIDTH, "(empty)");
    }
    
    fprintf(out, "└────────────────────────────────────────────────────────────────────────┘\n");
    
    #undef GLOB_LINE_WIDTH
    #undef GCOL_SECTION
    #undef GCOL_NAME
    #undef GCOL_SIZE
    #undef GCOL_OFFSET
    #undef GCOL_INIT
}

// Main print function - prints everything
void DS_dump(const char *filename) {
    FILE *out = filename ? fopen(filename, "w") : stdout;
    if (!out) {
        perror("Failed to open file");
        return;
    }
    
    fprintf(out, "\n");
    fprintf(out, "╔════════════════════════════════════════════════════════════════════════╗\n");
    fprintf(out, "║                         DATA SPACE DUMP                                ║\n");
    fprintf(out, "╚════════════════════════════════════════════════════════════════════════╝\n");
    
    // Print global data space first
    DS_print_global_section(out, gds);
    
    // Print all registered function data spaces
    list curr = all_data_spaces;
    while (curr) {
        data_space ds = curr->data;
        DS_print_function(out, ds);
        curr = curr->next;
    }
    
    fprintf(out, "\n══════════════════════════════════════════════════════════════════════════\n");
    fprintf(out, "Total functions: %d\n", list_size(all_data_spaces));
    fprintf(out, "══════════════════════════════════════════════════════════════════════════\n\n");
    
    if (filename && out != stdout)
        fclose(out);
}

// Clear all registered data spaces (call at cleanup)
void DS_clear_all(void) {
    all_data_spaces = NULL;  // Actual memory freed by DS_destroy calls
}
