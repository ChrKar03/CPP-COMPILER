#include "ast.h"
#include "semantic.h"

ast_program ast = NULL;

// ========== Program Function ========== //
ast_program AST_program(list gdcl_list, ast_block main_func) {
    ast_program program = xxx_malloc(sizeof(struct ast_program_s));

    program->gdcls = gdcl_list;
    program->main_block = main_func;
    program->lineno = yylineno;

    return program;
}

// ========== Global Decl Functions ========== //
ast_global_dcl AST_typedef_gdcl(ast_typedef_dcl typedef_dcl) {
    ast_global_dcl node = xxx_malloc(sizeof(struct ast_global_dcl_s));

    node->gdcl_kind = GDCL_TYPEDEF;
    node->gdcl_type.gdcl_typedef.typedef_dcl = typedef_dcl;
    node->lineno = yylineno;

    return node;
}

ast_global_dcl AST_const_gdcl(ast_const_dcl const_dcl) {
    ast_global_dcl node = xxx_malloc(sizeof(struct ast_global_dcl_s));

    node->gdcl_kind = GDCL_CONST;
    node->gdcl_type.gdcl_const.const_dcl = const_dcl;
    node->lineno = yylineno;

    return node;
}

ast_global_dcl AST_class_gdcl(ast_class_dcl class_dcl) {
    ast_global_dcl node = xxx_malloc(sizeof(struct ast_global_dcl_s));

    node->gdcl_kind = GDCL_CLASS;
    node->gdcl_type.gdcl_class.class_dcl = class_dcl;
    node->lineno = yylineno;

    return node;
}

ast_global_dcl AST_gvar_gdcl(ast_var_dcl gvar_dcl) {
    ast_global_dcl node = xxx_malloc(sizeof(struct ast_global_dcl_s));

    node->gdcl_kind = GDCL_GVAR;
    node->gdcl_type.gdcl_gvar.gvar_dcl = gvar_dcl;
    node->lineno = yylineno;

    return node;
}

ast_global_dcl AST_func_gdcl(ast_full_func_dcl func_dcl) {
    if(!func_dcl) return NULL; // short func dcl

    ast_global_dcl node = xxx_malloc(sizeof(struct ast_global_dcl_s));

    node->gdcl_kind = GDCL_FUNC;
    node->gdcl_type.gdcl_func.func_dcl = func_dcl;
    node->lineno = yylineno;

    return node;
}

// ========== Struct Decl Functions ========== //
ast_typedef_dcl AST_typedef_dcl(type typename, char* id, type dims) {
    ast_typedef_dcl node = xxx_malloc(sizeof(struct ast_typedef_dcl_s));

    node->typename = typename;
    node->id = id;
    node->dims = dims;
    node->lineno = yylineno;

    SEM_typedef_insert(node);

    return node;
}

ast_const_dcl AST_const_dcl(type typename, list constdefs) {
    ast_const_dcl node = xxx_malloc(sizeof(struct ast_const_dcl_s));

    node->typename = typename;
    node->constdefs = constdefs;
    node->lineno = yylineno;

    SEM_const_insert(node);

    return node;
}

ast_constdef AST_constdef(char* id, type dims, ast_init_value init_val) {
    ast_constdef node = xxx_malloc(sizeof(struct ast_constdef_s));

    node->id = id;
    node->dims = dims;
    node->init_val = init_val;
    node->lineno = yylineno;

    return node;
}


ast_class_dcl AST_class_dcl(char* id, ast_class_body class_body) {
    ast_class_dcl node = xxx_malloc(sizeof(struct ast_class_dcl_s));

    node->id = id;
    node->class_body = class_body;
    node->lineno = yylineno;

    SEM_class_insert(node);

    return node;
}

ast_class_body AST_class_body(char* parent_id, list members_methods) {
    ast_class_body node = xxx_malloc(sizeof(struct ast_class_body_s));

    node->parent_id = parent_id;
    node->members_methods = members_methods;
    node->lineno = yylineno;

    return node;
}

ast_member_or_method_w_acc AST_member_or_method_w_acc(access_tag acc, ast_member_or_method mom) {
    ast_member_or_method_w_acc node = xxx_malloc(sizeof(struct ast_member_or_method_w_acc_s));

    node->acc = acc;
    node->mom = mom;
    node->lineno = yylineno;

    return node;
}

