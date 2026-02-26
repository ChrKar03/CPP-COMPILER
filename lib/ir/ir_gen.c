#include "ir_gen.h"
#include <string.h>
#include <stdio.h>
#include <assert.h>

// ========== IR context ========== //
ir_gen_context* create_ir_context() {
    ir_gen_context *ctx = malloc(sizeof(ir_gen_context));
    ctx->prog = malloc(sizeof(program));
    ctx->prog->functions = NULL;
    ctx->prog->main_func = NULL;
    ctx->prog->data_globals = NULL;
    ctx->prog->bss_globals = NULL;
    ctx->prog->rodata_globals = NULL;
    ctx->prog->string_counter = 0;
    ctx->prog->float_counter = 0;
    
    ctx->symtbl = ir_symtbl_create(256, NULL);
    ctx->current_func = NULL;
    ctx->current_bb = NULL;
    ctx->current_scope = 0;
    ctx->tmp_counter = 0;
    ctx->label_counter = 1;
    ctx->break_target = NULL;
    ctx->continue_target = NULL;
    
    return ctx;
}

void destroy_ir_context(ir_gen_context *ctx) {
    ir_symtbl_destroy(ctx->symtbl);
    free(ctx);
}

char* gen_tmp_name(ir_gen_context *ctx) {
    static char name[32];
    snprintf(name, 32, "t%d", ctx->tmp_counter++);
    return name;
}

char* gen_label_name(ir_gen_context *ctx) {
    static char name[32];
    snprintf(name, 32, "L%d", ctx->label_counter++);
    return name;
}


// ========== Emit Helpers ========== //

Value* emit(ir_gen_context *ctx, Instruction *inst) {
    bb_append_instruction(ctx->current_bb, inst);
    if (is_void_instruction(inst->opcode)) {
        return NULL;
    }
    return &inst->base.base;
}

// Emit LABEL for next bb
// instr op[0] = bb value
static void emit_label(BasicBlock *bb, ir_gen_context *ctx) {
    Instruction *label = create_instruction(LABEL, TYPE_Void, 1, NULL);
    instruction_set_operand(label, 0, &bb->base);
    emit(ctx, label);
}

static void emit_jump(BasicBlock *target, ir_gen_context *ctx) {
    Instruction *last = ctx->current_bb->tail;
    if (!last || !is_terminator(last->opcode)) {
        Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
        instruction_set_operand(jmp, 0, &target->base);
        emit(ctx, jmp);
    }
}

// ========== Ir Generation ========== //

program* generate_ir(ast_program ast_prog) {
    ir_gen_context *ctx = create_ir_context();
    gen_program(ast_prog, ctx);
    program *result = ctx->prog;
    
    ir_symtbl_destroy(ctx->symtbl);
    free(ctx);
    
    return result;
}

void gen_program(ast_program ast_prog, ir_gen_context *ctx) {
    gen_global_declarations(ast_prog->gdcls, ctx);
    gen_main_function(ast_prog->main_block, ctx);
}

void gen_global_declarations(list gdcls, ir_gen_context *ctx) {
    list node = gdcls;
    while (node) {
        gen_global_declaration(node->data, ctx);
        node = node->next;
    }
}

void gen_main_function(ast_block main_block, ir_gen_context *ctx) {
    Function *main_func = create_function("main", TYPE_I32, 0);
    ctx->current_func = main_func;
    ctx->prog->main_func = main_func;
    
    if (!ctx->prog->functions) {
        ctx->prog->functions = main_func;
    } else {
        Function *f = ctx->prog->functions;
        while (f->next) f = f->next;
        f->next = main_func;
    }
    
    ctx->tmp_counter = 0;
    ctx->label_counter = 1;
    
    BasicBlock *flat_bb = create_basic_block(main_func, "entry");
    function_add_basic_block(main_func, flat_bb);
    ctx->current_bb = flat_bb;
    
    ctx->current_scope++;
    
    gen_block(main_block, ctx);
    
    ir_symtbl_clear_scope(ctx->symtbl, ctx->current_scope);
    ctx->current_scope--;
    ctx->current_func = NULL;
    ctx->current_bb = NULL;
}


// ========== Global Decls ========== //

void gen_global_declaration(ast_global_dcl gdcl, ir_gen_context *ctx) {
    switch (gdcl->gdcl_kind) {
        case GDCL_TYPEDEF:
            //gen_typedef(gdcl->gdcl_type.gdcl_typedef.typedef_dcl, ctx);
            break;
        case GDCL_CONST:
            gen_global_const(gdcl->gdcl_type.gdcl_const.const_dcl, ctx);
            break;
        case GDCL_GVAR:
            gen_global_var(gdcl->gdcl_type.gdcl_gvar.gvar_dcl, ctx);
            break;
        case GDCL_FUNC:
            gen_function(gdcl->gdcl_type.gdcl_func.func_dcl, ctx);
            break;
        case GDCL_CLASS:
            break;
    }
}

