#include "types.h"
#include "hashtbl.h"
#include "utils.h"
#include "symbols.h"
#include <string.h>

// used in < standard_type > rule
type type_basic(int token) {
   	type result = xxx_malloc(sizeof(struct type_s));
	switch(token){
		case TYPE_char:
			result->t_kind = TYPE_char;
			break;
		case TYPE_int: 
			result->t_kind = TYPE_int;
			break;
		case TYPE_float: 
			result->t_kind = TYPE_float;
			break;
		case TYPE_void:
			result->t_kind = TYPE_void;
			break;
		default:
			result->t_kind = TYPE_unknown;
	};
   	return result;
}

type type_string() {
   type result = xxx_malloc(sizeof(struct type_s));
   result->t_kind = TYPE_string;
   return result;
}

// used in < pass_dims: REFER > rule
// might delete (type typename) arg, we made typename outside
type type_ref() {
   type result = xxx_malloc(sizeof(struct type_s));
   result->t_kind = TYPE_ref;
   return result;
}

// used in < typename: ID > rule
type type_custom(char *id) {
	type result = xxx_malloc(sizeof(struct type_s));

	struct hashnode_s *id_node = SYMTBL_lookup(id, LOOKUP_GLOBAL_SCOPE);
	if (id_node && id_node->data->sym_kind == SYM_CLASS) {
		result->t_kind = TYPE_class;
		result->t_type.t_class.node = id_node;
	}	
	else {
		result->t_kind = TYPE_alias;
		result->t_type.t_alias.id = id;
		result->t_type.t_alias.canonical = NULL;
	}

	return result;
}

// used in < dim > rule
type type_array(int dim) {
	type node = xxx_malloc(sizeof(struct type_s));

	node->t_kind = TYPE_array;
	node->t_type.t_array.dim = dim;
	
	// we need this to be null for proper dim building in AST_dims
	node->t_type.t_array.inner_type = NULL;

	return node;
}

int type_sizeof(type typename) {
	switch(typename->t_kind) {
		case TYPE_char:
			return CHAR_SIZE;
		case TYPE_int:
			return INT_SIZE;
		case TYPE_float:
			return FLOAT_SIZE;
		case TYPE_void:
			return 0;
		case TYPE_string:
			return PTR_SIZE; // pointer size
		case TYPE_ref:
			return PTR_SIZE; // pointer size
		case TYPE_alias:
			// size unknown at this point
			return 0;
		case TYPE_array:
			// size unknown at this point
			return 0;
		default:
			return 0;
	}
}

// ========== Bin Operation Type Check ========== //
bool bin_addop_mulop_type_check(expr_eval expr1_eval, expr_eval expr2_eval) {
    return is_numeric_type(expr1_eval->result_type) && is_numeric_type(expr2_eval->result_type);
}

bool bin_and_or_type_check(expr_eval expr1_eval, expr_eval expr2_eval) {
	return (is_int_type(expr1_eval->result_type) && is_int_type(expr2_eval->result_type));
}

bool bin_mod_type_check(expr_eval expr1_eval, expr_eval expr2_eval) {
    return is_int_type(expr1_eval->result_type) && is_int_type(expr2_eval->result_type);
}

bool bin_eq_type_check(expr_eval expr1_eval, expr_eval expr2_eval) {
	return (is_same_type(expr1_eval->result_type, expr2_eval->result_type)
			|| (is_numeric_type(expr1_eval->result_type) && 
			    is_numeric_type(expr2_eval->result_type)));
}

// ========== Bin Operation Type Set ========== //
void bin_addop_mulop_type_set(expr_eval res, expr_eval expr1_eval, expr_eval expr2_eval) {
	if(is_float_type(expr1_eval->result_type) || is_float_type(expr2_eval->result_type))
		float_set(res->result_type);
	else
		int_set(res->result_type);
}

// ========== Unary Operation Type Check ========== //
bool un_addop_type_check(expr_eval expr_eval) {
	return is_numeric_type(expr_eval->result_type);
}

bool un_not_type_check(expr_eval expr_eval) {
	return is_int_type(expr_eval->result_type);
}

// ========== Unary Operation Type Set ========== //
void un_addop_type_set(expr_eval res, expr_eval expr) {
	res->result_type->t_kind = expr->result_type->t_kind;
}

// check dims are matching
bool check_dims(init_value init_val, type dims) {
    switch(init_val->init_kind) {
        case INIT_VALUE_EXPR:
            return (dims == NULL);

        case INIT_VALUE_ARRAY: {
			// printf("Checking array dims...\n");
            if(dims->t_kind != TYPE_array) 
                return false;
			// printf("Array dims type is array...\n");
            type inner_dims = dims->t_type.t_array.inner_type;

			// Put < in the comparison because its ok not to fill all array elements, just check that
			// the lower bound
            if(dims->t_type.t_array.dim != DYNAMIC_DIMS && dims->t_type.t_array.dim < init_val->init_type.array.init_values->elems) 
                return false;
			// printf("Array dims size matches...\n");
            list curr = init_val->init_type.array.init_values->children;
            while (curr) {
				// printf("Checking inner dims...\n");
                if(!check_dims(curr->data, inner_dims)) 
                    return false;
                curr = curr->next;
            }
            return true;
        }

        case INIT_VALUE_STRING:
			return ((dims->t_kind == TYPE_array) &&
       			(dims->t_type.t_array.dim >= strlen(init_val->init_type.str.str.str_value) + 1));
    }

	return false;
}