ast_member_or_method AST_mom_member(ast_var_dcl var_dcl) {
    ast_member_or_method node = xxx_malloc(sizeof(struct ast_member_or_method_s));

    node->mom_kind = MOM_MEMBER;
    node->mom_type.member.var_dcl = var_dcl;
    node->lineno = yylineno;

    return node;
}

ast_member_or_method AST_mom_method(ast_short_func_dcl short_func_dcl) {
    ast_member_or_method node = xxx_malloc(sizeof(struct ast_member_or_method_s));

    node->mom_kind = MOM_METHOD;
    node->mom_type.method.short_func_dcl = short_func_dcl;
    node->lineno = yylineno;

    return node;
}

ast_var_dcl AST_gvar_dcl(type typename, list init_variabledefs) {
    ast_var_dcl node = xxx_malloc(sizeof(struct ast_var_dcl_s));

    node->var_dcl_kind = VAR_DCL_GLOBAL;
    node->var_dcl_type.global.init_variabledefs = init_variabledefs;
    node->typename = typename;
    node->lineno = yylineno;

    SEM_var_insert(node, NULL, NULL);

    return node;
}

ast_var_dcl AST_var_dcl(type typename, list variabledefs) {
    ast_var_dcl node = xxx_malloc(sizeof(struct ast_var_dcl_s));
    
    node->var_dcl_kind = VAR_DCL_LOCAL;
    node->var_dcl_type.local.variabledefs = variabledefs;
    node->typename = typename;
    node->lineno = yylineno;

    return node;
}

ast_short_par_func_header AST_short_par_func_header(ast_func_header_start func_header, list param_type_list) {
    ast_short_par_func_header node = xxx_malloc(sizeof(struct ast_short_par_func_header_s));

    node->func_header = func_header;
    node->param_type_list = param_type_list;
    node->lineno = yylineno;

    return node;
}

ast_short_func_dcl AST_short_func_dcl_short_par(ast_short_par_func_header sp_func_header) {
    ast_short_func_dcl node = xxx_malloc(sizeof(struct ast_short_func_dcl_s));

    node->sfd_kind = SFD_SHORT_PAR;
    node->sfd_type.short_par.sp_func_header = sp_func_header;
    node->lineno = yylineno;

    return node;
}

ast_short_func_dcl AST_short_func_dcl_no_par(ast_func_header_start func_header) {
    ast_short_func_dcl node = xxx_malloc(sizeof(struct ast_short_func_dcl_s));

    node->sfd_kind = SFD_NOPAR;
    node->sfd_type.nopar.func_header = func_header;
    node->lineno = yylineno;

    return node;
}


ast_full_par_func_header AST_full_par_func_header_class(ast_class_func_header_start class_func_header, list param_list){
    ast_full_par_func_header node = xxx_malloc(sizeof(struct ast_full_par_func_header_s));

    node->fpf_kind = FPF_CLASS;
    node->fpf_type.fpf_class.class_func_header = class_func_header;
    node->param_list = param_list;
    node->lineno = yylineno;

    return node;
}

ast_full_par_func_header AST_full_par_func_header_normal(ast_func_header_start func_header, list param_list){
    ast_full_par_func_header node = xxx_malloc(sizeof(struct ast_full_par_func_header_s));

    node->fpf_kind = FPF_NORMAL;
    node->fpf_type.fpf_normal.func_header = func_header;
    node->param_list = param_list;
    node->lineno = yylineno;

    return node;
}

ast_full_func_dcl AST_full_func_dcl_full_par(ast_full_par_func_header fp_func_header, ast_block dcl_stmt) { 
    ast_full_func_dcl node = xxx_malloc(sizeof(struct ast_full_func_dcl_s));

    node->ffd_kind = FFD_FULL_PAR;
    node->ffd_type.full_par.fp_func_header = fp_func_header;
    node->dcl_stmt = dcl_stmt;
    node->lineno = yylineno;

    return node;
}

ast_full_func_dcl AST_full_func_dcl_nopar_class(ast_class_func_header_start class_func_header, ast_block dcl_stmt) {
    ast_full_func_dcl node = xxx_malloc(sizeof(struct ast_full_func_dcl_s));

    node->ffd_kind = FFD_NOPAR_CLASS;
    node->ffd_type.nopar_class.class_func_header = class_func_header;
    node->dcl_stmt = dcl_stmt;
    node->lineno = yylineno;

    return node;
}

