#include "settings.h"
#include "types.h"
#include "semantic.h"
#include "ast.h"
#include "dataspace.h"

static char rev_type[][10] = {
    "char", // TYPE_char
    "int", // TYPE_int
    "float", // TYPE_float
    "void", // TYPE_void
    "string", // TYPE_string
    "unknown", // TYPE_unknown
    "r", // TYPE_ref
    "a", // TYPE_alias
    "c", // TYPE_class
    "A",  // TYPE_array
}; 

static char rev_acc_type[][10] = {
    "private",   // ACCESS_PRIVATE
    "protected", // ACCESS_PROTECTED
    "public",    // ACCESS_PUBLIC
    "empty",     // ACCESS_EMPTY
};

struct sem_context_s {
    struct hashnode_s* current_class;
    struct hashnode_s* current_function;
    list curr_call_params;
    bool in_method;
    bool this_used;

    // need it in return type checking
    type return_type;
    data_space current_ds;
};

int sem_error_count = 0;

static struct hashnode_s* create_func_node (
    const char *insert_id,
    ast_func_header_start func_header,
    int lineno,
    bool is_definition
);

struct hashnode_s* search_class_member(struct hashnode_s *class_node, const char *id, int *access);
struct hashnode_s* search_class_method(struct hashnode_s *class_node, const char* func_id, list param_lst, bool *func_found, int *access);

static struct hashnode_s* search_class_member_or_method (
    struct hashnode_s* class_node, 
    const char* id, 
    sem_context ctx,
    bool *func_found,
    int *access
);

static bool is_expr_initialized(expr_eval eval);
bool compare_param_lists(list param_list1, list param_list2);
static list convert_expr_evals_to_params(list expr_eval_lst);
static type get_symbol_typename(symtbl_entry entry);
static type get_symbol_dims(symtbl_entry entry);

type resolve_function_return_type(type return_type, int lineno);
bool types_match(type type1, type dims1, type type2, type dims2);

void print_dims(type dims); // debug helper
void dims_to_string(type dims, char *buffer, size_t size); // error message prettyfier
type copy_dims(type dims); // deep copy of dimensions

void format_type_string_r(type t, symtbl_entry var_entry, char *output, size_t output_size);

static bool check_array_assignability (
    ast_variable variable,
    type dims,
    type typename,
    symtbl_entry entry,
    int lineno
);

type resolve_typedef(type t);

ast_block SEM_main_traverse(ast_block dcl_stmts) {
    struct sem_context_s main_ctx = {
        .current_class = NULL,
        .curr_call_params = NULL,
        .in_method = false,
        .this_used = false,
        .return_type = type_basic(TYPE_int),
        .current_ds = DS_create("main")
    };

    increase_scope();

    SEM_dcl_stmt_traverse(dcl_stmts, &main_ctx);

    decrease_scope();

    DS_finalize(main_ctx.current_ds);
    DS_register(main_ctx.current_ds); 

    return dcl_stmts;
}

void SEM_typedef_insert(ast_typedef_dcl typedef_dcl) {
    if(!typedef_dcl) return;

    struct hashnode_s* node = SYMTBL_lookup(typedef_dcl->id, LOOKUP_GLOBAL_SCOPE); 
    if(node)
        ERROR("Redefinition of typedef '%s'.\n", typedef_dcl->id);
    
    node = SYMTBL_insert(typedef_dcl->id);
    
    node->data->sym_kind = SYM_TYPEDEF;
    node->data->sym_type.sym_typedef.typename = typedef_dcl->typename;
    node->data->sym_type.sym_typedef.dims = typedef_dcl->dims;
}

void SEM_const_insert(ast_const_dcl const_dcl) {
    if(!const_dcl) return;
    SEM_constdefs_traverse(const_dcl->constdefs, const_dcl->typename);
}

void SEM_constdefs_traverse(list constdefs, type typename) {
    if (!constdefs) return;

    list curr = constdefs;
    while (curr) {
        SEM_constdef_traverse(curr->data, typename);
        curr = curr->next;
    }
}

void SEM_constdef_traverse(ast_constdef constdef, type typename) {
    if(!constdef) return;
  
    struct hashnode_s* node = SYMTBL_lookup(constdef->id, LOOKUP_GLOBAL_SCOPE); // scope=0
    if(node)
        ERROR("Redefinition of const '%s'.\n", constdef->id);
    
    node = SYMTBL_insert(constdef->id);
    
    node->data->sym_kind = SYM_CONST;
    node->data->sym_type.sym_const.typename = typename;
    node->data->sym_type.sym_const.dims = constdef->dims;

    init_value result = SEM_init_value_traverse(constdef->init_val, typename, constdef->dims);
    if(!check_dims(result, constdef->dims))
        ERROR("Initializer dimensions do not match variable dimensions.\n")

    node->data->sym_type.sym_const.data = result;

    DS_add_constant(gds, constdef->id, typename, constdef->dims, result);
}

void SEM_class_insert(ast_class_dcl class_dcl) {
    if (!class_dcl) return;
    
    struct hashnode_s* class_node = SYMTBL_lookup(class_dcl->id, LOOKUP_GLOBAL_SCOPE); // looks scope=0
    if(class_node)
        ERROR("Redefinition of class '%s'.\n", class_dcl->id);
    
    class_node = SYMTBL_insert(class_dcl->id);

    class_node->data->sym_kind = SYM_CLASS;
    class_node->data->sym_type.sym_class.parent_class = NULL; 
    class_node->data->sym_type.sym_class.members = NULL;
    class_node->data->sym_type.sym_class.methods = NULL;

    // no incr/decr scope since class members/methods are also global (needs mangling)
    SEM_class_body_traverse(class_dcl->class_body, class_node);
}

void SEM_class_body_traverse(ast_class_body class_body, struct hashnode_s *class_node) {
    if (!class_body) return;

    char* parent_id = class_body->parent_id;
    if (parent_id) {
        // looks scope 0 since classes are global
        struct hashnode_s* parent_node = SYMTBL_lookup(parent_id, LOOKUP_GLOBAL_SCOPE);
        if(!parent_node)
            ERROR("Parent class \"%s\" not defined.\n", parent_id);
        
        // set parent
        class_node->data->sym_type.sym_class.parent_class = parent_node;
    }

    SEM_members_methods_traverse(class_body->members_methods, class_node);
}

void SEM_members_methods_traverse(list members_methods, struct hashnode_s *class_node) {
    if(!members_methods) return;

    // Track the current access level (starts as private by default in C++)
    access_tag curr_access = ACCESS_PRIVATE; 

    list curr = members_methods;
    while (curr) {

        ast_member_or_method_w_acc mom_w_acc = curr->data;
        
        // If the mom has access, update the current access
        if (mom_w_acc->acc != ACCESS_EMPTY)
            curr_access = mom_w_acc->acc;

        // Use the current access level (either from this node or carried forward)
        SEM_member_or_method_w_acc_traverse(curr_access, mom_w_acc->mom, class_node);
        curr = curr->next;
    }
}

void SEM_member_or_method_w_acc_traverse(access_tag acc, ast_member_or_method mom, struct hashnode_s *class_node) {
    if(!mom) return;

    switch(mom->mom_kind) {
        case MOM_MEMBER: {
            list var_dcl = SEM_var_insert(mom->mom_type.member.var_dcl, class_node->key, NULL); 

            // add a member in members list
            class_member member = xxx_malloc(sizeof(struct class_member_s)); 
            member->var_dcl = var_dcl;
            member->access = acc;

            class_node->data->sym_type.sym_class.members = 
                list_add(class_node->data->sym_type.sym_class.members, member);
            break;
        }
        case MOM_METHOD: {
            struct hashnode_s* func_node = SEM_short_func_insert(mom->mom_type.method.short_func_dcl, class_node->key);
            
            class_method method = xxx_malloc(sizeof(struct class_method_s));
            method->short_func_dcl = func_node;
            method->access = acc;
            
            class_node->data->sym_type.sym_class.methods = 
                list_add(class_node->data->sym_type.sym_class.methods, method);
            break;
        }
        default:
            ERROR("Member kind undefined.\n")
    }
}

list SEM_var_insert(ast_var_dcl var_dcl, char *class_id, sem_context ctx) {
    if(!var_dcl) return NULL;

    list result = NULL;

    switch(var_dcl->var_dcl_kind) { 
        case VAR_DCL_GLOBAL: {
            // this doesnt return anything yet
            SEM_init_variabledefs_traverse(var_dcl->var_dcl_type.global.init_variabledefs, var_dcl->typename);
            break;
        }
        case VAR_DCL_LOCAL:
            result = SEM_variabledefs_traverse(var_dcl->var_dcl_type.local.variabledefs, var_dcl->typename, class_id, false, ctx); 
    }

    return result;
}

void SEM_init_variabledefs_traverse(list init_variabledefs, type typename) {
    if(!init_variabledefs) return;

    list curr = init_variabledefs;
    while (curr) {
        SEM_init_variabledef_traverse(curr->data, typename);
        curr = curr->next;
    }
}

list SEM_variabledefs_traverse(list variabledefs, type typename, char *class_id, bool is_static, sem_context ctx) {
    if(!variabledefs) return NULL;

    list result = NULL;
    list curr = variabledefs;

    while (curr) {
        struct hashnode_s* node = SEM_variabledef_traverse(curr->data, typename, class_id, is_static, ctx);
        result = list_add(result, node);  // add node to the result list
        curr = curr->next;
    }

    return result;
}