//void gen_typedef(ast_typedef_dcl typedef_dcl, ir_gen_context *ctx) {
//   
//}

void gen_global_const(ast_const_dcl const_dcl, ir_gen_context *ctx) {
    list node = const_dcl->constdefs;
    while (node) {
        ast_constdef constdef = (ast_constdef)node->data;
        
        ValueType ir_type = ast_type_to_ir_type(const_dcl->typename);
        Value *global = create_value(V_Global, ir_type, constdef->id);
        
        Value *init_val = gen_init_value(constdef->init_val, ctx);
        global->data.global.initializer = init_val;
        global->data.global.is_constant = 1;
        
        add_global_to_section(ctx->prog, global, true, init_val);
        ir_symtbl_insert_global(ctx->symtbl, constdef->id, global);
        
        node = node->next;
    }
}

void gen_global_var(ast_var_dcl var_dcl, ir_gen_context *ctx) {
    list node = var_dcl->var_dcl_type.global.init_variabledefs;
    while (node) {
        ast_init_variabledef init_vardef = (ast_init_variabledef)node->data;
        ast_variabledef vardef = init_vardef->variabledef;
        
        ValueType ir_type = ast_type_to_ir_type(var_dcl->typename);
        Value *global = create_value(V_Global, ir_type, vardef->id);
        
        Value *init_val = NULL;
        if (init_vardef->initializer->init_kind == INIT_VALUE) {
            init_val = gen_init_value(init_vardef->initializer->init_type.init_value.init_value, ctx);
            global->data.global.initializer = init_val;
        }
        global->data.global.is_constant = 0;
        
        add_global_to_section(ctx->prog, global, false, init_val);
        ir_symtbl_insert_global(ctx->symtbl, vardef->id, global);
        
        node = node->next;
    }
}

void add_global_to_section(program *prog, Value *global, bool is_const, Value *initializer) {
    global_entry *entry = malloc(sizeof(global_entry));
    entry->global_val = global;
    entry->next = NULL;
    
    if (is_const || global->type == TYPE_Char_Ptr) {
        entry->section = SECTION_RODATA;
        entry->next = prog->rodata_globals;
        prog->rodata_globals = entry;
    } else if (!initializer) {
        entry->section = SECTION_BSS;
        entry->next = prog->bss_globals;
        prog->bss_globals = entry;
    } else {
        entry->section = SECTION_DATA;
        entry->next = prog->data_globals;
        prog->data_globals = entry;
    }
}

void gen_function(ast_full_func_dcl func_dcl, ir_gen_context *ctx) {
    ast_func_header_start func_header = NULL;
    list param_list = NULL;
    
    switch (func_dcl->ffd_kind) {
        case FFD_FULL_PAR: {
            ast_full_par_func_header fp_header = func_dcl->ffd_type.full_par.fp_func_header;
            if (fp_header->fpf_kind == FPF_NORMAL) {
                func_header = fp_header->fpf_type.fpf_normal.func_header;
            } else {
                return;
            }
            param_list = fp_header->param_list;
            break;
        }
        case FFD_NOPAR:
            func_header = func_dcl->ffd_type.nopar.func_header;
            param_list = NULL;
            break;
        case FFD_NOPAR_CLASS:
            return;
    }
    
    if (!func_header) return;
    
    int num_params = param_list ? list_size(param_list) : 0;
    ValueType return_type = ast_type_to_ir_type(func_header->return_type);
    Function *func = create_function(func_header->id, return_type, num_params);
    
    if (!ctx->prog->functions) {
        ctx->prog->functions = func;
    } else {
        Function *f = ctx->prog->functions;
        while (f->next) f = f->next;
        f->next = func;
    }
    
    ctx->current_func = func;
    ctx->tmp_counter = 0;
    ctx->label_counter = 1;
    
    BasicBlock *flat_bb = create_basic_block(func, "entry");
    function_add_basic_block(func, flat_bb);
    ctx->current_bb = flat_bb;
    
    ctx->current_scope++;
    
    if (param_list) {
        gen_parameters(func, param_list, ctx);
    }
    
    gen_block(func_dcl->dcl_stmt, ctx);
    
    ir_symtbl_clear_scope(ctx->symtbl, ctx->current_scope);
    ctx->current_scope--;
    
    ctx->current_func = NULL;
    ctx->current_bb = NULL;
}