ast_full_func_dcl AST_full_func_dcl_nopar(ast_func_header_start func_header, ast_block dcl_stmt) {
    ast_full_func_dcl node = xxx_malloc(sizeof(struct ast_full_func_dcl_s));

    node->ffd_kind = FFD_NOPAR;
    node->ffd_type.nopar.func_header = func_header;
    node->dcl_stmt = dcl_stmt;
    node->lineno = yylineno;

    return node;
}

ast_class_func_header_start AST_class_func_header_start(type return_type, char* class_id, char* id) {
    ast_class_func_header_start node = xxx_malloc(sizeof(struct ast_class_func_header_start_s));
    
    node->return_type = return_type;
    node->class_id = class_id;
    node->id = id;
    node->lineno = yylineno;

    return node;
}

ast_func_header_start AST_func_header_start(type return_type, char* id) {
    ast_func_header_start node = xxx_malloc(sizeof(struct ast_func_header_start_s));

    node->return_type = return_type;
    node->id = id;
    node->lineno = yylineno;

    return node;
}

// ========== Dims Function ========== //
type AST_dims(type dims, type dim) {
    if (dims == NULL)
        return dim; 

    type curr = dims;

    while(curr->t_kind == TYPE_array && curr->t_type.t_array.inner_type != NULL)
        curr = curr->t_type.t_array.inner_type;

    curr->t_type.t_array.inner_type = dim;

    return dims;
}

// ========== Variable Type Functions ========== //
ast_variable AST_variable_array(ast_variable variable, ast_gen_expr general_expr){
    ast_variable node = xxx_malloc(sizeof(struct ast_variable_s));

    node->var_kind = VAR_ARRAY;
    node->var_type.array.variable = variable;
    node->var_type.array.gen_expr = general_expr;
    node->lineno = yylineno;

    return node;
}

ast_variable AST_variable_field(ast_variable variable, char* id){
    ast_variable node = xxx_malloc(sizeof(struct ast_variable_s));

    node->var_kind = VAR_FIELD;
    node->var_type.field.id = id;
    node->var_type.field.variable = variable;
    node->lineno = yylineno;

    return node;
}

ast_variable AST_variable_dcltype(bool is_static, char *id) {
    ast_variable node = xxx_malloc(sizeof(struct ast_variable_s));

    node->var_kind = VAR_DCLTYPE;
    node->var_type.dcltype.id = id;
    node->var_type.dcltype.is_static = is_static;
    node->lineno = yylineno;

    return node;
}

ast_variable AST_variable_this() {
    ast_variable node = xxx_malloc(sizeof(struct ast_variable_s));

    node->var_kind = VAR_THIS;
    node->lineno = yylineno;

    return node;
}

ast_variabledef AST_variabledef(char *id, type dims) {
    ast_variabledef node = xxx_malloc(sizeof(struct ast_variabledef_s));

    node->id = id;
    node->dims = dims;   
    node->lineno = yylineno;

    return node;
}

ast_pass_variabledef AST_pass_variabledef(ast_variabledef vardef, type ref, char *id) {
    ast_pass_variabledef node = xxx_malloc(sizeof(struct ast_pass_variabledef_s));

    if (vardef != NULL) {
        node->id = vardef->id;
        node->dims_or_ref = vardef->dims;
    } else {
        node->id = id;
        node->dims_or_ref = ref;
    }
    
    node->lineno = yylineno;
    
    return node;
}

ast_parameter AST_parameter(type typename, ast_pass_variabledef pass_var_def) {
    ast_parameter node = xxx_malloc(sizeof(struct ast_parameter_s));

    node->typename = typename;
    node->id = pass_var_def->id;        
    node->dims_or_ref = pass_var_def->dims_or_ref;
    node->lineno = yylineno;

    return node;
}

ast_parameter AST_parameter_type(type typename, type pass_dims) {
    ast_parameter node = xxx_malloc(sizeof(struct ast_parameter_s));

    node->typename = typename;
    node->id = NULL;
    node->dims_or_ref = pass_dims;

    return node;
}