struct hashnode_s* SEM_short_func_insert(ast_short_func_dcl short_func_dcl, char *class_id) {
    if(!short_func_dcl) return NULL;
    
    if(scope)   
        ERROR("Short func dcl is only allowed at global scope.\n", short_func_dcl->lineno)

    struct hashnode_s* func_node;

    switch(short_func_dcl->sfd_kind) {
        case SFD_SHORT_PAR:
            func_node = SEM_short_par_func_header_traverse(
                short_func_dcl->sfd_type.short_par.sp_func_header,
                class_id
            );
            break;
        case SFD_NOPAR:
            func_node = SEM_func_header_start_traverse(
                short_func_dcl->sfd_type.nopar.func_header,
                class_id,
                NULL,   // no params
                true,   // is_declaration
                NULL
            );
            func_node->data->sym_type.sym_func.param_list = NULL;
            break;
        default:
            ERROR("Short function Declaration | Kind undefined.\n", short_func_dcl->lineno)
    }

    return func_node;
}

struct hashnode_s* SEM_short_par_func_header_traverse (
    ast_short_par_func_header sp_func_header, 
    char *class_id
) {
    if (!sp_func_header) return NULL;

    // Traverse func_header_start
    struct hashnode_s* func_node = SEM_func_header_start_traverse (
        sp_func_header->func_header,
        class_id,
        sp_func_header->param_type_list,
        true,  // is_declaration
        NULL
    );
    
    // Set parameter list
    func_node->data->sym_type.sym_func.param_list = sp_func_header->param_type_list;

    return func_node;
}

list SEM_full_func_insert(ast_full_func_dcl full_func) {
    if (!full_func) return NULL;

    if (scope) 
        ERROR("Function definition is not allowed here, scope is %d\n", scope)

    // safe default values
    struct sem_context_s ctx = {
        .current_class = NULL,
        .current_function = NULL,
        .curr_call_params = NULL,
        .in_method = false,
        .this_used = false,
        .return_type = NULL,
        .current_ds = NULL
    };
    
    switch (full_func->ffd_kind) {
        case FFD_FULL_PAR:
            SEM_full_par_func_header_traverse(full_func->ffd_type.full_par.fp_func_header, &ctx);
            break;
        case FFD_NOPAR_CLASS: {
            // nopar_class_func_header is just class_func_header_start with ()
            symtbl_entry func_entry = SEM_class_func_header_start_traverse(
                full_func->ffd_type.nopar_class.class_func_header, 
                NULL, 
                &ctx
            );

            increase_scope();
            func_entry->sym_type.sym_func.param_list = NULL;
            break;
        }
        case FFD_NOPAR: {
            // nopar_func_header is just func_header_start with ()
            struct hashnode_s* func_node = SEM_func_header_start_traverse(
                full_func->ffd_type.nopar.func_header,
                NULL,   // not a class method
                NULL,   // no params
                false,  // is_definition
                &ctx
            );

            increase_scope();
            func_node->data->sym_type.sym_func.param_list = NULL;
            break;
        }
        default:
            ERROR("Full Function Declaration | Kind undefined.\n", full_func->lineno)
    }

    SEM_dcl_stmt_traverse(full_func->dcl_stmt, &ctx);

    if (ctx.current_ds) {
        DS_finalize(ctx.current_ds);
        DS_register(ctx.current_ds);
        // Store ds somewhere or use it for code gen
    }

    // clear function then decrease scope
    SYMTBL_clear_scope();
    decrease_scope();

    return NULL;
}

void SEM_full_par_func_header_traverse(ast_full_par_func_header fp_func_header, sem_context ctx) {
    if (!fp_func_header) return;

    symtbl_entry func_entry;
    
    switch (fp_func_header->fpf_kind) {
        case FPF_CLASS:
            func_entry = SEM_class_func_header_start_traverse(
                fp_func_header->fpf_type.fpf_class.class_func_header,
                fp_func_header->param_list,
                ctx     
            );
            break;
        case FPF_NORMAL: {
            struct hashnode_s* func_node = SEM_func_header_start_traverse(
                fp_func_header->fpf_type.fpf_normal.func_header,
                NULL,  // not a class method
                fp_func_header->param_list,
                false,  // is_definition
                ctx
            );
            func_entry = func_node->data;
            break;
        }
        default:
            ERROR("Full Par Function Header | Kind undefined.\n", fp_func_header->lineno)
    }
 
    increase_scope();
    SEM_parameter_list_traverse(fp_func_header->param_list, ctx);
    func_entry->sym_type.sym_func.param_list = fp_func_header->param_list;
}

symtbl_entry SEM_class_func_header_start_traverse (
    ast_class_func_header_start class_func_header,
    list param_list, 
    sem_context ctx
) {
    if(!class_func_header) return NULL;

    char *class_id = class_func_header->class_id;
    char *func_id  = class_func_header->id;

    // Verify class exists (scope 0: classes and functions are global)
    struct hashnode_s* class_node = SYMTBL_lookup(class_id, LOOKUP_GLOBAL_SCOPE);
    if (!class_node)
        ERROR("Class %s is undeclared.(scope: %d)\n", class_id, scope)
    
    // Check method was declared in class
    bool func_found = false;
    int access = ACCESS_EMPTY;
    if (!search_class_method(class_node, func_id, param_list, &func_found, &access))
        ERROR("out-of-line definition of '%s' does not match any declaration in '%s'.\n", class_func_header->id, class_id);

    char *mngl_id = mangle(MANGLE_FUNC, class_id, func_id, param_list);
    // Get function node (must exist from class declaration) (scope 0: classes and functions are global)
    struct hashnode_s *func_node = SYMTBL_lookup(mngl_id, LOOKUP_GLOBAL_SCOPE); 
    if(!func_node)
        ERROR("Function '%s' not declared.\n", func_id)

    symtbl_entry func_entry = func_node->data;

    // Resolve (possible) typedef chain and get accumulated dimensions
    type resolved_typename = resolve_function_return_type(
        class_func_header->return_type, 
        class_func_header->lineno
    );

    // Get existing function's return type and dimensions
    type existing_typename = func_entry->sym_type.sym_func.return_type;

    // If existing return type is also a typedef, resolve it
    if (existing_typename->t_kind == TYPE_alias) {
        existing_typename = resolve_function_return_type (
            existing_typename,
            func_entry->sym_type.sym_func.declare_lineno
        );
    }

    if (!is_same_type(resolved_typename, existing_typename))
        ERROR("Function '%s' return type does not match previous declaration.\n", class_func_header->id);

    if (func_entry->sym_type.sym_func.is_defined)
        ERROR("Function '%s' already defined.\n", func_id)

    // Mark as defined
    func_entry->sym_type.sym_func.is_defined = true;
    func_entry->sym_type.sym_func.defined_lineno = class_func_header->lineno;
    
    // set ctx (maybe check null?)
    ctx->current_ds = DS_create(func_id);
    ctx->current_class = class_node;
    ctx->current_function = func_node; // set for dcl_stmt_traverse
    ctx->return_type = func_entry->sym_type.sym_func.return_type;
    ctx->in_method = true;
    ctx->this_used = false;

    return func_entry;
}

struct hashnode_s* SEM_func_header_start_traverse (
    ast_func_header_start func_header,
    char *class_id,
    list param_list,
    bool is_declaration,
    sem_context ctx
) {
    if (!func_header) return NULL;

    // Determine identifier (mangled for class methods)
    char *lookup_id = class_id 
        ? mangle(MANGLE_FUNC, class_id, func_header->id, param_list)
        : func_header->id;
    
    struct hashnode_s *func_node = SYMTBL_lookup(lookup_id, LOOKUP_GLOBAL_SCOPE); // functions are global
    
    if (!func_node) {
        // Create new node
        func_node = create_func_node(lookup_id, func_header, func_header->lineno, !is_declaration);
        if (!is_declaration) {
        const char *func_id = class_id 
                    ? mangle(MANGLE_FUNC, class_id, func_header->id, param_list)
                    : func_header->id;
                ctx->current_ds = DS_create(func_id);
        }
    } else { 
        // Node exists - handle declaration vs definition
        symtbl_entry func_entry = func_node->data;

        // Resolve (possible) typedef chain and get accumulated dimensions
        type resolved_typename = resolve_function_return_type(
            func_header->return_type, 
            func_header->lineno
        );

        // Get existing function's return type and dimensions
        type existing_typename = func_entry->sym_type.sym_func.return_type;

        // If existing return type is also a typedef, resolve it
        if (existing_typename->t_kind == TYPE_alias) {
            existing_typename = resolve_function_return_type(
                existing_typename,
                func_entry->sym_type.sym_func.declare_lineno
            );
        }

        if (!is_same_type(resolved_typename, existing_typename))
            ERROR("Function '%s' return type does not match previous declaration.\n", func_header->id);

        if (is_declaration) {
            // For class methods: no duplicate declarations allowed
            if (class_id)
                ERROR("Duplicate method declaration in class '%s'.\n", class_id)

            // For global functions: multiple declarations allowed - return existing
            return func_node;
        } else {
            // Definition
            if (func_entry->sym_type.sym_func.is_defined)
                ERROR("Function '%s' already defined.\n", func_header->id)

            if (ctx) {
                const char *func_id = class_id 
                    ? mangle(MANGLE_FUNC, class_id, func_header->id, param_list)
                    : func_header->id;
                ctx->current_ds = DS_create(func_id);
            }

            func_entry->sym_type.sym_func.is_defined = true;
            func_entry->sym_type.sym_func.defined_lineno = func_header->lineno;
        }
    }

    // set ctx current func for dcl_stmt_traverse
    if(ctx) {
        ctx->current_function = func_node; // rest of the params set by caller
        ctx->return_type = func_node->data->sym_type.sym_func.return_type;
    }
    
    return func_node;
}

