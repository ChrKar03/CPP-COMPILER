#ifndef __TYPES_H__
#define __TYPES_H__

#include <stdbool.h>
#include "utils.h"
#include "settings.h"

#define is_same_type(t1, t2)            (t1->t_kind == t2->t_kind)
#define is_numeric_type(t)              (t->t_kind == TYPE_int || t->t_kind == TYPE_float)

#define is_int_type(t)                  (t->t_kind == TYPE_int)
#define is_float_type(t)                (t->t_kind == TYPE_float)

#define int_set(res_type)               res_type->t_kind = TYPE_int
#define float_set(res_type)             res_type->t_kind = TYPE_float

#define compare_alias_ids(t1, t2)        (strcmp(t1->t_type.t_alias.id, t2->t_type.t_alias.id) == 0)
#define compare_class_ids(t1, t2)        (strcmp(t1->t_type.t_class.node->key, t2->t_type.t_class.node->key) == 0)

#define DYNAMIC_DIMS                    -1

typedef struct type_s                   *type;
typedef struct expr_eval_s              *expr_eval; 
typedef struct init_value_s             *init_value;
typedef struct init_values_s            *init_values;

// Updating t_kind requires updating reverse_type_kind[] in types.c

typedef enum {                                
    TYPE_char,                        
    TYPE_int,                        
    TYPE_float,                      
    TYPE_void,                       
    TYPE_string,
    TYPE_unknown,                     
    TYPE_ref,                        
    TYPE_alias,   
    TYPE_class,                             
    TYPE_array,                     
} t_kind;

struct type_s {  
    t_kind t_kind;

    union {
        struct {
            int dim;
            type inner_type;
        } t_array;
        struct {
            const char *id;
            type canonical;  // Resolved base type (for typedefs)
        } t_alias;
        struct {
            struct hashnode_s *node;  // Direct pointer to SYM_CLASS (faster lookup)
        } t_class;
    } t_type;
};

typedef union {
    int int_value;
    float float_value;
    char char_value;
    char* str_value;
} values;

struct expr_eval_s {
    type result_type;           // Type of the expression result
    
    bool is_lvalue;             // Can be assigned to (variable, array element, etc.)
    bool is_constant;           // Compile-time constant
    
    // For lvalues: reference to the variable/location
    struct hashnode_s* symbol;  // NULL for rvalues/temporaries
    
    // For constant expressions: the computed value
    values constant_val;        // Only valid if is_constant = true
};

struct init_value_s {
    enum { 
        INIT_VALUE_EXPR,
        INIT_VALUE_ARRAY,
        INIT_VALUE_STRING,
    } init_kind;
    union {
        struct {
            values val;
        } expr;
        struct {
            init_values init_values;
        } array;
        struct {
            values str;
        } str;
    } init_type;
};

// list (init_value)
struct init_values_s {
    int elems;
    list children;
};

// ========== Type Struct Set Functions ========== //
type type_basic(int token);
type type_string();
type type_ref();
type type_custom(char *id);
type type_array(int dim);

// ========== Binop Check Functions ========== //
bool bin_addop_mulop_type_check(expr_eval expr1_eval, expr_eval expr2_eval);
bool bin_and_or_type_check(expr_eval expr1_eval, expr_eval expr2_eval);
bool bin_mod_type_check(expr_eval expr1_eval, expr_eval expr2_eval);
bool bin_eq_type_check(expr_eval expr1_eval, expr_eval expr2_eval);


// ========== Binop Set Function ========== //
void bin_addop_mulop_type_set(expr_eval res, expr_eval expr1_eval, expr_eval expr2_eval);

// ========== Unary Check Functions ========== //
bool un_addop_type_check(expr_eval expr_eval);
bool un_not_type_check(expr_eval expr_eval);
bool un_incdec_type_check(expr_eval expr_eval);

// ========== Unary Set Functions ========== //
void un_addop_type_set(expr_eval res, expr_eval expr);

// may move this to utils.c later
bool check_dims(init_value init_val, type dims);

#endif