void gen_parameters(Function *func, list param_list, ir_gen_context *ctx) {
    list node = param_list;
    int param_idx = 0;
    
    while (node) {
        ast_parameter param = (ast_parameter)node->data;
        
        ValueType param_type = ast_type_to_ir_type(param->typename);
        Value *arg = create_argument(param_idx, param_type, param->id);
        arg->data.argument.parent = func;
        func->params[param_idx] = arg;
        
        size_t name_len = strlen(param->id) + 6; 
        char *alloca_name = malloc(name_len);
        snprintf(alloca_name, name_len, "%s.addr", param->id);
        Instruction *alloca_inst = create_instruction(ALLOCA, param_type, 0, alloca_name);
        free(alloca_name);
        emit(ctx, alloca_inst);
        
        Instruction *store = create_instruction(STORE, TYPE_Void, 2, NULL);
        instruction_set_operand(store, 0, arg);
        instruction_set_operand(store, 1, &alloca_inst->base.base);
        emit(ctx, store);
        
        ir_symtbl_insert_local(ctx->symtbl, param->id, alloca_inst, ctx->current_scope);
        
        param_idx++;
        node = node->next;
    }
}

// ========== Block And Decls ========== //

void gen_block(ast_block block, ir_gen_context *ctx) {
    ctx->current_scope++;
    
    switch (block->b_kind) {
        case B_DCLS:
            gen_declarations(block->b_type.block_dcls.dcls, ctx);
            break;
        case B_STMTS:
            gen_statements(block->b_type.block_stmts.stmts, ctx);
            break;
        case B_DCLS_STMTS:
            gen_declarations(block->b_type.block_dcls_stmts.dcls, ctx);
            gen_statements(block->b_type.block_dcls_stmts.stmts, ctx);
            break;
        case B_EMPTY:
            break;
    }
    
    ir_symtbl_clear_scope(ctx->symtbl, ctx->current_scope);
    ctx->current_scope--;
}

void gen_declarations(list dcls, ir_gen_context *ctx) {
    list node = dcls;
    while (node) {
        gen_declaration(node->data, ctx);
        node = node->next;
    }
}

void gen_declaration(ast_dcl dcl, ir_gen_context *ctx) {
    list node = dcl->variabledefs;
    while (node) {
        gen_local_variabledef(node->data, dcl->typename, ctx);
        node = node->next;
    }
}

void gen_local_variabledef(ast_variabledef vardef, type typename, ir_gen_context *ctx) {
    ValueType ir_type = ast_type_to_ir_type(typename);
    Instruction *alloca_inst = create_instruction(ALLOCA, ir_type, 0, vardef->id);
    emit(ctx, alloca_inst);
    ir_symtbl_insert_local(ctx->symtbl, vardef->id, alloca_inst, ctx->current_scope);
}

// ========== Stmts ========== //

void gen_statements(list stmts, ir_gen_context *ctx) {
    list node = stmts;
    while (node) {
        gen_statement(node->data, ctx);
        node = node->next;
    }
}

void gen_statement(ast_stmt stmt, ir_gen_context *ctx) {
    switch (stmt->stmt_kind) {
        case STMT_EXPR:
            gen_stmt_expr(stmt->stmt_type.stmt_expr.gen_expr, ctx);
            break;
        case STMT_IF:
            gen_stmt_if(stmt->stmt_type.stmt_if.cond,
                       stmt->stmt_type.stmt_if.then_branch,
                       stmt->stmt_type.stmt_if.else_branch, ctx);
            break;
        case STMT_WHILE:
            gen_stmt_while(stmt->stmt_type.stmt_while.cond,
                          stmt->stmt_type.stmt_while.body, ctx);
            break;
        case STMT_FOR:
            gen_stmt_for(stmt->stmt_type.stmt_for.init,
                        stmt->stmt_type.stmt_for.cond,
                        stmt->stmt_type.stmt_for.update,
                        stmt->stmt_type.stmt_for.body, ctx);
            break;
        case STMT_RETURN:
            gen_stmt_return(stmt->stmt_type.stmt_return.optexpr, ctx);
            break;
        case STMT_IO:
            gen_stmt_io(stmt->stmt_type.stmt_io.io_lst,
                       stmt->stmt_type.stmt_io.is_read, ctx);
            break;
        case STMT_COMP:
            gen_block(stmt->stmt_type.stmt_comp.dcl_stmts, ctx);
            break;
        case STMT_CONTINUE:
            gen_stmt_continue(ctx);
            break;
        case STMT_BREAK:
            gen_stmt_break(ctx);
            break;
        case STMT_EMPTY:
            break;
    }
}

void gen_stmt_expr(ast_gen_expr gen_expr, ir_gen_context *ctx) {
    if (gen_expr) {
        gen_gen_expr(gen_expr, ctx);
    }
}