void SEM_parameter_list_traverse(list parameter_list, sem_context ctx) {
    if(!parameter_list) return;

    list curr = parameter_list;
    while (curr) {
        SEM_parameter_traverse(curr->data, ctx);
        curr = curr->next;
    }
}

void SEM_parameter_traverse(ast_parameter param, sem_context ctx) {
    if (!param) return;

    // looks scope=1 since parameters are in function scope (wouldnt allow foo(int a, int a))
    struct hashnode_s *node = SYMTBL_lookup(param->id, LOOKUP_CURRENT_SCOPE); 
    if (node) 
        ERROR("Identifier '%s' already exists in this scope.\n", param->id)     

    node = SYMTBL_insert(param->id);
    
    symtbl_entry entry = node->data;
    // init symbol
    entry->sym_kind = SYM_PARAM;
    entry->sym_type.sym_param.typename = param->typename;
    entry->sym_type.sym_param.dims_or_ref = param->dims_or_ref;

    if (ctx && ctx->current_ds) {
        DS_add_param(ctx->current_ds, 
                     param->id, 
                     param->typename, 
                     param->dims_or_ref
        );
    }

}

ast_block SEM_dcl_stmt_traverse(ast_block ast_block, sem_context ctx) {
    if(!ast_block) return NULL;

    switch(ast_block->b_kind) {
        case B_DCLS: {
            SEM_dcls_traverse(ast_block->b_type.block_dcls.dcls, ctx);
            break;
        }
        case B_STMTS: {
            SEM_stmts_traverse(ast_block->b_type.block_stmts.stmts, ctx);
            break;
        }
        case B_DCLS_STMTS:  {   
            SEM_dcls_traverse(ast_block->b_type.block_dcls_stmts.dcls, ctx);
            SEM_stmts_traverse(ast_block->b_type.block_dcls_stmts.stmts, ctx);
            break;
        }
        case B_EMPTY: {
            #if (SEMANTICS_DEBUG) 
                INFO("AST Block | Empty block encountered.\n", ast_block->lineno)
            #endif
            break;
        }
        default:
            ERROR("AST Block | Kind undefined.\n", ast_block->lineno)
    }

    return ast_block;
}

void SEM_dcls_traverse(list dcls, sem_context ctx) {
    if (!dcls) return;

    list curr = dcls;
    while (curr) {
        SEM_dcl_traverse(curr->data, ctx);
        curr = curr->next;
    }
}

void SEM_stmts_traverse(list stmts, sem_context ctx) {
    if (!stmts) return;

    list curr = stmts;
    while (curr) {
        SEM_stmt_traverse(curr->data, ctx);
        curr = curr->next;
    }
}

// what to do with is_static?
void SEM_dcl_traverse(ast_dcl dcl, sem_context ctx) {
    if (!dcl) return;

    // what do we do 
    // dcl->is_static
    SEM_variabledefs_traverse(dcl->variabledefs, dcl->typename, NULL, dcl->is_static, ctx);
}

void SEM_stmt_traverse(ast_stmt stmt, sem_context ctx) {
    if (!stmt) return;

    switch(stmt->stmt_kind){
        case STMT_EXPR: {
            SEM_general_expr_traverse(stmt->stmt_type.stmt_expr.gen_expr, ctx);
            break;
        }
        case STMT_IF: {
            SEM_if_traverse(stmt->stmt_type.stmt_if.cond, stmt->stmt_type.stmt_if.then_branch, stmt->stmt_type.stmt_if.else_branch, ctx);
            break;
        }
        case STMT_WHILE: {
            SEM_while_traverse(stmt->stmt_type.stmt_while.cond, stmt->stmt_type.stmt_while.body, ctx);
            break;
        }
        case STMT_FOR: {
            SEM_for_traverse(stmt->stmt_type.stmt_for.init, stmt->stmt_type.stmt_for.cond, stmt->stmt_type.stmt_for.update, stmt->stmt_type.stmt_for.body, ctx);
            break;
        }
        case STMT_RETURN: {
            SEM_return_traverse(stmt->stmt_type.stmt_return.optexpr, ctx);
            break;
        }
        case STMT_IO: {
            SEM_io_traverse(stmt->stmt_type.stmt_io.io_lst, stmt->stmt_type.stmt_io.is_read, ctx);
            break;
        }
        case STMT_COMP: {
            SEM_dcl_stmt_traverse(stmt->stmt_type.stmt_comp.dcl_stmts, ctx);
            break;
        }
        case STMT_CONTINUE: {
            // What to do here?
            break;
        }
        case STMT_BREAK: {
            // What to do here?
            break;
        }
        case STMT_EMPTY: {
            #if (SEMANTICS_DEBUG)
                INFO("Statement | Empty statement encountered.\n", stmt->lineno)
            #endif
            break;
        }
        default:
            ERROR("Statement | Kind undefined.\n", stmt->lineno)
    }
}

void SEM_if_traverse(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch, sem_context ctx) {
    SEM_general_expr_traverse(cond, ctx);

    increase_scope();
    SEM_stmt_traverse(then_branch, ctx);
    decrease_scope();

    // else_branch is STMT_EMPTY if not present
    increase_scope();
    SEM_stmt_traverse(else_branch, ctx);
    decrease_scope(); 
}

void SEM_while_traverse(ast_gen_expr cond, ast_stmt body, sem_context ctx) {
    SEM_general_expr_traverse(cond, ctx);

    increase_scope();
    SEM_stmt_traverse(body, ctx);
    decrease_scope();
}

void SEM_for_traverse(ast_gen_expr init, ast_gen_expr condition, ast_gen_expr update, ast_stmt body, sem_context ctx) {
    SEM_general_expr_traverse(init, ctx);
    SEM_general_expr_traverse(condition, ctx);
    SEM_general_expr_traverse(update, ctx);

    increase_scope();    
    SEM_stmt_traverse(body, ctx);
    decrease_scope();
}

void SEM_return_traverse(ast_gen_expr optexpr, sem_context ctx) {
    list expr = SEM_general_expr_traverse(optexpr, ctx);
    if(expr == NULL) {
        type resolved_func_type = resolve_typedef(ctx->return_type);
        if (resolved_func_type->t_kind != TYPE_void)
            ERROR("Return type does not match function return type.\n", optexpr->lineno)
        return;
    }
    else if (expr->next != NULL)
        ERROR("Return statement cannot return multiple values.\n", optexpr->lineno)
    
    expr_eval eval = expr->data;
    if (eval->symbol) {
        type dims = get_symbol_dims(eval->symbol->data);

        if (dims && dims->t_kind == TYPE_array)
            ERROR("Cannot return array type by value.\n", optexpr->lineno)
    } 

    type resolved_return_type = resolve_typedef(eval->result_type);
    type resolved_func_type = resolve_typedef(ctx->return_type);

    // check return type matches function return type
    if (!is_same_type(resolved_return_type, resolved_func_type))
        ERROR("Return type does not match function return type.\n", optexpr->lineno)

    // If we return a typedef or class we need to check if the identifiers match
    if (resolved_return_type->t_kind == TYPE_alias && !compare_alias_ids(resolved_return_type, resolved_func_type))
        ERROR("Return type does not match function return type.\n", optexpr->lineno)
}

void SEM_io_traverse(list io_lst, bool is_read, sem_context ctx) {
    list curr = io_lst;
    if(is_read)
        while(curr) {
            SEM_variable_traverse(curr->data, ctx);
            curr = curr->next;
        }
    else
        while(curr) {
            SEM_out_item_traverse(curr->data, ctx);
            curr = curr->next;
        }
}

void SEM_out_item_traverse(ast_out_item out_item, sem_context ctx) {
    if (!out_item) return;

    switch(out_item->o_item_kind) {
        case O_ITEM_GEN_EXPR: {
            SEM_general_expr_traverse(out_item->o_item_type.gen_expr.gen_expr, ctx);
            break;
        }
        case O_ITEM_STRING: {
            DS_add_string_literal(gds, out_item->o_item_type.str.str);
            break;
        }
        default:
            ERROR("Out Item | Kind undefined.\n", out_item->lineno)
    }
}