// ========== Decl Stmt Functions ========== //
ast_block AST_dcl_stmt(list dcls, list stmts) {
    ast_block node = xxx_malloc(sizeof(struct ast_block_s));

    if (dcls == NULL && stmts == NULL) {
        node->b_kind = B_EMPTY;
    } else if (dcls == NULL) {
        node->b_kind = B_STMTS;
        node->b_type.block_stmts.stmts = stmts;
    } else if (stmts == NULL) {
        node->b_kind = B_DCLS;
        node->b_type.block_dcls.dcls = dcls; 
    } else {
        node->b_kind = B_DCLS_STMTS;
        node->b_type.block_dcls_stmts.dcls = dcls;
        node->b_type.block_dcls_stmts.stmts = stmts;
    }
    node->lineno = yylineno;
    
    return node;
}

ast_dcl AST_dcl(bool is_static, type typename, list variabledefs) {
    ast_dcl node = xxx_malloc(sizeof(struct ast_dcl_s));

    node->is_static = is_static;
    node->typename = typename;
    node->variabledefs = variabledefs;        
    node->lineno = yylineno;

    return node;
}


// ========== Init Value Functions ========== //
ast_init_value AST_init_val_expr(ast_expr expr) {
    ast_init_value node = xxx_malloc(sizeof(struct ast_init_value_s));
    
    node->init_kind = INIT_EXPR;
    node->init_type.init_expr.expr = expr;
    node->lineno = yylineno;

    return node;
}

ast_init_value AST_init_val_array(list init_values) {
    ast_init_value node = xxx_malloc(sizeof(struct ast_init_value_s));
    
    node->init_kind = INIT_ARRAY;
    node->init_type.init_array.init_values = init_values;
    node->lineno = yylineno;

    return node;
}

ast_init_value AST_init_val_str(char* str) {
    ast_init_value node = xxx_malloc(sizeof(struct ast_init_value_s));
    
    node->init_kind = INIT_STRING;
    node->init_type.init_str.str = str;
    node->lineno = yylineno;

    return node;
}

ast_initializer AST_initializer_init_value(ast_init_value init_value) {
    ast_initializer node = xxx_malloc(sizeof(struct ast_initializer_s));
    
    node->init_kind = INIT_VALUE;
    node->init_type.init_value.init_value = init_value;
    node->lineno = yylineno;

    return node;
}

ast_initializer AST_initializer_empty() {
    ast_initializer node = xxx_malloc(sizeof(struct ast_initializer_s));
    
    node->init_kind = INIT_EMPTY;
    node->lineno = yylineno;

    return node;
}