void gen_stmt_if(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch, ir_gen_context *ctx) {
    Value *cond_val = gen_gen_expr(cond, ctx);
    if (!cond_val) {
        fprintf(stderr, "Error: Failed to generate if-condition\n");
        cond_val = create_constant_int(0);
    }
    
    // Create target BBs (Values; not yet in function's block list)
    BasicBlock *then_bb  = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *else_bb  = else_branch ? 
        create_basic_block(ctx->current_func, gen_label_name(ctx)) : NULL;
    BasicBlock *merge_bb = create_basic_block(ctx->current_func, gen_label_name(ctx));
    
    // Cond branch
    BasicBlock *false_target = else_bb ? else_bb : merge_bb;
    gen_conditional_branch(cond_val, then_bb, false_target, ctx);
    
    // Then block
    emit_label(then_bb, ctx);
    gen_statement(then_branch, ctx);
    emit_jump(merge_bb, ctx);
    
    // Else block (optional)
    if (else_bb) {
        emit_label(else_bb, ctx);
        gen_statement(else_branch, ctx);
        emit_jump(merge_bb, ctx);
    }
    
    // Merge point
    emit_label(merge_bb, ctx);
}

void gen_stmt_while(ast_gen_expr cond, ast_stmt body, ir_gen_context *ctx) {
    BasicBlock *cond_bb = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *body_bb = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *exit_bb = create_basic_block(ctx->current_func, gen_label_name(ctx));
    
    // Save and set loop targets
    BasicBlock *old_break = ctx->break_target;
    BasicBlock *old_continue = ctx->continue_target;
    ctx->break_target = exit_bb;
    ctx->continue_target = cond_bb;
    
    // Jump to condition
    Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
    instruction_set_operand(jmp, 0, &cond_bb->base);
    emit(ctx, jmp);
    
    // Condition block
    emit_label(cond_bb, ctx);
    Value *cond_val = gen_gen_expr(cond, ctx);
    if (!cond_val) {
        fprintf(stderr, "Error: Failed to generate while-condition\n");
        cond_val = create_constant_int(0); 
    }
    gen_conditional_branch(cond_val, body_bb, exit_bb, ctx);
    
    // Body block
    emit_label(body_bb, ctx);
    gen_statement(body, ctx);
    emit_jump(cond_bb, ctx);  // loop back
    
    // Exit block
    emit_label(exit_bb, ctx);
    
    // Restore
    ctx->break_target = old_break;
    ctx->continue_target = old_continue;
}

void gen_stmt_for(ast_gen_expr init, ast_gen_expr cond, ast_gen_expr update, ast_stmt body, ir_gen_context *ctx) {
    // Initialization (in current block, before loop)
    if (init) {
        gen_gen_expr(init, ctx);
    }
    
    BasicBlock *cond_bb   = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *body_bb   = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *update_bb = create_basic_block(ctx->current_func, gen_label_name(ctx));
    BasicBlock *exit_bb   = create_basic_block(ctx->current_func, gen_label_name(ctx));
    
    BasicBlock *old_break = ctx->break_target;
    BasicBlock *old_continue = ctx->continue_target;
    ctx->break_target = exit_bb;
    ctx->continue_target = update_bb;
    
    // Jump to condition
    Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
    instruction_set_operand(jmp, 0, &cond_bb->base);
    emit(ctx, jmp);
    
    // Condition block
    emit_label(cond_bb, ctx);
    if (cond) {
        Value *cond_val = gen_gen_expr(cond, ctx);
        if (!cond_val) {
            fprintf(stderr, "Error: Failed to generate for-condition\n");
            cond_val = create_constant_int(0);
        }
        gen_conditional_branch(cond_val, body_bb, exit_bb, ctx);
    } else {
        // No condition = infinite loop
        Instruction *uncond = create_instruction(JUMP, TYPE_Void, 1, NULL);
        instruction_set_operand(uncond, 0, &body_bb->base);
        emit(ctx, uncond);
    }
    
    // ========== Body block ========== //
    emit_label(body_bb, ctx);
    gen_statement(body, ctx);
    emit_jump(update_bb, ctx);
    
    // ========== Update block ========== //
    emit_label(update_bb, ctx);
    if (update) {
        gen_gen_expr(update, ctx);
    }
    // Jump back to condition
    Instruction *back_jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
    instruction_set_operand(back_jmp, 0, &cond_bb->base);
    emit(ctx, back_jmp);
    
    // ========== Exit block ========== //
    emit_label(exit_bb, ctx);
    
    ctx->break_target = old_break;
    ctx->continue_target = old_continue;
}

