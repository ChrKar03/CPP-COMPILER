#ifndef __SYMBOLS_H__
#define __SYMBOLS_H__

#include "utils.h"
#include "ast.h"

typedef enum {
    LOOKUP_CURRENT_SCOPE,
    LOOKUP_ALL_SCOPES,
    LOOKUP_GLOBAL_SCOPE,
} lookup_kind;

typedef struct symtbl_entry_s       *symtbl_entry;
typedef struct hashtbl              *symbol_table;

typedef struct class_member_s       *class_member;
typedef struct class_method_s       *class_method;

extern int scope;
extern symbol_table symtbl;

struct symtbl_entry_s {
    enum {
        SYM_TYPEDEF,
        SYM_CONST,
        SYM_VAR,           
        SYM_CLASS, 
        SYM_FUNC,
        SYM_PARAM,
    } sym_kind;

    union {
        struct {
            type typename; 
            type dims;
            int lineno;
        } sym_typedef;

        struct {
            type typename;
            type dims;

            // keeps all const data 
            init_value data;

            int lineno;
        } sym_const;

        struct {
            type typename;  
            type dims;       // full combined dimensions
            type var_dims;   // variable's own dimensions (print messages) 

            bool is_init;
            int lineno;
        } sym_var;

        // list [member_or_method_w_acc]
        struct {
            struct hashnode_s* parent_class; // NULL if no parent

            list members; // list [class_member]
            list methods; // list [class_method]
                
            int size;
            int lineno;
        } sym_class;

        struct {       
            list param_list;
            type return_type;

            // Declaration vs Definition tracking
            bool is_declared;        // Have we seen a declaration?
            bool is_defined;         // Have we seen the definition (body)?
       
            int declare_lineno;
            int defined_lineno;
        } sym_func;

        struct {
            type typename;       
            type dims_or_ref;

            bool is_used;
            int lineno;
        } sym_param;
    } sym_type;
};

struct class_member_s {
    list var_dcl;                   // list of symtbl_entry (variables)
    access_tag access;              // public/private/protected
};

struct class_method_s {
    struct hashnode_s* short_func_dcl;      // one node (function)
    access_tag access;                      // public/private/protected
};

void SYMTBL_create();
void SYMTBL_destroy();
struct hashnode_s* SYMTBL_insert(const char* name);
struct hashnode_s* SYMTBL_lookup(const char* name, lookup_kind kind);
void SYMTBL_clear_scope();

#endif // SYMBOLS_H