void SEM_init_variabledef_traverse(ast_init_variabledef init_var_def, type typename) {
    if(!init_var_def) return;

    // init_variabledef triggers on gvar_dcl so scope is 0 (could check all scopes)
    struct hashnode_s *node = SYMTBL_lookup(init_var_def->variabledef->id, LOOKUP_CURRENT_SCOPE);
    if(node)
        ERROR("Identifier '%s' already exists in this scope.\n", init_var_def->variabledef->id)

    node = SYMTBL_insert(init_var_def->variabledef->id);

    symtbl_entry entry = node->data;
    // init symbol
    entry->sym_kind = SYM_VAR;
    entry->sym_type.sym_var.typename = typename;
    entry->sym_type.sym_var.dims = init_var_def->variabledef->dims;

    // will set is_init and check types-dims
    init_value init = SEM_initializer_traverse(init_var_def->initializer, node);

    // Check if variable has an initializer
    if (init)
        // Initialized -> .data section
        DS_add_global(gds, init_var_def->variabledef->id, typename, 
                      init_var_def->variabledef->dims, init);
    else
        // Uninitialized -> .bss section (use DS_add_static or create DS_add_bss)
        DS_add_uninit_global(gds, init_var_def->variabledef->id, typename,
                             init_var_def->variabledef->dims);
}

struct hashnode_s* SEM_variabledef_traverse(ast_variabledef var_def, type typename, char *class_id, bool is_static, sem_context ctx) {
    if(!var_def) return NULL;

    struct hashnode_s *node;

    if (class_id) {
        // for class members we need to mangle the name (class = scope 0)
        char *mngl_id = mangle(MANGLE_VAR, class_id, var_def->id, NULL);
        node = SYMTBL_lookup(mngl_id, LOOKUP_CURRENT_SCOPE);
        if(node)
            ERROR("Identifier '%s' already exists in this scope (%d)\n", var_def->id, scope)
        node = SYMTBL_insert(mngl_id);
    } else {
        node = SYMTBL_lookup(var_def->id, LOOKUP_CURRENT_SCOPE);
        if(node)
            ERROR("Identifier '%s' already exists in this scope (%d)\n", var_def->id, scope)
        node = SYMTBL_insert(var_def->id);
    }

    // init symbol
    symtbl_entry entry = node->data;
    entry->sym_kind = SYM_VAR;
    entry->sym_type.sym_var.typename = typename; 

    // Save variable's own dimensions BEFORE concatenation
    entry->sym_type.sym_var.var_dims = copy_dims(var_def->dims);
    // resolve (possible) typedef chain and concatenate dimensions
    type temp_type = typename;
    type accumulated_dims = var_def->dims;

    while(temp_type->t_kind == TYPE_alias) {
        const char *type_id = temp_type->t_type.t_alias.id;

        // LOOKUP ALL SCOPES WILL THROW ERROR IF TYPEDEF WAS 
        // OVERLOADED IN INNER SCOPE (INTENDED BEHAVIOR)
        struct hashnode_s* typedef_node = SYMTBL_lookup(type_id, LOOKUP_ALL_SCOPES);
        if(!typedef_node) 
            ERROR("Typedef '%s' not defined.\n", type_id)

        accumulated_dims = AST_dims(accumulated_dims, typedef_node->data->sym_type.sym_typedef.dims);
        temp_type = typedef_node->data->sym_type.sym_typedef.typename;
    }

    // Set canonical type if typename is alias and didn't resolve to class
    if (typename->t_kind == TYPE_alias && temp_type != NULL) {
        typename->t_type.t_alias.canonical = temp_type;
        
        // Check if final base type is void
        if (temp_type->t_kind == TYPE_void)
            ERROR("Variable '%s' cannot be of type void.\n", var_def->id)
    }

    /////////////////////////////
    #if (SEMANTICS_DEBUG)
        print_dims(var_def->dims); // debug helper
    #endif
    /////////////////////////////

    entry->sym_type.sym_var.dims = accumulated_dims;
    entry->sym_type.sym_var.is_init = false;
    // Keep the original typename (which now has proper is_class/canonical set)
    // Don't overwrite with temp_type
    
    if (ctx && ctx->current_ds) {
        if (is_static) {
            // Static locals go in global data space
            DS_add_static(gds, 
                          ctx->current_ds->func_name,
                          var_def->id,
                          typename,
                          accumulated_dims);
        } else {
            // Regular locals go in function's data space
            DS_add_local(ctx->current_ds,
                         var_def->id,
                         typename,
                         accumulated_dims,
                         NULL
            );
        }
    }

    return node;
}

init_values SEM_init_values_traverse(list init_vals, type typename, type dims) {
    if(!init_vals) return NULL;

    init_values result = xxx_malloc(sizeof(struct init_values_s));
    result->elems = 0;
    result->children = NULL;
    list curr = init_vals;
    while(curr) {
        init_value child = SEM_init_value_traverse(curr->data, typename, dims);
        result->elems++;
        result->children = list_add(result->children, child);

        curr = curr->next;
    }

    return result;
}

init_value SEM_init_value_traverse(ast_init_value init_val, type typename, type dims) {
    if(!init_val) return NULL;

    init_value result = xxx_malloc(sizeof(struct init_value_s));

    switch(init_val->init_kind) {
        case INIT_EXPR: {    
            result->init_kind = INIT_EXPR;
            expr_eval tmp = SEM_expr_traverse(init_val->init_type.init_expr.expr, NULL);

            if(!is_same_type(tmp->result_type, typename))
                ERROR("Type mismatch in initialization.\n", init_val->lineno)

            result->init_type.expr.val = tmp->constant_val;
            break;
        }
        case INIT_ARRAY: {
            result->init_kind = INIT_ARRAY;

            if (!dims)
                ERROR("Array initializer applied to non-array type.\n", init_val->lineno)

            init_values tmp = SEM_init_values_traverse(init_val->init_type.init_array.init_values, typename, dims);  
            result->init_type.array.init_values = tmp;
            break;
        }
        case INIT_STRING: {   
            result->init_kind = INIT_STRING;
            if(typename->t_kind != TYPE_char)
                ERROR("Type mismatch in initialization.\n", init_val->lineno)

            init_value init_str = xxx_malloc(sizeof(struct init_value_s));
            init_str->init_kind = INIT_VALUE_STRING;
            init_str->init_type.str.str.str_value = strdup(init_val->init_type.init_str.str);
            
            if(!check_dims(init_str, dims))
                ERROR("string dimensions do not match variable dimensions.\n", init_val->lineno)

            result->init_type.str.str.str_value = init_val->init_type.init_str.str;   
            break;
        }     
        default:
            ERROR("Init value | Kind undefined.\n", init_val->lineno)
    }

    return result;
}

init_value SEM_initializer_traverse(ast_initializer initializer, struct hashnode_s *node) {
    if(!initializer || !node) return NULL;

    init_value result = NULL;
    switch(initializer->init_kind) {
        case INIT_VALUE: {
            node->data->sym_type.sym_var.is_init = true;
            result = SEM_init_value_traverse(initializer->init_type.init_value.init_value, node->data->sym_type.sym_var.typename, 
                        node->data->sym_type.sym_var.dims);
            if(!check_dims(result, node->data->sym_type.sym_var.dims))
                ERROR("Initializer dimensions do not match variable dimensions.\n", initializer->lineno)
            break;
        }
        case INIT_EMPTY: {
            node->data->sym_type.sym_var.is_init = false;
            break;
        }
        default:
            ERROR("Initializer | Kind undefined.\n", initializer->lineno)
    }

    

    return result;
}

struct hashnode_s* SEM_variable_traverse(ast_variable var, sem_context ctx) {
    if (!var) return NULL; 