void gen_stmt_return(ast_gen_expr optexpr, ir_gen_context *ctx) {
    if (optexpr) {
        Value *ret_val = gen_gen_expr(optexpr, ctx);
        if (!ret_val) {
            fprintf(stderr, "Error: Failed to generate return value expression\n");
            // Fallback: emit ret void so block remains terminated
            Instruction *ret = create_instruction(RET, TYPE_Void, 0, NULL);
            emit(ctx, ret);
            return;
        }
        Instruction *ret = create_instruction(RETV, TYPE_Void, 1, NULL);
        instruction_set_operand(ret, 0, ret_val);
        emit(ctx, ret);
    } else {
        Instruction *ret = create_instruction(RET, TYPE_Void, 0, NULL);
        emit(ctx, ret);
    }
}

void gen_stmt_io(list io_lst, bool is_read, ir_gen_context *ctx) {
    // TODO: Generate calls to scanf/printf
}

void gen_stmt_break(ir_gen_context *ctx) {
    if (ctx->break_target) {
        Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
        instruction_set_operand(jmp, 0, &ctx->break_target->base);
        emit(ctx, jmp);
    }
}

void gen_stmt_continue(ir_gen_context *ctx) {
    if (ctx->continue_target) {
        Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
        instruction_set_operand(jmp, 0, &ctx->continue_target->base);
        emit(ctx, jmp);
    }
}


// ========== Expressions ========== //

Value* gen_gen_expr(ast_gen_expr gen_expr, ir_gen_context *ctx) {
    if (!gen_expr) return NULL;
    
    switch (gen_expr->gen_expr_kind) {
        case GEN_EXPR_REC: {
            gen_gen_expr(gen_expr->gen_expr_type.rec.general_expr1, ctx);
            return gen_gen_expr(gen_expr->gen_expr_type.rec.general_expr2, ctx);
        }
        case GEN_EXPR_ASSIGNMENT:
            return gen_assignment(gen_expr->gen_expr_type.assignment.assignment, ctx);
        case GEN_EXPR_EMPTY:
            return NULL;
    }
    return NULL;
}

Value* gen_assignment(ast_assignment assignment, ir_gen_context *ctx) {
    switch (assignment->ass_kind) {
        case ASSIGNMENT_EXPR:
            return gen_expr(assignment->ass_type.expr.expr, ctx);
            
        case ASSIGNMENT_REC: {
            Value *rvalue = gen_assignment(assignment->ass_type.rec.assignment, ctx);
            Value *lvalue_addr = gen_variable_addr(assignment->ass_type.rec.variable, ctx);

            if (!rvalue || !lvalue_addr) {
                fprintf(stderr, "Error: Failed to resolve lvalue or rvalue in assignment\n");
                return rvalue;
            }
            
            Instruction *store = create_instruction(STORE, TYPE_Void, 2, NULL);
            instruction_set_operand(store, 0, rvalue);
            instruction_set_operand(store, 1, lvalue_addr);
            emit(ctx, store);
            
            return rvalue;
        }
        
        case ASSIGNMENT_STR: {
            Value *str_lit = create_string_literal(assignment->ass_type.str.str, ctx);
            Value *lvalue_addr = gen_variable_addr(assignment->ass_type.str.variable, ctx);
            
            if (!lvalue_addr) {
                fprintf(stderr, "Error: Failed to resolve lvalue in string assignment\n");
                return str_lit;
            }
            
            Instruction *store = create_instruction(STORE, TYPE_Void, 2, NULL);
            instruction_set_operand(store, 0, str_lit);
            instruction_set_operand(store, 1, lvalue_addr);
            emit(ctx, store);
            
            return str_lit;
        }
    }
    return NULL;
}

Value* gen_expr(ast_expr expr, ir_gen_context *ctx) {
    switch (expr->expr_kind) {
        case EXPR_BINARY_OP:
            return gen_binary_op(expr->expr_type.expr_binary_op.op_type,
                                expr->expr_type.expr_binary_op.left,
                                expr->expr_type.expr_binary_op.right, ctx);
        
        case EXPR_UNARY_OP: {
            ast_unop op = expr->expr_type.expr_unary_op.op_type;
            
            if (op == AST_UNOP_SIZEOP)
                return gen_sizeof(expr->expr_type.expr_unary_op.operand, ctx);
            
            if (op == AST_UNOP_PLUS)
                return gen_expr(expr->expr_type.expr_unary_op.operand, ctx);
            
            return gen_unary_op(op, expr->expr_type.expr_unary_op.operand, ctx);
        }
        
        case EXPR_VARIABLE:
            return gen_variable_load(expr->expr_type.expr_var.variable, ctx);
        
        case EXPR_FUNC_CALL:
            return gen_func_call(expr->expr_type.expr_func_call.variable,
                                expr->expr_type.expr_func_call.param_list, ctx);
        
        case EXPR_CONSTANT:
            return gen_constant(expr->expr_type.expr_constant.constant, ctx);
        
        case EXPR_GEN_EXPR:
            return gen_gen_expr(expr->expr_type.expr_gen_expr.gen_expr, ctx);
        
        case EXPR_INCDEC:
            return gen_incdec(expr, ctx);
        
        case EXPR_TYPECAST:
            // TODO
            return NULL;
    }
    return NULL;
}

