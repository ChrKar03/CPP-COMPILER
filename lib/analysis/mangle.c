#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "mangle.h"
#include "symbols.h"
#include "hashtbl.h"

static char mangle_chr[] = {
    'V', // MANGLE_VAR
    'F', // MANGLE_FUNC
};

// ========== Helpers ========== //
void encode_name(const char *name, char *out) {
    char buf[MAX_MANGLED_NAME_LEN] = { '\0' };
    snprintf(buf, MAX_MANGLED_NAME_LEN, "%lu%s", strlen(name), name);
    strncat(out, buf, strlen(buf));
}

void encode_type(type typename, char *out) {
    if(!typename) 
        return; // will be triggered by arrays calling inner_type = NULL

    switch(typename->t_kind) {
        case TYPE_char: {
            strcat(out, "c");
            break;
        }
        case TYPE_int: {
            strcat(out, "i");
            break;
        }
        case TYPE_float: {
            strcat(out, "f");
            break;
        }
        case TYPE_void: {
            strcat(out, "v");
            break;
        }
        case TYPE_alias: {
            // could be LOOKUP_CURRENT_SCOPE since its already scope = 0 (mangling happens on mom)
            struct hashnode_s *type_node = SYMTBL_lookup(typename->t_type.t_alias.id, LOOKUP_ALL_SCOPES);     
            if(type_node && type_node->data->sym_kind == SYM_TYPEDEF) 
                encode_type(type_node->data->sym_type.sym_typedef.typename, out);
            else
                ERROR("Mangle | Unknown typedef type '%s'.\n", -1)
            break;
        }
        case TYPE_array: {
            strcat(out, "A");
            encode_type(typename->t_type.t_array.inner_type, out);
            break;
        }
        case TYPE_ref: {
            strcat(out, "&");
            break;
        }
        default: {
            ERROR("Mangle | Unknown type kind.\n", -1)
        }
    }
}

char *mangle(int kind, const char *class_id, const char *mom_id, list param_type_list) {
    char *result = xxx_calloc(MAX_MANGLED_NAME_LEN, sizeof(char));

    // Prefix
    snprintf(result, MAX_MANGLED_NAME_LEN, "_XXX_%c", mangle_chr[kind]);

    if (class_id) 
        encode_name(class_id, result);

    if (mom_id)
        encode_name(mom_id, result);

    // for funcs (overloading)
    if (kind == MANGLE_FUNC) {
        struct list_s *curr = param_type_list;
        while (curr) {
            ast_parameter param = (ast_parameter)curr->data;    
            encode_type(param->typename, result);
            if(param->dims_or_ref != NULL) 
                encode_type(param->dims_or_ref, result);

            curr = curr->next;
        }
    }

    #if(MANGLE_DEBUG)
        printf("Mangled name: %s\n", result);
    #endif

    return result;
}