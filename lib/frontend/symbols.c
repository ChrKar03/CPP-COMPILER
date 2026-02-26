#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "types.h"
#include "symbols.h"
#include "ast.h"
#include "hashtbl.h"

symbol_table symtbl;

int scope = 0;

void SYMTBL_create() { 
    if(!(symtbl = hashtbl_create(10, NULL)))
        ERROR("Failed to create symbol table");
}

void SYMTBL_destroy() { 
    hashtbl_destroy(symtbl);
}

struct hashnode_s* SYMTBL_insert(const char* name) {
    return hashtbl_insert(symtbl, name, scope);
}

struct hashnode_s* SYMTBL_lookup(const char* name, lookup_kind kind) {
    switch(kind) {
        case LOOKUP_CURRENT_SCOPE:
            return hashtbl_lookup_at_scope(symtbl, name, scope);
        case LOOKUP_ALL_SCOPES:
            return hashtbl_lookup_all_scopes(symtbl, name, scope);
        case LOOKUP_GLOBAL_SCOPE:
            return hashtbl_lookup_at_scope(symtbl, name, 0);
    }
    return NULL;
}

void SYMTBL_clear_scope() {
	hashtbl_get(symtbl, scope);
}