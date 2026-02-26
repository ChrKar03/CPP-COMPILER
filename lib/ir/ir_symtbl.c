#include "ir_symtbl.h"
#include "utils.h"
#include <string.h>
#include <stdio.h>

static char *mystrdup(const char *s) {
    char *b = xxx_malloc(strlen(s)+1);
    strcpy(b, s);
    return b;
}

static hash_size def_hashfunc(const char *key) {
    hash_size hash = 0;
    while(*key) hash += (unsigned char)*key++;
    return hash;
}

IR_HASHTBL *ir_symtbl_create(hash_size size, hash_size (*hashfunc)(const char *)) {
    IR_HASHTBL *hashtbl = xxx_malloc(sizeof(IR_HASHTBL));
    
    if(!(hashtbl->nodes = calloc(size, sizeof(ir_hashnode*)))) {
        free(hashtbl);
        return NULL;
    }
    
    hashtbl->size = size;
    hashtbl->hashfunc = hashfunc ? hashfunc : def_hashfunc;
    
    return hashtbl;
}

void ir_symtbl_destroy(IR_HASHTBL *hashtbl) {
    hash_size n;
    ir_hashnode *node, *oldnode;
    
    for(n = 0; n < hashtbl->size; ++n) {
        node = hashtbl->nodes[n];
        while(node) {
            free(node->key);
            oldnode = node;
            node = node->next;
            free(oldnode);
        }
    }
    free(hashtbl->nodes);
    free(hashtbl);
}

ir_hashnode* ir_symtbl_insert_local(IR_HASHTBL *hashtbl, const char *key, 
                                     Instruction *inst, int scope) {
    ir_hashnode *node;
    hash_size hash = hashtbl->hashfunc(key) % hashtbl->size;
    
    node = xxx_malloc(sizeof(ir_hashnode));
    node->key = mystrdup(key);
    node->kind = ENTRY_LOCAL;
    node->data.alloca_inst = inst;
    node->scope = scope;
    node->next = hashtbl->nodes[hash];
    hashtbl->nodes[hash] = node;
    
    return node;
}

ir_hashnode* ir_symtbl_insert_global(IR_HASHTBL *hashtbl, const char *key, 
                                      Value *global) {
    ir_hashnode *node;
    hash_size hash = hashtbl->hashfunc(key) % hashtbl->size;
    
    node = xxx_malloc(sizeof(ir_hashnode));
    node->key = mystrdup(key);
    node->kind = ENTRY_GLOBAL;
    node->data.global_val = global;
    node->scope = -1;  // Globals always at scope -1
    node->next = hashtbl->nodes[hash];
    hashtbl->nodes[hash] = node;
    
    return node;
}

ir_hashnode* ir_symtbl_lookup(IR_HASHTBL *hashtbl, const char *key, int scope) {
    hash_size hash = hashtbl->hashfunc(key) % hashtbl->size;
    ir_hashnode *node = hashtbl->nodes[hash];
    
    while(node) {
        // Match key and ensure scope is accessible
        // scope -1 (global) is accessible from anywhere
        if((!strcmp(node->key, key)) && (node->scope <= scope)) {
            return node;
        }
        node = node->next;
    }
    
    return NULL;
}

void ir_symtbl_clear_scope(IR_HASHTBL *hashtbl, int scope) {
    // NEVER clear global scope (-1)
    if (scope == -1) return;
    
    hash_size n;
    ir_hashnode *node, *prevnode, *nextnode;
    
    for(n = 0; n < hashtbl->size; ++n) {
        prevnode = NULL;
        node = hashtbl->nodes[n];
        
        while(node) {
            nextnode = node->next;
            
            if(node->scope == scope) {
                // Remove this node
                if(prevnode) {
                    prevnode->next = node->next;
                } else {
                    hashtbl->nodes[n] = node->next;
                }
                
                free(node->key);
                free(node);
            } else {
                prevnode = node;
            }
            
            node = nextnode;
        }
    }
}