// ========== Inc/Dec ========== //

Value* gen_incdec(ast_expr expr, ir_gen_context *ctx) {
    ast_variable variable = expr->expr_type.expr_incdec.variable;
    
    Value *var_addr = gen_variable_addr(variable, ctx);
    if (!var_addr) {
        fprintf(stderr, "Error: Cannot resolve variable in inc/dec expression\n");
        return NULL;
    }
    
    Instruction *load = create_instruction(LOAD, TYPE_I32, 1, gen_tmp_name(ctx));
    instruction_set_operand(load, 0, var_addr);
    Value *old_val = emit(ctx, load);
    
    ast_unop op = expr->expr_type.expr_incdec.op;
    bool is_inc = (op == AST_UNOP_INC);
    
    Value *one = create_constant_int(1);
    
    ir_op arith_op = is_inc ? ADD : SUB;
    Instruction *arith = create_instruction(arith_op, TYPE_I32, 2, gen_tmp_name(ctx));
    instruction_set_operand(arith, 0, old_val);
    instruction_set_operand(arith, 1, one);
    Value *new_val = emit(ctx, arith);
    
    Instruction *store = create_instruction(STORE, TYPE_Void, 2, NULL);
    instruction_set_operand(store, 0, new_val);
    instruction_set_operand(store, 1, var_addr);
    emit(ctx, store);
    
    return new_val;
}


// ========== Sizeof ========== //

Value* gen_sizeof(ast_expr operand, ir_gen_context *ctx) {
    if (operand->expr_kind == EXPR_VARIABLE) {
        ast_variable var = operand->expr_type.expr_var.variable;
        if (var->var_kind == VAR_DCLTYPE) {
            ir_hashnode *node = ir_symtbl_lookup(ctx->symtbl, var->var_type.dcltype.id, ctx->current_scope);
            if (node) {
                ValueType vt;
                if (node->kind == ENTRY_LOCAL)
                    vt = node->data.alloca_inst->base.base.type;
                else
                    vt = node->data.global_val->type;
                
                switch (vt) {
                    case TYPE_I8:  case TYPE_I1:       return create_constant_int(1);
                    case TYPE_I32: case TYPE_F32:      return create_constant_int(4);
                    case TYPE_I32_Ptr: case TYPE_Char_Ptr: return create_constant_int(4);
                    default:                           return create_constant_int(4);
                }
            }
        }
    }
    return create_constant_int(4);
}


// ========== Binop/Unop ========== //

Value* gen_binary_op(ast_binop op, ast_expr left, ast_expr right, ir_gen_context *ctx) {
    Value *left_val = gen_expr(left, ctx);
    Value *right_val = gen_expr(right, ctx);
    if (!left_val || !right_val) return NULL;
    
    ir_op opcode = binop_to_ir_op(op, left_val->type);
    
    Instruction *inst = create_instruction(opcode, left_val->type, 2, gen_tmp_name(ctx));
    instruction_set_operand(inst, 0, left_val);
    instruction_set_operand(inst, 1, right_val);
    return emit(ctx, inst);
}

Value* gen_unary_op(ast_unop op, ast_expr operand, ir_gen_context *ctx) {
    Value *operand_val = gen_expr(operand, ctx);
    if (!operand_val) return NULL;
    
    ir_op opcode = unop_to_ir_op(op, operand_val->type);
    
    Instruction *inst = create_instruction(opcode, operand_val->type, 1, gen_tmp_name(ctx));
    instruction_set_operand(inst, 0, operand_val);
    return emit(ctx, inst);
}


// ========== Constants ========== //

Value* gen_constant(ast_constant constant, ir_gen_context *ctx) {
    switch (constant->c_kind) {
        case C_ICONST:
            return create_constant_int(constant->c_type.c_iconst.iconst);
        case C_FCONST:
            return create_constant_float(constant->c_type.c_fconst.fconst);
        case C_CCONST: {
            Value *v = create_value(V_Constant, TYPE_I8, NULL);
            v->data.constant.val.i_val = constant->c_type.c_cconst.cconst;
            return v;
        }
    }
    return NULL;
}


// ========== Variable Access ========== //

Value* gen_variable_load(ast_variable variable, ir_gen_context *ctx) {
    Value *addr = gen_variable_addr(variable, ctx);
    if (!addr) return NULL;
    
    ValueType load_type = TYPE_I32;
    if (addr->kind == V_Instruction)
        load_type = addr->type;
    else if (addr->kind == V_Global)
        load_type = addr->type;
    
    Instruction *load_inst = create_instruction(LOAD, load_type, 1, gen_tmp_name(ctx));
    instruction_set_operand(load_inst, 0, addr);
    return emit(ctx, load_inst);
}