// ========== Expressions Functions ========== //
ast_expr AST_expr_binary_op(char *op, ast_expr left, ast_expr right) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));

    exp_node->expr_kind = EXPR_BINARY_OP;
    exp_node->expr_type.expr_binary_op.left = left;
    exp_node->expr_type.expr_binary_op.right = right;
    exp_node->lineno = yylineno;

    if(!strcmp(op, "||"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_OR;
    else if(!strcmp(op, "&&"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_AND;
    else if(!strcmp(op, "=="))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_EQ;
    else if(!strcmp(op, "!="))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_NE;
    else if(!strcmp(op, ">"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_GT;
    else if(!strcmp(op, ">="))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_GE;
    else if(!strcmp(op, "<"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_LT;
    else if(!strcmp(op, "<="))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_LE;
    else if(!strcmp(op, "+"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_PLUS;
    else if(!strcmp(op, "-"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_MINUS;
    else if(!strcmp(op, "*"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_MUL;
    else if(!strcmp(op, "/"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_DIV;
    else if(!strcmp(op, "%"))
        exp_node->expr_type.expr_binary_op.op_type = AST_BINOP_MOD;
    else
        ERROR("Unknown binary operator: %s\n", op);

    return exp_node;
}

ast_expr AST_expr_unary_op(char *op, ast_expr operand) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));
 
    exp_node->expr_kind = EXPR_UNARY_OP;
    exp_node->expr_type.expr_unary_op.operand = operand;
    exp_node->lineno = yylineno;

    if(!strcmp(op,"!")) 
        exp_node->expr_type.expr_unary_op.op_type = AST_UNOP_NOT;
    else if(!strcmp(op,"+")) 
        exp_node->expr_type.expr_unary_op.op_type = AST_UNOP_PLUS;
    else if(!strcmp(op,"-")) 
        exp_node->expr_type.expr_unary_op.op_type = AST_UNOP_MINUS;
    else if(!strcmp(op,"sizeof"))
        exp_node->expr_type.expr_unary_op.op_type = AST_UNOP_SIZEOP;
    
    return exp_node;
    
}

ast_expr AST_expr_incdec(char *op, ast_variable variable) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));
    
    exp_node->expr_kind = EXPR_INCDEC;
    exp_node->expr_type.expr_incdec.variable = variable;
    if (!strcmp("++", op))
        exp_node->expr_type.expr_incdec.op = AST_UNOP_INC;
    else
        exp_node->expr_type.expr_incdec.op = AST_UNOP_DEC;

    exp_node->lineno = yylineno;

    return exp_node;
}

ast_expr AST_expr_variable(ast_variable variable) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));
    
    exp_node->expr_kind = EXPR_VARIABLE;
    exp_node->expr_type.expr_var.variable = variable;
    exp_node->lineno = yylineno;
    
    return exp_node;
}

ast_expr AST_expr_func_call(ast_variable variable, ast_gen_expr expression_list) {   
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));

    exp_node->expr_kind = EXPR_FUNC_CALL; 
    exp_node->expr_type.expr_func_call.variable = variable;
    exp_node->expr_type.expr_func_call.param_list = expression_list; 
    exp_node->lineno = yylineno;

    return exp_node;
}

ast_expr AST_expr_constant(ast_constant constant) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));

    exp_node->expr_kind = EXPR_CONSTANT;
    exp_node->expr_type.expr_constant.constant = constant;
    exp_node->lineno = yylineno;

    return exp_node;  
}

ast_expr AST_expr_gen_expr(ast_gen_expr gen_expr) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));

    exp_node->expr_kind = EXPR_GEN_EXPR;
    exp_node->expr_type.expr_gen_expr.gen_expr = gen_expr;
    exp_node->lineno = yylineno;

    return exp_node;  
}

ast_expr AST_expr_typecast(type typecast) {
    ast_expr exp_node = xxx_malloc(sizeof(struct ast_expr_s));

    exp_node->expr_kind = EXPR_TYPECAST;
    exp_node->expr_type.expr_typecast.typecast = typecast;
    exp_node->lineno = yylineno;

    return exp_node;  
}

// ========== Assignment Functions ========== //
ast_assignment AST_assignment_expr(ast_expr expr){
    ast_assignment assign_node = xxx_malloc(sizeof(struct ast_assignment_s));
    
    assign_node->ass_kind = ASSIGNMENT_EXPR;
    assign_node->ass_type.expr.expr = expr;
    assign_node->lineno = yylineno;

    return assign_node;
}

ast_assignment AST_assignment_rec(ast_variable variable, ast_assignment assignment){
    ast_assignment assign_node = xxx_malloc(sizeof(struct ast_assignment_s));
    
    assign_node->ass_kind = ASSIGNMENT_REC; 
    assign_node->ass_type.rec.assignment = assignment;
    assign_node->ass_type.rec.variable = variable;
    assign_node->lineno = yylineno;
    
    return assign_node;
}

ast_assignment AST_assignment_str(ast_variable variable, char *str){
    ast_assignment assign_node = xxx_malloc(sizeof(struct ast_assignment_s));
    
    assign_node->ass_kind = ASSIGNMENT_STR; 
    assign_node->ass_type.str.variable = variable; 
    assign_node->ass_type.str.str = str;
    assign_node->lineno = yylineno;
    
    return assign_node;

}

// ========== General Expr Functions ========== //
ast_gen_expr AST_gen_expr_rec(ast_gen_expr general_expr1, ast_gen_expr general_expr2) {
    ast_gen_expr expr_node = xxx_malloc(sizeof(struct ast_gen_expr_s));
    
    expr_node->gen_expr_kind = GEN_EXPR_REC;
    expr_node->gen_expr_type.rec.general_expr1 = general_expr1;
    expr_node->gen_expr_type.rec.general_expr2 = general_expr2;
    expr_node->lineno = yylineno;

    return expr_node;
}