    switch(var->var_kind) {
        case VAR_ARRAY: {
            // Traverse base variable (e.g. a[0][10] -> a[0] -> a) (a will fall on VAR_DCLTYPE)
            struct hashnode_s* node = SEM_variable_traverse (
                var->var_type.array.variable, 
                ctx
            );  
            symtbl_entry entry = node->data;

            if (entry->sym_kind != SYM_VAR && 
                entry->sym_kind != SYM_CONST && 
                entry->sym_kind != SYM_PARAM) 
                ERROR("Array indexing applied to non-variable.\n", var->lineno)

            // Enforce gen_expr->assignment->expr
            ast_gen_expr gen_expr = var->var_type.array.gen_expr;
            if(gen_expr->gen_expr_kind != GEN_EXPR_ASSIGNMENT) 
                ERROR("Array indexing cannot include lists of gen_expr.\n",  var->lineno)
            if(gen_expr->gen_expr_type.assignment.assignment->ass_kind != ASSIGNMENT_EXPR)
                ERROR("Array indexing can only be a simple expression.\n", var->lineno)

            // gen_expr traverse??? (we do expr traverse) 
            ast_assignment assignment = gen_expr->gen_expr_type.assignment.assignment;
            expr_eval idx = SEM_expr_traverse(assignment->ass_type.expr.expr, ctx);

            if (idx->result_type->t_kind != TYPE_int)
                ERROR("Array index must be an integer.\n", var->lineno)
   
            type dims = get_symbol_dims(entry);

            // Count recursion depth: how many VAR_ARRAY nodes from here to VAR_DCLTYPE?
            int depth = 0;
            ast_variable temp_var = var;
            while (temp_var->var_kind == VAR_ARRAY) {
                depth++;
                temp_var = temp_var->var_type.array.variable;
            }
            // Walk dims forward (depth-1) times to find THIS level's dimension
            // For a[1][2][3]: depth=3 means skip 2 dimensions, validate against 3rd
            type current_dim = dims;
            for (int i = 1; i < depth; i++) {
                if (!current_dim || current_dim->t_kind != TYPE_array)
                    ERROR("Too many indices for variable.\n", var->lineno)

                current_dim = current_dim->t_type.t_array.inner_type;
            }

            // Validate this dimension exists
            if (!current_dim || current_dim->t_kind != TYPE_array)
                ERROR("Too many indices for variable.\n", var->lineno)
            
            // check bounds if idx is constant
            if (idx->is_constant) {
                int idx_val = idx->constant_val.int_value;
                int dim_size = current_dim->t_type.t_array.dim;

                // dim_size -1: dynamic array
                if (dim_size != -1 && idx_val >= dim_size) {
                    char type_str[512];
                    type typename = entry->sym_type.sym_var.typename;
                    format_type_string_r(typename, entry, type_str, sizeof(type_str));        
                    WARNING("array index %d is past the end of the array (that has type %s) [-Warray-bounds]\n", idx_val, type_str)
                } else if (idx_val < 0)
                    WARNING("array index %d is before the beginning of the array [-Warray-bounds]\n", idx_val)
            }  

            return node;  
        }
        case VAR_FIELD: {
            char *id = var->var_type.field.id;
            int access = ACCESS_EMPTY;

            struct hashnode_s* var_node = SEM_variable_traverse(
                var->var_type.field.variable, 
                ctx
            );

            if (var_node == NULL && ctx && ctx->in_method && ctx->this_used) {
                bool func_found = false;
                struct hashnode_s* member_node = search_class_member_or_method(
                    ctx->current_class, 
                    id, 
                    ctx,
                    &func_found,
                    &access
                );

                if (!member_node)
                    ERROR("Class '%s' has no field named '%s'.\n", ctx->current_class->key, id)

                return member_node;
            }

            symtbl_entry var_entry = var_node->data;

            if (var_entry->sym_kind != SYM_VAR &&
                var_entry->sym_kind != SYM_PARAM &&
                var_entry->sym_kind != SYM_CONST)
                ERROR("Field access applied to non-var.\n", var->lineno)

            type var_type = get_symbol_typename(var_entry);
            type var_dims = get_symbol_dims(var_entry);

            // Check array assignability
            check_array_assignability(
                var->var_type.field.variable,
                var_dims,
                var_type,
                var_entry,
                var->lineno
            );

            type t = resolve_typedef(var_type); // to set is_class

            if (t->t_kind != TYPE_class)
                ERROR("Field access applied to non-class variable.\n", var->lineno)

            struct hashnode_s* class_node = t->t_type.t_class.node;

            if (!class_node || class_node->data->sym_kind != SYM_CLASS)
                ERROR("Type '%s' is not a class.\n", var_type->t_type.t_alias.id)

            bool func_found = false;
            // Search for the field in the class
            struct hashnode_s* mom_node = search_class_member_or_method(
                class_node, 
                id, 
                ctx,
                &func_found,
                &access
            );

            if (!mom_node) {
                if(func_found) 
                    ERROR("Incorrect parameters provided for function '%s::%s'.\n", class_node->key, id)
                else
                    ERROR("Class '%s' has no field named '%s'.\n", class_node->key, id)
            }

            // check if member or method is private and accessing from outside
            if (access == ACCESS_PRIVATE || access == ACCESS_PROTECTED)
                if (!ctx || !ctx->current_class)
                    ERROR("Field '%s::%s()' is %s in this context.\n", class_node->key, id , rev_acc_type[access])

            return mom_node;
        }
        case VAR_DCLTYPE: {
            if(var->var_type.dcltype.is_static) 
                ERROR("Static variable not allowed.\n", var->lineno)

            char *id = var->var_type.dcltype.id;
            struct hashnode_s *node = NULL;
            int access = ACCESS_EMPTY;

            bool func_found = false;
            if (ctx && ctx->in_method) {
                // First, look in current scope
                node = SYMTBL_lookup(id, LOOKUP_CURRENT_SCOPE);

                // Then try class members/methods
                if (!node && ctx->current_class) {
                    node = search_class_member_or_method(
                        ctx->current_class, 
                        id, 
                        ctx,
                        &func_found,
                        &access
                    );
                }
                // Finally, try global scope
                if (!node)
                    node = SYMTBL_lookup(id, LOOKUP_GLOBAL_SCOPE);
            } else
                node = SYMTBL_lookup(id, LOOKUP_ALL_SCOPES);
            
            if (!node) {
                if(func_found) 
                    ERROR("Incorrect parameters provided for function '%s'.\n", id)
                else
                    ERROR("Use of undeclared identifier '%s' (scope:%d)\n", id, scope);
            }
        
            return node;
        }
        case VAR_THIS: {
            if (!ctx || !ctx->in_method)
                ERROR("'this' pointer can only be used inside class methods.\n")

            ctx->this_used = true;

            // Return NULL to signal 'this' context
            // This is checked in VAR_FIELD case
            return NULL;
        }
        default:
            ERROR("Variable Traverse | Undefined variable kind\n", var->lineno)
    }

    return NULL;
}

expr_eval SEM_assignment_traverse(ast_assignment assign, sem_context ctx) {
    if(!assign) return NULL;

    expr_eval res = xxx_malloc(sizeof(struct expr_eval_s));
    
    // Initialize defaults
    res->is_lvalue = false;
    res->is_constant = false;
    res->symbol = NULL;
    res->result_type = NULL;

    switch(assign->ass_kind) {
        case ASSIGNMENT_REC: {
            struct hashnode_s* var_node = SEM_variable_traverse(assign->ass_type.rec.variable, ctx);  
            symtbl_entry var_entry = var_node->data;
            
            if(var_entry->sym_kind != SYM_VAR && var_entry->sym_kind != SYM_PARAM) {
                switch (var_entry->sym_kind) {
                    case SYM_CONST:
                        ERROR("Cannot assign to variable '%s' with const-qualified type 'const %s'\n", var_node->key, rev_type[var_entry->sym_type.sym_const.typename->t_kind])
                    case SYM_FUNC:
                        ERROR("Assignment to function is illegal\n", assign->lineno)
                    default:
                        break;
                }
            }
                   
            // Evaluate the right-hand side
            expr_eval rhs = SEM_assignment_traverse(assign->ass_type.rec.assignment, ctx);
            type lhs_type;
            type lhs_dims;

            if(var_node->data->sym_kind == SYM_VAR) {
                lhs_type = var_node->data->sym_type.sym_var.typename;
                lhs_dims = var_node->data->sym_type.sym_var.dims;
                var_node->data->sym_type.sym_var.is_init = true;
            }
            else {  // SYM_PARAM
                lhs_type = var_node->data->sym_type.sym_param.typename;
                lhs_dims = var_node->data->sym_type.sym_param.dims_or_ref;
            }

            // Check array assignability
            check_array_assignability(
                assign->ass_type.rec.variable,
                lhs_dims,
                lhs_type,
                var_node->data,
                assign->lineno
            );

            // Resolve typedefs to get the actual base type (what do we do when class?)
            type resolved_lhs = resolve_typedef(lhs_type);
            type resolved_rhs = resolve_typedef(rhs->result_type);
            if(!is_same_type(resolved_lhs, resolved_rhs))
                ERROR("Assignment of incompatible types.\n", assign->lineno)
          
            // Assignment result is the assigned value (rvalue)
            res->is_lvalue = false;
            res->is_constant = false;
            res->symbol = NULL;
            res->result_type = lhs_type;

            break;
        }
        case ASSIGNMENT_STR: {
            // String assignment: char arr[] = "hello"
            struct hashnode_s* var_node = SEM_variable_traverse(assign->ass_type.rec.variable, ctx);
            symtbl_entry var_entry = var_node->data;

            // check var then char then dims
            if(var_node->data->sym_kind != SYM_VAR && var_node->data->sym_kind != SYM_PARAM) 
                ERROR("Assignment to non var/param.\n", assign->lineno) 

            // Get typename and dims
            type typename, dims;
            if(var_entry->sym_kind == SYM_VAR) {
                typename = var_entry->sym_type.sym_var.typename;
                dims = var_entry->sym_type.sym_var.dims;
            } else { // SYM_PARAM
                typename = var_entry->sym_type.sym_param.typename;
                dims = var_entry->sym_type.sym_param.dims_or_ref;
            }

            if(typename->t_kind != TYPE_char) 
                ERROR("Assignment of incompatible types..\n", assign->lineno)

            // Check dimensions match
            init_value init_str = xxx_malloc(sizeof(struct init_value_s));
            init_str->init_kind = INIT_VALUE_STRING;
            init_str->init_type.str.str.str_value = strdup(assign->ass_type.str.str);
            
            if(!check_dims(init_str, dims))
                ERROR("string dimensions do not match variable dimensions.\n", assign->lineno)

            // Mark variable as initialized
            if(var_node->data->sym_kind == SYM_VAR) {
                var_node->data->sym_type.sym_var.is_init = true;
            }

            // String literal result
            res->is_lvalue = false;
            res->is_constant = true;  // String literals are constants
            res->symbol = NULL;
            res->result_type = type_string();
            res->constant_val.str_value = assign->ass_type.str.str;

            break;
        }
        case ASSIGNMENT_EXPR: {
            // Simple assignment from expression: x = expr
            res = SEM_expr_traverse(assign->ass_type.expr.expr, ctx);

            // Assignment produces an rvalue (the assigned value)
            // Even though we computed res, make sure it's marked as rvalue
            res->is_lvalue = false;

            break;
        }
        default:
            ERROR("Assignment | Kind undefined.\n", assign->lineno)
    } 

    return res; 
}