Value* gen_variable_addr(ast_variable variable, ir_gen_context *ctx) {
    switch (variable->var_kind) {
        case VAR_DCLTYPE: {
            char *var_name = variable->var_type.dcltype.id;
            ir_hashnode *node = ir_symtbl_lookup(ctx->symtbl, var_name, ctx->current_scope);
            
            if (!node) {
                fprintf(stderr, "Error: Undefined variable '%s'\n", var_name);
                return NULL;
            }
            
            if (node->kind == ENTRY_LOCAL)
                return &node->data.alloca_inst->base.base;
            else
                return node->data.global_val;
        }
        
        case VAR_ARRAY:
            return gen_array_access(variable->var_type.array.variable,
                                   variable->var_type.array.gen_expr, ctx);
        
        // TODO 
        case VAR_FIELD:
            fprintf(stderr, "Warning: class field access not yet implemented\n");
            return NULL;
        
        // TODO 
        case VAR_THIS:
            fprintf(stderr, "Warning: 'this' pointer not yet implemented\n");
            return NULL;
    }
    return NULL;
}

Value* gen_array_access(ast_variable base, ast_gen_expr index_expr, ir_gen_context *ctx) {
    Value *base_addr = gen_variable_addr(base, ctx);
    if (!base_addr) return NULL;
    
    Value *index = gen_gen_expr(index_expr, ctx);
    if (!index) return NULL;
    
    Instruction *gep = create_instruction(GET_PTR, TYPE_I32_Ptr, 2, gen_tmp_name(ctx));
    instruction_set_operand(gep, 0, base_addr);
    instruction_set_operand(gep, 1, index);
    return emit(ctx, gep);
}


// ========== Function Call ========== //

Value* gen_func_call(ast_variable func_var, ast_gen_expr param_list, ir_gen_context *ctx) {
    if (func_var->var_kind != VAR_DCLTYPE) {
        fprintf(stderr, "Error: Complex function call not supported\n");
        return NULL;
    }
    
    char *func_name = func_var->var_type.dcltype.id;
    
    Function *target_func = ctx->prog->functions;
    while (target_func) {
        if (strcmp(target_func->base.name, func_name) == 0)
            break;
        target_func = target_func->next;
    }
    
    if (!target_func) {
        fprintf(stderr, "Error: Undefined function '%s'\n", func_name);
        return NULL;
    }
    
    Value **param_vals = NULL;
    int param_count = 0;
    
    if (param_list) {
        ast_gen_expr current = param_list;
        while (current && current->gen_expr_kind == GEN_EXPR_REC) {
            param_count++;
            current = current->gen_expr_type.rec.general_expr2;
        }
        if (current && current->gen_expr_kind == GEN_EXPR_ASSIGNMENT)
            param_count++;
        
        param_vals = xxx_malloc(sizeof(Value*) * param_count);
        
        current = param_list;
        int idx = 0;
        while (current && current->gen_expr_kind == GEN_EXPR_REC) {
            param_vals[idx++] = gen_gen_expr(current->gen_expr_type.rec.general_expr1, ctx);
            current = current->gen_expr_type.rec.general_expr2;
        }
        if (current && current->gen_expr_kind == GEN_EXPR_ASSIGNMENT)
            param_vals[idx++] = gen_gen_expr(current, ctx);
    }
    
    for (int i = 0; i < param_count; i++) {
        if (!param_vals[i]) {
            fprintf(stderr, "Error: Failed to generate argument %d in call to '%s'\n", i, func_name);
            if (param_vals) free(param_vals);
            return NULL;
        }
        Instruction *param = create_instruction(PARAM, TYPE_Void, 1, NULL);
        instruction_set_operand(param, 0, param_vals[i]);
        emit(ctx, param);
    }
    
    Instruction *call = create_instruction(CALL, target_func->return_type, 1, gen_tmp_name(ctx));
    instruction_set_operand(call, 0, &target_func->base);
    Value *result = emit(ctx, call);
    
    if (param_vals) free(param_vals);
    return result;
}


// ========== Initialization ========== //

Value* gen_init_value(ast_init_value init_val, ir_gen_context *ctx) {
    switch (init_val->init_kind) {
        case INIT_EXPR:
            return gen_expr(init_val->init_type.init_expr.expr, ctx);
        case INIT_ARRAY:
            return NULL;
        case INIT_STRING:
            return create_string_literal(init_val->init_type.init_str.str, ctx);
    }
    return NULL;
}


// ========== Helpers ========== //

