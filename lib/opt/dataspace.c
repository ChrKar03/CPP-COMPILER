#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dataspace.h"
#include "hashtbl.h"
#include "symbols.h"
#include "debug.h"

static int string_literal_counter = 0;

static int temp_counter = 0;

global_data_space gds;

data_space DS_create(const char *func_name) {
    data_space ds = xxx_malloc(sizeof(struct data_space_s));
    ds->func_name = strdup(func_name);
    ds->params = NULL;
    ds->locals = NULL;
    ds->temps = NULL;
    ds->saved_regs = NULL;
    
    ds->frame_size = 0;
    ds->locals_size = 0;
    ds->saved_regs_size = 8;    
    
    memset(ds->uses_s, false, sizeof(ds->uses_s));
    ds->uses_s[0] = true;       // s0 (fp) always used
    
    ds->num_stack_params = 0;
    ds->param_count = 0;
    
    return ds;
}

// Add a parameter to the data space
ds_entry DS_add_param(data_space ds, const char *name, type typename, type dims) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_PARAM;
    entry->name = name ? strdup(name) : NULL;
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->init_val = NULL;
    
    int param_index = ds->param_count;
    ds->param_count++;
    
    if (param_index < 8) {
        //  register a0-a7
        entry->reg = param_index;   
        entry->offset = 0;         
    } else {
       
        entry->reg = -1;
        entry->offset = (param_index - 8) * 4;
        ds->num_stack_params++;
    }
    
    ds->params = list_add(ds->params, entry);
    return entry;
}

// Add a local variable to the data space
ds_entry DS_add_local(data_space ds, const char *name, type typename, type dims, init_value init) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;
    entry->name = name ? strdup(name) : NULL;
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->reg = -1;           
    entry->init_val = init;

    int aligned_size = (entry->size + 3) & ~3;

    ds->locals_size += aligned_size;

    entry->offset = ds->locals_size;

    ds->locals = list_add(ds->locals, entry);
    return entry;
}

// Add a temporary variable to the data space
ds_entry DS_add_temp(data_space ds, type typename) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_TEMP;

    // Generate temp name
    char temp_name[32];
    snprintf(temp_name, sizeof(temp_name), "_t%d", temp_counter++);
    entry->name = strdup(temp_name);

    entry->typename = typename;
    entry->dims = NULL;
    entry->size = calculate_type_size(typename, NULL);
    entry->reg = -1;
    entry->init_val = NULL;

    int aligned_size = (entry->size + 3) & ~3;

    ds->locals_size += aligned_size;

    entry->offset = ds->locals_size;

    ds->temps = list_add(ds->temps, entry);
    return entry;
}

void DS_use_saved_reg(data_space ds, int reg_num) {
    if (reg_num < 0 || reg_num > 11) return;

    // s0 is always used (frame pointer), skip it
    if (reg_num == 0) return;

    if (!ds->uses_s[reg_num]) {
        ds->uses_s[reg_num] = true;
        ds->saved_regs_size += 4;   // Each saved register is 4 bytes (RV32)
    
        // Create entry for the saved register
        ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
        entry->ds_kind = DS_SAVED_REG;
        entry->name = NULL;
        entry->typename = NULL;
        entry->dims = NULL;
        entry->size = 4;
        entry->reg = reg_num;
        entry->init_val = NULL;
        // Offset will be calculated in DS_finalize
        entry->offset = 0;

        ds->saved_regs = list_add(ds->saved_regs, entry);
    }
}

void DS_finalize(data_space ds) {

    int saved_offset = -8;
    list curr = ds->saved_regs;
    while (curr) {
        ds_entry entry = curr->data;
        saved_offset -= 4;
        entry->offset = saved_offset;
        curr = curr->next;
    }
    
    int local_offset = 0;
    curr = ds->locals;
    while (curr) {
        ds_entry entry = curr->data;
        int aligned_size = (entry->size + 3) & ~3;
        local_offset += aligned_size;
        entry->offset = -(ds->saved_regs_size + local_offset);
        curr = curr->next;
    }
    
    // Recalculate temp offsets (continue from locals)
    curr = ds->temps;
    while (curr) {
        ds_entry entry = curr->data;
        int aligned_size = (entry->size + 3) & ~3;
        local_offset += aligned_size;
        entry->offset = -(ds->saved_regs_size + local_offset);
        curr = curr->next;
    }
    
    // Frame size = saved registers + locals + temps
    ds->frame_size = ds->saved_regs_size + ds->locals_size;
    
    // Align to 16 bytes (RISC-V calling convention)
    ds->frame_size = (ds->frame_size + 15) & ~15;
}

// Destroy the data space and free memory
void DS_destroy(data_space ds) {
    if (!ds) return;
    
    // Free parameter entries
    list curr = ds->params;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    // Free local entries
    curr = ds->locals;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    // Free temp entries
    curr = ds->temps;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    curr = ds->saved_regs;
    while (curr) {
        ds_entry entry = curr->data;
        free(entry);
        curr = curr->next;
    }
    
    if (ds->func_name) free(ds->func_name);
    free(ds);
}

// ========== // Global Data Space ////// ========== //

global_data_space DS_create_global(void) {
    global_data_space gds = xxx_malloc(sizeof(struct global_data_space_s));
    gds->globals = NULL;
    gds->statics = NULL;
    gds->constants = NULL;
    gds->string_literals = NULL;
    
    gds->globals_size = 0;
    gds->statics_size = 0;
    gds->constants_size = 0;
    
    return gds;
}