ast_gen_expr AST_gen_expr_assignment(ast_assignment assignment) {
    ast_gen_expr expr_node = xxx_malloc(sizeof(struct ast_gen_expr_s));
    
    expr_node->gen_expr_kind = GEN_EXPR_ASSIGNMENT;
    expr_node->gen_expr_type.assignment.assignment = assignment; 
    expr_node->lineno = yylineno;

    return expr_node;
}

ast_gen_expr AST_gen_expr_empty() {
    ast_gen_expr expr_node = xxx_malloc(sizeof(struct ast_gen_expr_s));

    expr_node->gen_expr_kind = GEN_EXPR_EMPTY;
    expr_node->lineno = yylineno;

    return expr_node;
}

// ========== {C,I,F}Const Functions ========== //
ast_constant AST_cconst(char cconst) {
    ast_constant node = xxx_malloc(sizeof(struct ast_constant_s));

    node->c_kind = C_CCONST;
    node->c_type.c_cconst.cconst = cconst;
    node->lineno = yylineno;
    
    return node;
}

ast_constant AST_iconst(int iconst) {
    ast_constant node = xxx_malloc(sizeof(struct ast_constant_s));
    
    node->c_kind = C_ICONST;
    node->c_type.c_iconst.iconst = iconst;
    node->lineno = yylineno;

    return node;
}

ast_constant AST_fconst(float fconst) {
    ast_constant node = xxx_malloc(sizeof(struct ast_constant_s));

    node->c_kind = C_FCONST;
    node->c_type.c_fconst.fconst = fconst;
    node->lineno = yylineno;
    
    return node;
}

ast_init_variabledef AST_init_variabledef(ast_variabledef variabledef, ast_initializer initializer) {
    ast_init_variabledef node = xxx_malloc(sizeof(struct ast_init_variabledef_s));

    node->variabledef = variabledef;
    node->initializer = initializer;
    node->lineno = yylineno;

    return node;
}

// ========== Statement Functions ========== //
ast_stmt AST_stmt_expr(ast_gen_expr gen_expr) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_EXPR;
    node->stmt_type.stmt_expr.gen_expr = gen_expr;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_if(ast_gen_expr cond, ast_stmt then_branch, ast_stmt else_branch) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_IF;
    node->stmt_type.stmt_if.cond = cond;
    node->stmt_type.stmt_if.then_branch = then_branch;
    node->stmt_type.stmt_if.else_branch = else_branch;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_while(ast_gen_expr cond, ast_stmt body) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_WHILE;
    node->stmt_type.stmt_while.cond = cond;
    node->stmt_type.stmt_while.body = body;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_for(ast_gen_expr init, ast_gen_expr cond, ast_gen_expr update, ast_stmt body) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_FOR;
    node->stmt_type.stmt_for.init = init;
    node->stmt_type.stmt_for.cond = cond;
    node->stmt_type.stmt_for.update = update;
    node->stmt_type.stmt_for.body = body;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_return(ast_gen_expr optexpr) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));
    node->stmt_kind = STMT_RETURN;
    node->stmt_type.stmt_return.optexpr = optexpr;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_io(list io_lst, bool is_read) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_IO;        
    node->stmt_type.stmt_io.is_read = is_read;
    node->stmt_type.stmt_io.io_lst = io_lst;
    node->lineno = yylineno;

    return node;
}

ast_out_item AST_o_item_gen_expr(ast_gen_expr gen_expr) {
    ast_out_item node = xxx_malloc(sizeof(struct ast_out_item_s));

    node->o_item_kind = O_ITEM_GEN_EXPR;
    node->o_item_type.gen_expr.gen_expr = gen_expr;
    node->lineno = yylineno;

    return node;
}

ast_out_item AST_o_item_str(char* str) {
    ast_out_item node = xxx_malloc(sizeof(struct ast_out_item_s));

    node->o_item_kind = O_ITEM_STRING;
    node->o_item_type.str.str = str;
    node->lineno = yylineno;

    return node;
}

ast_stmt AST_stmt_comp(ast_block dcl_stmts) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));

    node->stmt_kind = STMT_COMP;
    node->stmt_type.stmt_comp.dcl_stmts = dcl_stmts;
    node->lineno = yylineno;
    return node;
}

ast_stmt AST_stmt_basic(int stmt_kind) {
    ast_stmt node = xxx_malloc(sizeof(struct ast_stmt_s));
    
    node->stmt_kind = stmt_kind;
    node->lineno = yylineno;
    return node;
}