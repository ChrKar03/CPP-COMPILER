#ifndef __DATASPACE_H__
#define __DATASPACE_H__

#include <stdbool.h>
#include <string.h>
#include "utils.h"
#include "types.h"

typedef struct ds_entry_s       *ds_entry;
typedef struct data_space_s     *data_space;

// Entry types in the data space
struct ds_entry_s {
    enum {
        DS_VAR,             // Local variable
        DS_PARAM,           // Function parameter
        DS_TEMP,            // Compiler-generated temporary
        DS_SAVED_RA,        // Saved return address (ra)
        DS_SAVED_FP,        // Saved frame pointer (s0/fp)
        DS_SAVED_REG,       // Other saved registers (s1-s11)
    } ds_kind;
    
    char *name;             // Variable name (NULL for temps/saved regs)
    type typename;          // Type of the entry
    type dims;              // Array dimensions (if any)
    
    int size;               // Size in bytes (4 for int, 1 for char, etc.)
    int offset;             // Offset from frame pointer (FP/s0)
                            // Negative for locals: [FP - offset]
                            // Positive for stack params: [FP + offset]
    
    int reg;                // For params: which a-register (0-7 for a0-a7)
                            // For saved: which s-register
                            // -1 if on stack
    
    init_value init_val;    // Initial value (for globals/statics/locals)
};

// Data space table for one function (RV32)
struct data_space_s {
    char *func_name;            // Function this belongs to
    
    list params;                // list<ds_entry> - parameters
    list locals;                // list<ds_entry> - local variables
    list temps;                 // list<ds_entry> - temporaries
    list saved_regs;            // list<ds_entry> - saved callee-saved registers
    
    int frame_size;             // Total stack frame size (16-byte aligned)
    int locals_size;            // Space for locals + temps
    int saved_regs_size;        // Space for ra, fp, and other saved regs
    
    // Track which s-registers we need to save (s0-s11)
    bool uses_s[12];            // s0 = fp (always used)
    
    int num_stack_params;       // Parameters beyond a0-a7 (passed on stack)
    int param_count;            // Total parameter count (for indexing)
};

// Global/static data space
typedef struct global_data_space_s      *global_data_space;

struct global_data_space_s {
    list globals;           // list<ds_entry> - global variables
    list statics;           // list<ds_entry> - static local variables
    list constants;         // list<ds_entry> - constants
    list string_literals;   // list<ds_entry> - string constants
    
    int globals_size;       // Total size of global data
    int statics_size;       // Total size of static data
    int constants_size;     // Total size of constants
};

extern global_data_space gds;


// ========== // Function Data Space (Rv32) // ========== //

// Create a new data space for a function
data_space DS_create(const char *func_name);

// Add a parameter to the data space
ds_entry DS_add_param(data_space ds, const char *name, type typename, type dims);

// Add a local variable to the data space
ds_entry DS_add_local(data_space ds, const char *name, type typename, type dims, init_value init);

// Add a temporary variable (for intermediate expression results)
ds_entry DS_add_temp(data_space ds, type typename);

// Mark that we use a callee-saved register (s1-s11)
// This will add space to save it in the prologue
void DS_use_saved_reg(data_space ds, int reg_num);

// Finalize the frame layout (call after all locals/temps added)
// Calculates final offsets and aligns frame to 16 bytes
void DS_finalize(data_space ds);

// Free data space memory
void DS_destroy(data_space ds);

// ========== // Global Data Space ////// ========== //

// Create the global data space (call once at startup)
global_data_space DS_create_global(void);

// Add a global variable
ds_entry DS_add_global(global_data_space gds, const char *name, type typename, type dims, init_value init);

ds_entry DS_add_uninit_global(global_data_space gds, const char *name, type typename, type dims);

// Add a static local variable
ds_entry DS_add_static(global_data_space gds, const char *func_name, const char *name, type typename, type dims);

// Add a constant
ds_entry DS_add_constant(global_data_space gds, const char *name, type typename, type dims, init_value init);

// Add a string literal (returns label name)
ds_entry DS_add_string_literal(global_data_space gds, const char *str);

// Free global data space
void DS_destroy_global(global_data_space gds);

// ========== // Helper Functions /////// ========== //

// Calculate size of a type (in bytes)
int calculate_type_size(type typename, type dims);

// Get alignment requirement for a type
int get_type_alignment(type typename);

// Register a function's data space for printing
void DS_register(data_space ds);

// Clear the list of registered data spaces
void DS_clear_all(void);

#endif // __DATASPACE_H__