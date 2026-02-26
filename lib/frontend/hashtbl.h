#ifndef __HASHTBL_H__
#define __HASHTBL_H__

#include <stdlib.h>
#include <stdbool.h>
#include "symbols.h"
#include "settings.h"

typedef size_t hash_size;

struct hashnode_s {
	char *key;
	symtbl_entry data;
	int scope;
	struct hashnode_s *next;
};

typedef struct hashtbl {
	hash_size size;
	struct hashnode_s **nodes;
	hash_size (*hashfunc)(const char *);
} HASHTBL;

HASHTBL *hashtbl_create(hash_size size, hash_size (*hashfunc)(const char *));
void hashtbl_destroy(HASHTBL *hashtbl);
struct hashnode_s* hashtbl_insert(HASHTBL *hashtbl, const char *key, int scope);
int hashtbl_remove(HASHTBL *hashtbl, const char *key,int scope);
void *hashtbl_get(HASHTBL *hashtbl, int scope);
struct hashnode_s* hashtbl_lookup_at_scope(HASHTBL *hashtbl, const char *key, int scope);
struct hashnode_s* hashtbl_lookup_all_scopes(HASHTBL *hashtbl,  const char *key, int scope);

#endif // HASHTBL_H