list SEM_general_expr_traverse(ast_gen_expr gexpr, sem_context ctx) {    
    switch(gexpr->gen_expr_kind) {
        case GEN_EXPR_REC: {
            // recursively get left and right lists
            list left_lst  = SEM_general_expr_traverse(gexpr->gen_expr_type.rec.general_expr1, ctx);
            list right_lst = SEM_general_expr_traverse(gexpr->gen_expr_type.rec.general_expr2, ctx);  

            // merge left and right
            list merged = list_concat(left_lst, right_lst);    
            return merged;
        }
        case GEN_EXPR_ASSIGNMENT: {
            expr_eval eval = SEM_assignment_traverse(gexpr->gen_expr_type.assignment.assignment, ctx);
            list lst = list_add(NULL, eval);
            return lst;
        }  
        case GEN_EXPR_EMPTY: {
            #if (SEMANTICS_DEBUG)
                INFO("Empty expression list!\n", gexpr->lineno)
            #endif
            return NULL;
        }    
        default: {
            ERROR("General expr | Kind undefined.\n", gexpr->lineno)
            return NULL;
        }
    }
}

// verify that expr_eval is set correctly each time
expr_eval SEM_expr_traverse(ast_expr expr, sem_context ctx) {
    expr_eval expr1_eval, expr2_eval;
    expr_eval res = xxx_malloc(sizeof(struct expr_eval_s));
    res->result_type = xxx_malloc(sizeof(struct type_s));

    // safe defaults
    res->is_lvalue = false;
    res->is_constant = false;
    res->symbol = NULL;

    switch(expr->expr_kind) {
        case EXPR_BINARY_OP: {
            expr1_eval = SEM_expr_traverse(expr->expr_type.expr_binary_op.left, ctx);
            expr2_eval = SEM_expr_traverse(expr->expr_type.expr_binary_op.right, ctx); 
            
            // Check for uninitialized variables
            if (!is_expr_initialized(expr1_eval) || !is_expr_initialized(expr2_eval))
                WARNING("Binary operation with uninitialized variable.\n", expr->lineno)

            int op_type = expr->expr_type.expr_binary_op.op_type;
            
            // Binary operations produce rvalues
            res->is_lvalue = false;
            res->symbol = NULL;

            switch(op_type) {
                case AST_BINOP_PLUS:
                case AST_BINOP_MINUS:
                case AST_BINOP_MUL:
                case AST_BINOP_DIV: {
                    if(!bin_addop_mulop_type_check(expr1_eval, expr2_eval))
                        ERROR("Binary operation operand types do not match.\n", expr->lineno)

                    if( (expr2_eval->is_constant == 1) && (expr2_eval->constant_val.int_value == 0)) 
                        WARNING("division by zero is undifined [-Wdivision-by-zero]\n", expr->lineno)
                    
                    bin_addop_mulop_type_set(res, expr1_eval, expr2_eval);
                    break;
                }
                case AST_BINOP_AND:
                case AST_BINOP_OR: {
                    if(!bin_and_or_type_check(expr1_eval, expr2_eval))
                        ERROR("Binary operation operand types do not match.\n", expr->lineno)

                    int_set(res->result_type);
                    break;
                }
                case AST_BINOP_MOD: {
                    if(!bin_mod_type_check(expr1_eval, expr2_eval))
                        ERROR("Binary operation operand types do not match.\n", expr->lineno)

                    int_set(res->result_type);
                    break;
                }
                case AST_BINOP_EQ:
                case AST_BINOP_NE:
                case AST_BINOP_LT:
                case AST_BINOP_GT:
                case AST_BINOP_LE:
                case AST_BINOP_GE: {
                    if(!bin_eq_type_check(expr1_eval, expr2_eval))
                        ERROR("Binary operation operand types do not match.\n", expr->lineno)

                    int_set(res->result_type);
                    break;
                }
                default:
                    ERROR("Binary Op | Unknown operator.\n", expr->lineno)
            }
            break;
        }
        case EXPR_UNARY_OP: {
            int op_kind = expr->expr_type.expr_unary_op.op_type;

            // Unary operations produce rvalues
            res->is_lvalue = false;
            res->symbol = NULL;
    
            switch(op_kind) {
                case AST_UNOP_PLUS:
                case AST_UNOP_MINUS: {
                    expr1_eval = SEM_expr_traverse(expr->expr_type.expr_unary_op.operand, ctx);
                    
                    // Check for uninitialized variables
                    if (!is_expr_initialized(expr1_eval)) {
                        WARNING("Unary operation with uninitialized variable.\n", expr->lineno)
                    }

                    if(!un_addop_type_check(expr1_eval))
                        ERROR("Unary operation operand type does not match.\n", expr->lineno)

                    // negate constant value 
                    if(op_kind == AST_UNOP_MINUS)
                        res->constant_val.int_value = -(expr1_eval->constant_val.int_value);

                    un_addop_type_set(res, expr1_eval);

                    // TODO constant folding
                    if (expr1_eval->is_constant) {
                        res->is_constant = true;
                        // TODO: Compute constant value
                    }
                    break;
                }
                case AST_UNOP_NOT: {
                    expr1_eval = SEM_expr_traverse(expr->expr_type.expr_unary_op.operand, ctx);
                    
                    // Check for uninitialized variables
                    if (!is_expr_initialized(expr1_eval)) {
                        WARNING("Unary operation with uninitialized variable.\n", expr->lineno)
                    }

                    if(!un_not_type_check(expr1_eval))
                        ERROR("Unary operation operand type does not match.\n", expr->lineno)

                    int_set(res->result_type);

                    if (expr1_eval->is_constant) {
                        res->is_constant = true;
                    }
                    break;
                }
                case AST_UNOP_SIZEOP: {
                    expr1_eval = SEM_expr_traverse(expr->expr_type.expr_unary_op.operand, ctx);
                    int_set(res->result_type);
                    res->is_constant = true;  
                    break;
                }
                default:
                    ERROR("Unary Op | Unknown operator.\n", expr->lineno)
            }
            break;
        }
        case EXPR_VARIABLE: {
            struct hashnode_s* node = SEM_variable_traverse(expr->expr_type.expr_var.variable, ctx);    
            symtbl_entry entry = node->data;

            switch(entry->sym_kind) {
                case SYM_VAR: {
                    res->is_lvalue = true;
                    res->is_constant = false;
                    res->symbol = node;
                    res->result_type = entry->sym_type.sym_var.typename;
                    
                    if (!entry->sym_type.sym_var.is_init)
                        WARNING("Variable used before initialization.\n", expr->lineno)
                    break;
                }
                case SYM_PARAM: {
                    res->is_lvalue = true;
                    res->is_constant = false;
                    res->symbol = node;
                    res->result_type = entry->sym_type.sym_param.typename;
                    // Parameters are always initialized 
                    break;
                }
                case SYM_CONST: {
                    res->is_lvalue = false;  // Constants can't be assigned to
                    res->is_constant = true;
                    res->symbol = node;
                    res->result_type = entry->sym_type.sym_const.typename;
                    
                    // For scalar constants, extract the value
                    init_value data = entry->sym_type.sym_const.data;        
                    if (data->init_kind == INIT_VALUE_EXPR)
                        // Scalar constant: const int x = 5;
                        res->constant_val = data->init_type.expr.val;

                    // For arrays/strings, just keep the symbol reference
                    // Don't copy the entire array data into constant_val
                    // Users can access it via res->symbol if needed

                    break;
                }
                default: {
                    ERROR("Expression variable | wrong symbol.\n",  expr->lineno)
                }
            }
            break;
        }
        case EXPR_FUNC_CALL: {
            // First traverse the expression list to get parameter types
            list expr_eval_lst = SEM_general_expr_traverse(expr->expr_type.expr_func_call.param_list, ctx);
            list temp_params = convert_expr_evals_to_params(expr_eval_lst);
            
            // Will be null if in main or non-method
            if (ctx)
                ctx->curr_call_params = temp_params;

            struct hashnode_s* node = SEM_variable_traverse(expr->expr_type.expr_func_call.variable, ctx);
            if (!node) 
                ERROR("Use of undefined Function or method.\n", expr->lineno)

            symtbl_entry entry = node->data;
            if (entry->sym_kind != SYM_FUNC)
                ERROR("Use of a non function or class method.\n", expr->lineno)

            if(!compare_param_lists(temp_params, node->data->sym_type.sym_func.param_list))
                ERROR("Function call parameters do not match function declaration.\n", expr->lineno)

            // Clear the parameters from context
            ctx->curr_call_params = NULL;
            
            // Function returns are rvalues
            res->is_lvalue = false;
            res->is_constant = false;
            res->symbol = NULL;
            // Variable traverse already resolved the correct overload
            // Just verify it's a function and get the return type
            res->result_type = entry->sym_type.sym_func.return_type;
    
            break;
        }
        case EXPR_CONSTANT: {
            // Constants are rvalues
            res->is_lvalue = false;
            res->is_constant = true;
            res->symbol = NULL;

            expr_eval const_eval = SEM_constant_traverse(expr->expr_type.expr_constant.constant);
            res->result_type = const_eval->result_type;
            res->constant_val = const_eval->constant_val;

            break;
        }
        case EXPR_INCDEC: {
            struct hashnode_s* node = SEM_variable_traverse(expr->expr_type.expr_incdec.variable, ctx);
            symtbl_entry entry = node->data;

            if(node->data->sym_kind != SYM_VAR && node->data->sym_kind != SYM_PARAM) 
                ERROR("Unary operator applied to non-variable.\n", expr->lineno)
                
            type typename;
            if(entry->sym_kind == SYM_VAR) {
                if (!entry->sym_type.sym_var.is_init)
                    WARNING("Unary operation with uninitialized variable.\n", expr->lineno)
                typename = entry->sym_type.sym_var.typename;
            } else // SYM_PARAM
                typename = entry->sym_type.sym_param.typename;
            
            if(!is_int_type(typename))
                ERROR("Unary operation applied to non-integer variable.\n", expr->lineno)
                    
            // ++x returns incremented value, x++ returns old value
            // Both produce rvalues (simplified - C++ has more complex rules)
            res->is_lvalue = false;
            res->is_constant = false;
            res->symbol = NULL;
            int_set(res->result_type); // or res->result_type = typename;
            break;
        }
        case EXPR_GEN_EXPR: {
            // Parenthesized expression - evaluate inner and return its result
            // Evaluate the general expression
            list expr_list = SEM_general_expr_traverse(expr->expr_type.expr_gen_expr.gen_expr, ctx);
            
            if (!expr_list) {
                ERROR("Empty general expression.\n", expr->lineno)
            }
            // For comma operator: a, b, c
            // Result is the rightmost expression
            expr_eval last = NULL;
            list curr = expr_list;
            while (curr) {
                last = (expr_eval)curr->data;
                curr = curr->next;
            }
            
            // Return the last expression's result
            *res = *last;  // Copy the result
            break;
        }
        case EXPR_TYPECAST: {
            res->is_lvalue = false;
            res->is_constant = false;
            res->symbol = NULL;
            res->result_type = expr->expr_type.expr_typecast.typecast;
            break;
        }
        default:
            ERROR("Expression | Kind undefined.\n", expr->lineno)
    }

    return res;
}