ds_entry DS_add_uninit_global(global_data_space gds, const char *name, type typename, type dims) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;
    entry->name = name ? strdup(name) : NULL;
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->reg = -1;
    entry->init_val = NULL;  // No initializer
    
    int alignment = get_type_alignment(typename);
    gds->statics_size = (gds->statics_size + alignment - 1) & ~(alignment - 1);
    
    entry->offset = gds->statics_size;
    gds->statics_size += entry->size;
    
    gds->statics = list_add(gds->statics, entry);  
    return entry;
}

ds_entry DS_add_global(global_data_space gds, const char *name, type typename, type dims, init_value init) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;
    entry->name = name ? strdup(name) : NULL;
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->reg = -1;
    entry->init_val = init;
    
    int alignment = get_type_alignment(typename);
    gds->globals_size = (gds->globals_size + alignment - 1) & ~(alignment - 1);
    
    entry->offset = gds->globals_size;
    gds->globals_size += entry->size;
    
    gds->globals = list_add(gds->globals, entry);
    return entry;
}

// Add a static variable
ds_entry DS_add_static(global_data_space gds, const char *func_name, const char *name, type typename, type dims) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;
    
    char mangled[256];
    snprintf(mangled, sizeof(mangled), "%s.%s", func_name, name);
    entry->name = strdup(mangled);
    
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->reg = -1;
    entry->init_val = NULL;
    
   
    int alignment = get_type_alignment(typename);
    gds->statics_size = (gds->statics_size + alignment - 1) & ~(alignment - 1);
    
    entry->offset = gds->statics_size;
    gds->statics_size += entry->size;
    
    gds->statics = list_add(gds->statics, entry);
    return entry;
}

// Add a constant
ds_entry DS_add_constant(global_data_space gds, const char *name, type typename, type dims, init_value init) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;  
    entry->name = name ? strdup(name) : NULL;
    entry->typename = typename;
    entry->dims = dims;
    entry->size = calculate_type_size(typename, dims);
    entry->reg = -1;
    entry->init_val = init;
    
    int alignment = get_type_alignment(typename);
    gds->constants_size = (gds->constants_size + alignment - 1) & ~(alignment - 1);
    
    entry->offset = gds->constants_size;
    gds->constants_size += entry->size;
    
    gds->constants = list_add(gds->constants, entry);
    return entry;
}

// Add a string literal
ds_entry DS_add_string_literal(global_data_space gds, const char *str) {
    ds_entry entry = xxx_malloc(sizeof(struct ds_entry_s));
    entry->ds_kind = DS_VAR;
    
    // Generate label name
    char label[32];
    snprintf(label, sizeof(label), ".LC%d", string_literal_counter++);
    entry->name = strdup(label);
    
    entry->typename = NULL;  // String type
    entry->dims = NULL;
    entry->size = strlen(str) + 1;  // Include null terminator
    entry->reg = -1;
    
    // Store the string content
    entry->init_val = xxx_malloc(sizeof(struct init_value_s));
    entry->init_val->init_kind = INIT_VALUE_STRING;
    entry->init_val->init_type.str.str.str_value = strdup(str);
    
    entry->offset = gds->constants_size;
    gds->constants_size += entry->size;
    
    // Align to 4 bytes for next entry
    gds->constants_size = (gds->constants_size + 3) & ~3;
    
    gds->string_literals = list_add(gds->string_literals, entry);
    return entry;
}

// Destroy the global data space and free memory
void DS_destroy_global(global_data_space gds) {
    if (!gds) return;
    
    // Free all entries in each list
    list curr = gds->globals;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    curr = gds->statics;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    curr = gds->constants;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        free(entry);
        curr = curr->next;
    }
    
    curr = gds->string_literals;
    while (curr) {
        ds_entry entry = curr->data;
        if (entry->name) free(entry->name);
        if (entry->init_val) {
            if (entry->init_val->init_type.str.str.str_value)
                free(entry->init_val->init_type.str.str.str_value);
            free(entry->init_val);
        }
        free(entry);
        curr = curr->next;
    }
    
    free(gds);
}

// ========== // Helper Functions /////// ========== //

int calculate_type_size(type typename, type dims) {
    if (!typename) return 4;  
    
    int base_size;
    
    switch (typename->t_kind) {
        case TYPE_char:
            base_size = 1;
            break;
        case TYPE_int:
            base_size = 4;
            break;
        case TYPE_float:
            base_size = 4;
            break;
        case TYPE_void:
            base_size = 0;
            break;
        case TYPE_class: {
            struct hashnode_s *class_node = typename->t_type.t_class.node;
            if (class_node && class_node->data)
                base_size = class_node->data->sym_type.sym_class.size;
            else
                base_size = 4; 
            break;
        }
        case TYPE_alias: {
            type resolved = typename->t_type.t_alias.canonical;
            if (resolved)
                return calculate_type_size(resolved, dims);
            else
                base_size = 4; 
            break;
        }
        default:
            base_size = 4;
            break;
    }
    
    int total_elements = 1;
    type d = dims;
    while (d && d->t_kind == TYPE_array) {
        int dim_size = d->t_type.t_array.dim;
        if (dim_size > 0)
            total_elements *= dim_size;
        else if (dim_size == -1)
            total_elements *= 1;  
        d = d->t_type.t_array.inner_type;
    }
    
    return base_size * total_elements;
}

int get_type_alignment(type typename) {
    if (!typename) return 4;
    
    switch (typename->t_kind) {
        case TYPE_char:
            return 1;
        case TYPE_int:
        case TYPE_float:
            return 4;
        case TYPE_class:
            return 4;  
        case TYPE_alias: {
            type resolved = typename->t_type.t_alias.canonical;
            if (resolved)
                return get_type_alignment(resolved);
            return 4;
        }
        default:
            return 4;
    }
}