#ifndef __SETTINGS_H__
#define __SETTINGS_H__

// set this to 0 to disable printf's
#define FLEX_DEBUG          0
#define AST_DEBUG           0
#define SEMANTICS_DEBUG     0
#define MANGLE_DEBUG        0
#define DATASPACE_DEBUG     0
#define IR_DEBUG            0

#define HASHTBL_DEBUG               0
#define HASHTBL_SHOW_INSERT         0
#define HASHTBL_SHOW_GET            0
#define HASHTBL_SHOW_GET_AS_TABLE   0

// Size definitions in bytes
#define INT_SIZE            4
#define FLOAT_SIZE          4
#define CHAR_SIZE           1
#define PTR_SIZE            8

#include <stdbool.h>

extern bool enable_warnings;

#endif /* __SETTINGS_H__ */