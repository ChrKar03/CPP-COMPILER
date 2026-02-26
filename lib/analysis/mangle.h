#ifndef __MANGLE_H__
#define __MANGLE_H__

// 5+1+(3+256)*2+10 theoretical max size (double that)
// (e.g) _XXX_F1A6myfunciic  function-method class-A method myfunc (int, int, char)


// <MangledName> ::= "_XXX_" <Kind> <QualifiedName>(<TypeSigs>)?
// <QualifiedName> ::= { <NameLen><Name> }+
// for funcs: <TypeSigs> ::= { (<dim_or_ref>)? <TypeSig> }+    

/*
 * <Kind>:    
 * variable:    V 
 * function:    F 
 */

/* <TypeSig>:
 * char:        c 
 * int:         i
 * float:       f
 * void:        v
 */

 /* <dim_or_ref>: 
  * array:      A
  * ref:        &
  */
 
// NameLen: Length of the Name (1 byte)
// Name: Identifier (NameLen bytes)
// ReturnType: Single byte representing return type
// ParamType: Single byte representing parameter type


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utils.h"

typedef enum {
    MANGLE_VAR = 0,
    MANGLE_FUNC,
} mangle_kind;

char *mangle(int kind, const char *class_id, const char *mom_id, list param_type_list);

#endif /* __MANGLE_H__ */