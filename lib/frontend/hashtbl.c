#include "hashtbl.h"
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

HASHTBL *hashtbl_create(hash_size size, hash_size (*hashfunc)(const char *)) {
	HASHTBL *hashtbl = xxx_malloc(sizeof(HASHTBL));

	if(!(hashtbl->nodes=calloc(size, sizeof(struct hashnode_s*)))) {
		free(hashtbl);
		return NULL;
	}

	hashtbl->size=size;

	if(hashfunc) hashtbl->hashfunc=hashfunc;
	else hashtbl->hashfunc=def_hashfunc;

	return hashtbl;
}

void hashtbl_destroy(HASHTBL *hashtbl) {
	hash_size n;
	struct hashnode_s *node, *oldnode;
	
	for(n = 0; n < hashtbl->size; ++n) {
		node = hashtbl->nodes[n];
		while(node) {
			free(node->key);
			free(node->data);
			oldnode = node;
			node = node->next;
			free(oldnode);
		}
	}
	free(hashtbl->nodes);
	free(hashtbl);
}

struct hashnode_s* hashtbl_insert(HASHTBL *hashtbl, const char *key, int scope) {
	struct hashnode_s *node;
	hash_size hash = hashtbl->hashfunc(key)%hashtbl->size;

	node = xxx_malloc(sizeof(struct hashnode_s));
	node->key = mystrdup(key);
	node->data = NULL;
	node->scope = scope;
	node->next = hashtbl->nodes[hash];
	hashtbl->nodes[hash]=node;

	// initialize symtbl_entry
	symtbl_entry entry = xxx_malloc(sizeof(struct symtbl_entry_s));
	node->data = entry;

	#if(HASHTBL_DEBUG && HASHTBL_SHOW_INSERT)
        printf("HASHTBL_INSERT(): KEY = %s, HASH = %ld,  \t, SCOPE = %d\n", key, hash, scope);
    #endif

	return node;
}

struct hashnode_s* hashtbl_lookup_at_scope(HASHTBL *hashtbl, const char *key, int scope) {
	struct hashnode_s *node;
	hash_size hash = hashtbl->hashfunc(key)%hashtbl->size;

	node = hashtbl->nodes[hash];

	while(node) {
		if((!strcmp(node->key, key)) && (node->scope == scope)) {
			return node;
		}
		node = node->next;
	}

	return NULL;
}

struct hashnode_s* hashtbl_lookup_all_scopes(HASHTBL *hashtbl,  const char *key, int scope) {
	struct hashnode_s *node;
	hash_size hash = hashtbl->hashfunc(key)%hashtbl->size;

	node=hashtbl->nodes[hash];

	while(node) {
		if((!strcmp(node->key, key)) && (node->scope <= scope))
			return node;

		node = node->next;
	}

	return NULL;
}

int hashtbl_remove(HASHTBL *hashtbl, const char *key,int scope) {
	struct hashnode_s *node, *prevnode=NULL;
	hash_size hash = hashtbl->hashfunc(key)%hashtbl->size;

	node=hashtbl->nodes[hash];
	while(node) {
		if((!strcmp(node->key, key)) && (node->scope == scope)) {
			free(node->key);
			free(node->data);
			if(prevnode) prevnode->next = node->next;
			else hashtbl->nodes[hash] = node->next;
			free(node);
			return 0;
		}
		prevnode = node;
		node = node->next;
	}

	return -1;
}

void *hashtbl_get(HASHTBL *hashtbl, int scope) {
	int rem;
	hash_size n;
	struct hashnode_s *node, *oldnode;
		
    int found = 0;
        
	for(n=0; n<hashtbl->size; ++n) {
		node=hashtbl->nodes[n];
		while(node) {
			if(node->scope == scope) {
                if(HASHTBL_DEBUG && HASHTBL_SHOW_GET){
                    if(HASHTBL_SHOW_GET_AS_TABLE){
                        if(!found){
                            printf("-------------- Scope %-2d ---------------\n", scope);
                            printf("Name------------------ Value-----------\n");
                            found++;
                        }
                        printf("%-22s %-16s\n", node->key, (char*)node->data);
                    }else{
                        printf("HASHTBL_GET():\tSCOPE = %d, KEY = %s,  \tDATA = %s\n", node->scope, node->key, (char*)node->data);
                    }
                }
				oldnode = node;
				node = node->next;
				rem = hashtbl_remove(hashtbl, oldnode->key, scope);
			}else
				node=node->next;
		}
	}
	
    if(HASHTBL_DEBUG && HASHTBL_SHOW_GET && HASHTBL_SHOW_GET_AS_TABLE && found){
        printf("---------- End of Scope %-2d ------------\n\n", scope);
    }
	if (rem == -1 && HASHTBL_DEBUG && HASHTBL_SHOW_GET && !HASHTBL_SHOW_GET_AS_TABLE )
		printf("HASHTBL_GET():\tThere are no elements in the hash table with this scope!\n\t\tSCOPE = %d\n", scope);
	
	return NULL;
}