Value* create_string_literal(const char *str, ir_gen_context *ctx) {
    char *name = malloc(32);
    snprintf(name, 32, ".LC%d", ctx->prog->string_counter++);

    Value *str_global = create_value(V_Global, TYPE_Char_Ptr, name);
    free(name);
    str_global->data.global.is_constant = 1;
    
    Value *str_val = create_value(V_Constant, TYPE_Char_Ptr, NULL);
    str_val->data.constant.val.str_val = strdup(str);
    str_global->data.global.initializer = str_val;
    
    add_global_to_section(ctx->prog, str_global, true, str_val);
    return str_global;
}

void gen_conditional_branch(Value *cond, BasicBlock *true_bb, BasicBlock *false_bb, ir_gen_context *ctx) {
    Instruction *br = create_instruction(BR, TYPE_Void, 3, NULL);
    instruction_set_operand(br, 0, cond);
    instruction_set_operand(br, 1, &true_bb->base);
    instruction_set_operand(br, 2, &false_bb->base);
    emit(ctx, br);
}


// ========== Type Mapping ========== //

ValueType ast_type_to_ir_type(type ast_type) {
    if (!ast_type) return TYPE_I32;
    
    switch (ast_type->t_kind) {
        case TYPE_void:     return TYPE_Void;
        case TYPE_int:      return TYPE_I32;
        case TYPE_char:     return TYPE_I8;
        case TYPE_float:    return TYPE_F32;
        case TYPE_array:    return TYPE_I32_Ptr;
        case TYPE_string:   return TYPE_Char_Ptr;
        default:            return TYPE_I32;
    }
}


// ========== Operator Mapping ========== //

ir_op binop_to_ir_op(ast_binop op, ValueType type) {
    bool is_float = (type == TYPE_F32);
    switch (op) {
        case AST_BINOP_PLUS:    return is_float ? FADD : ADD;
        case AST_BINOP_MINUS:   return is_float ? FSUB : SUB;
        case AST_BINOP_MUL:     return is_float ? FMUL : MUL;
        case AST_BINOP_DIV:     return is_float ? FDIV : DIV;
        case AST_BINOP_MOD:     return MOD;
        case AST_BINOP_EQ:      return is_float ? FEQ : EQ;
        case AST_BINOP_NE:      return is_float ? FNE : NE;
        case AST_BINOP_LT:      return is_float ? FLT : LT;
        case AST_BINOP_GT:      return is_float ? FGT : GT;
        case AST_BINOP_LE:      return is_float ? FLE : LE;
        case AST_BINOP_GE:      return is_float ? FGE : GE;
        case AST_BINOP_AND:     return AND;
        case AST_BINOP_OR:      return OR;
        default:                return ADD;
    }
}

ir_op unop_to_ir_op(ast_unop op, ValueType type) {
    bool is_float = (type == TYPE_F32);
    switch (op) {
        case AST_UNOP_MINUS:    return is_float ? FNEG : NEG;
        case AST_UNOP_NOT:      return NOT;
        default:
            fprintf(stderr, "Warning: unhandled unary op %d\n", op);
            return NEG;
    }
}


// ========== Prints Functions ========== //

void print_program(program *prog) {
    printf("; IR Program\n\n");
    
    printf("; .data section\n");
    global_entry *entry = prog->data_globals;
    while (entry) {
        printf("@%s = ", entry->global_val->name);
        if (entry->global_val->data.global.initializer)
            print_value(entry->global_val->data.global.initializer);
        else
            printf("zeroinitializer");
        printf("\n");
        entry = entry->next;
    }
    
    printf("\n; .bss section\n");
    entry = prog->bss_globals;
    while (entry) {
        printf("@%s = common\n", entry->global_val->name);
        entry = entry->next;
    }
    
    printf("\n; .rodata section\n");
    entry = prog->rodata_globals;
    while (entry) {
        printf("@%s = constant ", entry->global_val->name);
        if (entry->global_val->data.global.initializer)
            print_value(entry->global_val->data.global.initializer);
        printf("\n");
        entry = entry->next;
    }
    
    printf("\n; Functions\n");
    Function *func = prog->functions;
    while (func) {
        print_function(func);
        func = func->next;
    }
}

void print_function(Function *func) {
    printf("\ndefine %s @%s(", value_type_to_string(func->return_type), func->base.name);
    for (int i = 0; i < func->num_params; i++) {
        if (i > 0) printf(", ");
        if (func->params[i])
            printf("%s %%%s", value_type_to_string(func->params[i]->type), func->params[i]->name);
    }
    printf(") {\n");
    
    BasicBlock *bb = func->head;
    while (bb) {
        print_basic_block(bb);
        bb = bb->next;
    }
    
    printf("}\n");
}

void print_basic_block(BasicBlock *bb) {
    printf("%s:\n", bb->base.name ? bb->base.name : "???");
    
    Instruction *inst = bb->head;
    while (inst) {
        print_instruction(inst);
        inst = inst->next;
    }
}