expr_eval SEM_constant_traverse(ast_constant constant) {
    expr_eval eval = xxx_malloc(sizeof(struct expr_eval_s));
    eval->result_type = xxx_malloc(sizeof(struct type_s));

    switch (constant->c_kind) {
        case C_CCONST: {
            eval->result_type->t_kind = TYPE_char;
            eval->constant_val.char_value = constant->c_type.c_cconst.cconst;
            break; 
        }
        case C_ICONST: {
            eval->result_type->t_kind = TYPE_int;
            eval->constant_val.int_value = constant->c_type.c_iconst.iconst;
            break; 
        }     
        case C_FCONST: {
            eval->result_type->t_kind = TYPE_float;
            eval->constant_val.float_value = constant->c_type.c_fconst.fconst;
            break;
        }
        default:
            ERROR("Constant | Kind undefined.\n", constant->lineno)
    }
    return eval;
}

// ========== helper functions ========== //

// Helper: Create new function node
static struct hashnode_s* create_func_node (
    const char *insert_id,
    ast_func_header_start func_header,
    int lineno,
    bool is_definition
) {
    struct hashnode_s *func_node = SYMTBL_insert(insert_id);
    symtbl_entry func_entry = func_node->data;
    
    // Check for array return type (illegal in C/C++)
    resolve_function_return_type(
        func_header->return_type, 
        lineno
    );

    func_entry->sym_kind = SYM_FUNC;
    func_entry->sym_type.sym_func.return_type = func_header->return_type;
    func_entry->sym_type.sym_func.declare_lineno = lineno;
    func_entry->sym_type.sym_func.is_declared = true;
    func_entry->sym_type.sym_func.is_defined = false;
    func_entry->sym_type.sym_func.defined_lineno = -1;
    
    if (is_definition) {
        func_entry->sym_type.sym_func.is_defined = true;
        func_entry->sym_type.sym_func.defined_lineno = lineno;
    }
    
    return func_node;
}

// check if an expression uses uninitialized variables
static bool is_expr_initialized(expr_eval eval) {
    if (!eval->symbol) {
        // No symbol = constant, function return, or temporary
        return true;
    }
    
    symtbl_entry entry = eval->symbol->data;
    
    switch(entry->sym_kind) {
        case SYM_VAR:
            return entry->sym_type.sym_var.is_init;
        case SYM_PARAM:
        case SYM_CONST:
            return true;  // Always initialized
        default:
            return false;
    }
}


// ========== Comparison Functions ========== //

// Helper: Get dimensions from a symbol
static type get_symbol_dims(symtbl_entry entry) {
    switch (entry->sym_kind) {
        case SYM_VAR:
            return entry->sym_type.sym_var.dims;
        case SYM_CONST:
            return entry->sym_type.sym_const.dims;
        case SYM_PARAM:
            return entry->sym_type.sym_param.dims_or_ref;
        default:
            return NULL;
    }
}

// Helper: Get base typename from a symbol
static type get_symbol_typename(symtbl_entry entry) {
    switch (entry->sym_kind) {
        case SYM_VAR:
            return entry->sym_type.sym_var.typename;
        case SYM_CONST:
            return entry->sym_type.sym_const.typename;
        case SYM_PARAM:
            return entry->sym_type.sym_param.typename;
        default:
            return NULL;
    }
}

// Helper: Convert expr_eval list to parameter list
static list convert_expr_evals_to_params(list expr_eval_lst) {
    list result = NULL;
    list curr = expr_eval_lst;
    
    while (curr) {
        expr_eval eval = (expr_eval)curr->data;
        ast_parameter param = xxx_malloc(sizeof(struct ast_parameter_s));
        
        // Extract type info from the expr_eval
        if (eval->symbol) {
            symtbl_entry entry = eval->symbol->data;
            param->typename = get_symbol_typename(entry);
            param->dims_or_ref = get_symbol_dims(entry);
        } else {
            // No symbol - scalar type (constant, temp result)
            param->typename = eval->result_type;
            param->dims_or_ref = NULL;
        }
        
        param->id = NULL;
        param->lineno = -1;
        
        result = list_add(result, param);
        curr = curr->next;
    }
    
    return result;
}

// ========== Main Comparison Functions ========== //

static bool compare_dims_or_ref(type dims1, type dims2) {
    if (!dims1 && !dims2) return true;
    
    if (!dims1 || !dims2) return false;
    
    if (dims1->t_kind == TYPE_ref && dims2->t_kind == TYPE_ref)
        return true;
    
    if (dims1->t_kind == TYPE_array && dims2->t_kind == TYPE_array) {
        if (dims1->t_type.t_array.dim != dims2->t_type.t_array.dim)
            return false;
        
        return compare_dims_or_ref(
            dims1->t_type.t_array.inner_type,
            dims2->t_type.t_array.inner_type
        );
    }
    return false;
}

// Compare two parameters (for function signature matching)
bool compare_param_to_param(ast_parameter param1, ast_parameter param2) {
    if (!param1 || !param2) return false;

    // Compare base types
    if (!is_same_type(param1->typename, param2->typename))
        return false;
    
    // Compare dims_or_ref (arrays/references)
    return compare_dims_or_ref(param1->dims_or_ref, param2->dims_or_ref);
}

// Compare two parameter lists (for function signature matching)
bool compare_param_lists(list param_list1, list param_list2) {
    list curr1 = param_list1;
    list curr2 = param_list2;
    
    while (curr1 && curr2) {
        ast_parameter param1 = (ast_parameter)curr1->data;
        ast_parameter param2 = (ast_parameter)curr2->data;
        
        if (!compare_param_to_param(param1, param2))
            return false;
        
        curr1 = curr1->next;
        curr2 = curr2->next;
    }
    return (!curr1 && !curr2);
}

// works fine for searching members including inheritance (do not change)
struct hashnode_s* search_class_member(struct hashnode_s *class_node, const char *id, int *access) {
    if (!class_node) return NULL;

    char* mngl_id = mangle(MANGLE_VAR, class_node->key, id, NULL);
    list curr = class_node->data->sym_type.sym_class.members;

    while (curr) {
        class_member cm = curr->data;
        list scur = cm->var_dcl;  

        while (scur) {
            struct hashnode_s *var_node = scur->data;
            if (strcmp(var_node->key, mngl_id) == 0) {
                *access = cm->access;
                free(mngl_id);
                return var_node; 
            }
            scur = scur->next;
        }
        curr = curr->next;
    }

    free(mngl_id);
    // search parent
    struct hashnode_s* parent_node = class_node->data->sym_type.sym_class.parent_class;
    if (parent_node)
        return search_class_member(parent_node, id, access);

    return NULL;  
}

// Search for method in class (and parents) by comparing parameter signatures
struct hashnode_s* search_class_method(struct hashnode_s *class_node, const char* func_id, list param_lst, bool *func_found, int *access) {
    if (!class_node) return NULL;

    char* mngl_id  = mangle(MANGLE_FUNC, class_node->key, func_id, param_lst);
    char* mngl_id2 = mangle(MANGLE_FUNC, class_node->key, func_id, NULL);

    list curr = class_node->data->sym_type.sym_class.methods;

    while (curr) {
        class_method method = curr->data;
        struct hashnode_s* func_node = method->short_func_dcl;

        if (strcmp(func_node->key, mngl_id) == 0) {
            list method_params = func_node->data->sym_type.sym_func.param_list;
            if (compare_param_lists(param_lst, method_params)) {
                *access = method->access;
                free(mngl_id);
                free(mngl_id2);
                return func_node;
            }
        } else {
            if (strstr(func_node->key, mngl_id2))
                *func_found = true;
        }

        curr = curr->next;
    }

    free(mngl_id);
    free(mngl_id2);
    // Search parent class
    struct hashnode_s* parent_node = class_node->data->sym_type.sym_class.parent_class;
    if (parent_node)
        return search_class_method(parent_node, func_id, param_lst, func_found, access);
    
    return NULL;
}

static struct hashnode_s* search_class_member_or_method (
    struct hashnode_s* class_node, 
    const char* id, 
    sem_context ctx,
    bool *func_found,
    int *access
) {
    struct hashnode_s* result = NULL;
    
    result = search_class_member(class_node, id, access);
    if (!result && ctx)
        result = search_class_method(class_node, id, ctx->curr_call_params, func_found, access);

    return result;
}

// Recursively resolve typedef to get the base type
// needs to handle classes as well
type resolve_typedef(type t) {
    if (!t) return NULL;
    
    while (t->t_kind == TYPE_alias) {
        // Check if already resolved
        if (t->t_type.t_alias.canonical)
            return t->t_type.t_alias.canonical;
        
        struct hashnode_s* type_node = SYMTBL_lookup(t->t_type.t_alias.id, LOOKUP_ALL_SCOPES);
        if (!type_node)
            ERROR("Undefined typedef '%s' encountered during type resolution.\n", -1, t->t_type.t_alias.id);
        
        if (type_node->data->sym_kind != SYM_TYPEDEF)
            ERROR("'%s' is not a typedef.\n", -1, t->t_type.t_alias.id);
        
        type resolved = type_node->data->sym_type.sym_typedef.typename;
        t->t_type.t_alias.canonical = resolved;  // Cache it
        t = resolved;
    }
    return t;
}

// debug helper to print dimensions
void print_dims(type dims) {
    if(!dims) {
        #if (SEMANTICS_DEBUG)
            INFO("(no dimensions)\n");
        #endif
        return;
    }
    
    type current = dims;
    printf("\nDimensions: ");
    while(current) {
        if(current->t_kind != TYPE_array) {
            printf("(error: expected TYPE_array, got %d)", current->t_kind);
            break;
        }
        
        printf("[%d]", current->t_type.t_array.dim);
        current = current->t_type.t_array.inner_type;
    }
    
    printf("\n\n");
}

void dims_to_string(type dims, char *buffer, size_t size) {
    if (!dims) {
        buffer[0] = '\0';
        return;
    }
    buffer[0] = '\0';
    type current = dims;
    
    while (current && current->t_kind == TYPE_array) {
        char buf[32];
        snprintf(buf, sizeof(buf), "[%d]", current->t_type.t_array.dim);
        
        // Safe concatenation with size checking
        if (strlen(buffer) + strlen(buf) < size) {
            strcat(buffer, buf);
        }    
        current = current->t_type.t_array.inner_type;
    }
}

// Deep copy dimensions
type copy_dims(type dims) {
    if (!dims) return NULL;
    
    if (dims->t_kind != TYPE_array) return NULL;
    
    type new_dim = xxx_malloc(sizeof(struct type_s));
    new_dim->t_kind = TYPE_array;
    new_dim->t_type.t_array.dim = dims->t_type.t_array.dim;
    new_dim->t_type.t_array.inner_type = copy_dims(dims->t_type.t_array.inner_type);
    
    return new_dim;
}

// Function to format type strings with optional typedef notation
void format_type_string_r(type t, symtbl_entry var_entry, char *output, size_t output_size) {
    output[0] = '\0';
    
    if (t->t_kind == TYPE_alias) {
        const char *alias_name = t->t_type.t_alias.id;
        type canonical = t->t_type.t_alias.canonical;

        char *base_type_name = NULL;   
        base_type_name = rev_type[canonical->t_kind];
        
        char var_dim_str[128] = "";
        char full_dim_str[128] = "";
        
        if (var_entry) {
            dims_to_string(var_entry->sym_type.sym_var.var_dims, var_dim_str, sizeof(var_dim_str));
            dims_to_string(var_entry->sym_type.sym_var.dims, full_dim_str, sizeof(full_dim_str));
        }
        
        bool has_var_dims = var_dim_str[0] != '\0';
        bool has_full_dims = full_dim_str[0] != '\0';
        
        if (has_var_dims || has_full_dims)
            snprintf(output, output_size, "'%s%s' (aka '%s%s')",
                     alias_name, var_dim_str,
                     base_type_name, full_dim_str);
        else
            snprintf(output, output_size, "'%s' (aka '%s')",
                     alias_name, base_type_name);
        
    } else if (t->t_kind == TYPE_class) {
        // FIX: Extract the actual class name from the hashnode
        struct hashnode_s* class_node = t->t_type.t_class.node;
        const char *class_name = class_node->key;

        // Handle dimensions if this is an array of objects
        char dim_str[128] = "";
        if (var_entry)
            dims_to_string(var_entry->sym_type.sym_var.dims, dim_str, sizeof(dim_str));

        if (dim_str[0] != '\0')
            snprintf(output, output_size, "'class %s%s'", class_name, dim_str);
        else
            snprintf(output, output_size, "'class %s'", class_name);
    
    } else {
        const char *base_type_name = rev_type[t->t_kind];
        char dim_str[128] = "";
        
        if (var_entry)
            dims_to_string(var_entry->sym_type.sym_var.dims, dim_str, sizeof(dim_str));
        
        if (dim_str[0] != '\0')
            snprintf(output, output_size, "'%s%s'", base_type_name, dim_str);
        else
            snprintf(output, output_size, "'%s'", base_type_name);
    }
}

static bool check_array_assignability (
    ast_variable variable,
    type dims,
    type typename,
    symtbl_entry entry,
    int lineno
) {
    // Count how many indices were applied
    int index_count = 0;
    ast_variable temp = variable;
    while (temp->var_kind == VAR_ARRAY) {
        index_count++;
        temp = temp->var_type.array.variable;
    }

    // Walk dimensions to find the resulting type after indexing
    type resulting_type = dims;
    for (int i = 0; i < index_count && resulting_type; i++) {
        if (resulting_type->t_kind == TYPE_array) {
            resulting_type = resulting_type->t_type.t_array.inner_type;
        } else {
            break;
        }
    }
    
    // Check if we're trying to assign to an array (g++-style error)
    if (resulting_type && resulting_type->t_kind == TYPE_array) {
        char type_str[512];
        format_type_string_r(typename, entry, type_str, sizeof(type_str));
        ERROR("Array type %s is not assignable\n", lineno, type_str);
    }
    
    return true; // Successfully passed check (not an array or fully indexed)
}

type resolve_function_return_type(type return_type, int lineno) {
    if (!return_type)
        return NULL;

    // Resolve the typedef chain to get the final type
    type resolved_type = resolve_typedef(return_type);
    
    // Traverse again to accumulate dimensions
    type temp_type = return_type;
    type accumulated_dims = NULL;
    
    while (temp_type->t_kind == TYPE_alias) {
        const char *type_id = temp_type->t_type.t_alias.id;
        
        struct hashnode_s* node = SYMTBL_lookup(type_id, LOOKUP_ALL_SCOPES);
        if (!node)
            ERROR("Typedef '%s' not defined.\n", lineno, type_id);
        
        symtbl_entry type_entry = node->data;
        
        // Accumulate dimensions from the typedef (use copy to avoid corruption)
        accumulated_dims = AST_dims(accumulated_dims, copy_dims(type_entry->sym_type.sym_typedef.dims));
        
        temp_type = type_entry->sym_type.sym_typedef.typename;
    }

    // Check if function returns an array (illegal in C/C++)
    if (accumulated_dims != NULL) {
        const char *type_name = (return_type->t_kind == TYPE_alias) 
            ? return_type->t_type.t_alias.id 
            : "array";
        ERROR("Function cannot return array type '%s'.\n", lineno, type_name);
    }
    
    // Also check if the resolved type itself is an array
    if (resolved_type && resolved_type->t_kind == TYPE_array)
        ERROR("Function cannot return array type.\n", lineno);

    return resolved_type;
}

bool types_match(type type1, type dims1, type type2, type dims2) {
    // Check base type kind
    if (type1->t_kind != type2->t_kind) {
        return false;
    }
    
    // Check if both have same dimension structure
    type d1 = dims1;
    type d2 = dims2;
    
    while (d1 && d2) {
        if (d1->t_kind != TYPE_array || d2->t_kind != TYPE_array) {
            return false;
        }
        // Check dimension sizes
        if (d1->t_type.t_array.dim != d2->t_type.t_array.dim) {
            return false;
        }
        d1 = d1->t_type.t_array.inner_type;
        d2 = d2->t_type.t_array.inner_type;
    }
    
    // Both should reach NULL at the same time
    if (d1 != NULL || d2 != NULL) {
        return false;
    }
    
    // For class types, check if they refer to the same class
    if (type1->t_kind == TYPE_alias && type2->t_kind == TYPE_alias)
        return compare_alias_ids(type1, type2);
    
    return true;
}