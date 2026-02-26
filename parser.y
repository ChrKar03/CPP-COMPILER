%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <stdbool.h>

    #include "settings.h"
    #include "debug.h"
    #include "semantic.h"
    #include "ir_gen.h"
    #include "cfg_local_opt.h"
    #include "dataspace.h"
    #include "ast.h"

    extern FILE *yyin;
    extern int yylex();
    
    extern void yyerror(const char* err);
    extern symbol_table symtbl;
    extern ast_program ast;
    extern global_data_space gds;
    bool enable_warnings = false;
%}

%define parse.error verbose

%union {
    int                             intval;
    float                           floatval;
    char                            charval;
    char*                           strval;
    bool                            boolval;

    access_tag                      access;

    type                            type;
    list                            list;

    // program
    ast_program                     program;
    
    // global declarations
	ast_global_dcl                  global_dcl;
    
    // types

    // typedef declaration 
	ast_typedef_dcl                 typedef_dcl;

    // const declaration
    ast_const_dcl                   constant_dcl;
    ast_constdef                    constdef;
    
    // global variable declaration
    ast_var_dcl                     var_dcl;
    
    // class declaration
	ast_class_dcl                   class_dcl;
    ast_class_body                  class_body;
    ast_class_func_header_start     class_func_header;
    
    // function declaration
	ast_func_dcl                    func_dcl;

    ast_short_func_dcl              short_func_dcl;
    ast_short_par_func_header       short_par_func_header;

	ast_full_func_dcl               full_func_dcl;
	ast_func_header_start           func_header;
	ast_full_par_func_header        full_par_func_header;

    // init val
    ast_init_value                  init_value;

    // initializer
    ast_initializer                 initializer;
    
    // statements
    ast_stmt                        statement;

    // out item
    ast_out_item                    out_item;

    // expressions
    ast_gen_expr                    general_expression;

    ast_expr                        expression;
    ast_assignment                  assignment;

    // mom 
    ast_member_or_method            member_or_method;

    // variables and constants
    ast_pass_variabledef            pass_variabledef;    
    ast_variabledef                 variabledef;
    ast_init_variabledef            init_variabledef;
    ast_variable                    variable;
    ast_constant                    constant;

    ast_block                       decl_statements;
}

%token <strval> T_TYPEDEF       					"typedef"
%token <strval> T_CHAR          					"char"
%token <strval> T_INT           					"int"
%token <strval> T_FLOAT         					"float"
%token <strval> T_CONST          					"const"
%token <strval> T_CLASS         					"class"
%token <strval> T_PRIVATE       					"private"
%token <strval> T_PROTECTED     					"protected"
%token <strval> T_PUBLIC        					"public"
%token <strval> T_VOID          					"void"
%token <strval> T_STATIC        					"static"
%token <strval> T_CONTINUE      					"continue"
%token <strval> T_BREAK         					"break"
%token <strval> T_THIS          					"this"
%token <strval> T_IF            					"if"
%token <strval> T_ELSE          					"else"
%token <strval> T_WHILE         					"while"
%token <strval> T_FOR           					"for"
%token <strval> T_RETURN        					"return"
%token <strval> T_CIN           					"cin"
%token <strval> T_COUT          					"cout"
%token <strval> T_MAIN          					"main"

%token <strval>		T_ID            				"identifier"	

%token <intval> 	T_ICONST        				"integer constant"
%token <floatval> 	T_FCONST        				"float constant"
%token <charval>	T_CCONST        				"char constant"
%token <strval>		T_SCONST        				"string constant"	

%token <strval> T_OROP          					"||"
%token <strval> T_ANDOP         					"&&"
%token <strval> T_EQUOP         					"== or !="
%token <strval> T_RELOP         					"<=, >=, <, >"
%token <strval> T_ADDOP         					"+ or -"
%token <strval> T_MULOP         					"* or / or %"
%token <strval> T_NOTOP         					"!"
%token <strval> T_INCDEC        					"++ or --"
%token <strval> T_SIZEOP        					"sizeof" 

%token <strval> T_LPAREN        					"("
%token <strval> T_RPAREN        					")"
%token <strval> T_SEMI          					";"
%token <strval> T_DOT           					"."
%token <strval> T_COMMA         					","
%token <strval> T_ASSIGN        					"="
%token <strval> T_COLON         					":"
%token <strval> T_LBRACK        					"["
%token <strval> T_RBRACK        					"]"
%token <strval> T_REFER         					"&"
%token <strval> T_LBRACE        					"{"
%token <strval> T_RBRACE        					"}"
%token <strval> T_METH          					"::"
%token <strval> T_INP           					">>"
%token <strval> T_OUT           					"<<"
%token <strval> T_EOF	0							"end of file"

%type <program> program

%type <strval> main_header

%type <global_dcl> global_declaration

%type <expression> expression

%type <list> global_declarations init_variabledefs parameter_list 
%type <list> variabledefs out_list in_list declarations constdefs
%type <list> init_values members_methods parameter_type_list statements

%type <decl_statements> decl_statements main_function

%type <access> access

%type <typedef_dcl> typedef_declaration

%type <constant_dcl> const_declaration
%type <constdef>     constdef

%type <class_dcl>   class_declaration
%type <class_body>  class_body

%type <type>        typename standard_type dim dims pass_dims

%type <variabledef> variabledef
%type <init_variabledef> init_variabledef 

%type <pass_variabledef> pass_variabledef

%type <short_func_dcl> short_func_declaration method
%type <short_par_func_header> short_par_func_header

%type <full_func_dcl> full_func_declaration func_declaration

%type <class_func_header> class_func_header_start nopar_class_func_header;
%type <func_header> func_header_start nopar_func_header

%type <full_par_func_header> full_par_func_header

%type <var_dcl> global_var_declaration var_declaration member 

%type <constant> constant

%type <member_or_method> member_or_method

%type <variable> variable in_item

%type <init_value> init_value;
%type <initializer> initializer;

%type <general_expression> general_expression expression_list optexpr

%type <assignment> assignment

%type <statement> statement expression_statement if_statement   
%type <statement> if_tail for_statement while_statement return_statement 
%type <statement> io_statement comp_statement

%type <out_item> out_item;

%type <strval> func_class parent

%type <boolval> decltype

// https://en.wikipedia.org/wiki/Operators_in_C_and_C%2B%2B
%left T_COMMA
%right T_ASSIGN 
%left T_OROP
%left T_ANDOP
%left T_EQUOP
%left T_RELOP
%left T_ADDOP
%left T_MULOP
%right T_NOTOP T_REFER T_SIZEOP 				 			
%left T_INCDEC T_LPAREN T_RPAREN T_LBRACK T_RBRACK T_DOT 
%nonassoc T_METH

%nonassoc LOWER_THAN_ELSE
%nonassoc T_ELSE

%start program

%%
program:                      global_declarations main_function T_EOF                                   { $$ = ast = AST_program($1, $2); }                                                                                          
                            ;                     
global_declarations:          global_declarations global_declaration                                    { $$ = list_add($1, (void * )$2); }                                     
                            | %empty                                                                 	{ $$ = NULL; }                                                 
                            ;
global_declaration:           typedef_declaration                                                      	{ $$ = AST_typedef_gdcl($1); }                                 
                            | const_declaration                                                        	{ $$ = AST_const_gdcl($1); }                                   
                            | class_declaration                                                       	{ $$ = AST_class_gdcl($1); }                                 
                            | global_var_declaration                                                  	{ $$ = AST_gvar_gdcl($1); }                                 
                            | func_declaration                                                        	{ $$ = AST_func_gdcl($1); }                                  
                            ;
typedef_declaration:          T_TYPEDEF typename T_ID dims T_SEMI                                      	{ $$ = AST_typedef_dcl($2, $3, $4); }
                            ;
typename:                     standard_type                                                             { $$ = $1; }                                                   
                            | T_ID                                                                    	{ $$ = type_custom($1); }                                                              
                            ;
standard_type:                T_CHAR                                                                   	{ $$ = type_basic(TYPE_char); }                                
                            | T_INT                                                                    	{ $$ = type_basic(TYPE_int); }                                 
                            | T_FLOAT                                                                  	{ $$ = type_basic(TYPE_float); }                               
                            | T_VOID                                                                  	{ $$ = type_basic(TYPE_void); }                                
                            ;
dims:                         dims dim                                                                	{ $$ = AST_dims($1, $2); }                                     
                            | %empty                                                                  	{ $$ = NULL; }                                                 
                            ;
dim:                          T_LBRACK T_ICONST T_RBRACK                                             	{ $$ = type_array($2); }                                       
                            | T_LBRACK T_RBRACK                                                       	{ $$ = type_array(-1); }                       
                            ;
const_declaration:            T_CONST typename constdefs T_SEMI                                       	{ $$ = AST_const_dcl($2, $3); }                                
                            ;
constdefs:                    constdefs T_COMMA constdef                                               	{ $$ = list_add($1, (void * )$3); }                                     
                            | constdef                                                                 	{ $$ = list_add(NULL, (void * )$1); }                                   
                            ;
constdef:                     T_ID dims T_ASSIGN init_value                                             { $$ = AST_constdef($1, $2, $4); }                             
                            ;
init_value:                   expression                                                               	{ $$ = AST_init_val_expr($1); }                                
                            | T_LBRACE init_values T_RBRACE                                             { $$ = AST_init_val_array($2); }                               
                            | T_SCONST                                                                  { $$ = AST_init_val_str($1); }                                 
                            ;
expression: 				  expression T_OROP  expression												{ $$ = AST_expr_binary_op($2, $1, $3); }                       
							| expression T_ANDOP expression												{ $$ = AST_expr_binary_op($2, $1, $3); }                       
							| expression T_EQUOP expression												{ $$ = AST_expr_binary_op($2, $1, $3); }	                   
							| expression T_RELOP expression												{ $$ = AST_expr_binary_op($2, $1, $3); }                       
							| expression T_ADDOP expression												{ $$ = AST_expr_binary_op($2, $1, $3); }                       
							| expression T_MULOP expression												{ $$ = AST_expr_binary_op($2, $1, $3); }                       
                            | T_NOTOP expression                                                        { $$ = AST_expr_unary_op($1, $2); }                            
                            | T_ADDOP expression                                                        { $$ = AST_expr_unary_op($1, $2); }                            
                            | T_SIZEOP expression                                                       { $$ = AST_expr_unary_op($1, $2); }                            
                            | T_INCDEC variable                                                         { $$ = AST_expr_incdec($1, $2); }                              
                            | variable T_INCDEC                                                         { $$ = AST_expr_incdec($2, $1); }                              
                            | variable                                                                  { $$ = AST_expr_variable($1); }                                
                            | variable T_LPAREN expression_list T_RPAREN                                { $$ = AST_expr_func_call($1, $3); }                           
                            | constant                                                                  { $$ = AST_expr_constant($1); }                                
                            | T_LPAREN general_expression T_RPAREN                                      { $$ = AST_expr_gen_expr($2); }                                
                            | T_LPAREN standard_type T_RPAREN                                           { $$ = AST_expr_typecast($2); }                                
                            ; 

variable:                     variable T_LBRACK general_expression T_RBRACK                             { $$ = AST_variable_array($1, $3); }                           
                            | variable T_DOT T_ID                                                       { $$ = AST_variable_field($1, $3); }                           
                            | decltype T_ID                                                             { $$ = AST_variable_dcltype($1, $2); }                           
                            | T_THIS                                                                    { $$ = AST_variable_this(); }                                  
                            ;
general_expression:           general_expression T_COMMA general_expression                             { $$ = AST_gen_expr_rec($1, $3); }                             
                            | assignment                                                                { $$ = AST_gen_expr_assignment($1); }                          
                            ;
assignment:                   variable T_ASSIGN assignment                                              { $$ = AST_assignment_rec($1, $3); }                           
                            | variable T_ASSIGN T_SCONST                                                { $$ = AST_assignment_str($1, $3); }                           
                            | expression                                                                { $$ = AST_assignment_expr($1); }                              
                            ;
expression_list:              general_expression                                                        { $$ = $1; }                                                   
                            | %empty                                                                    { $$ = AST_gen_expr_empty(); }                                 
                            ;
constant:                     T_CCONST                                                                  { $$ = AST_cconst($1); }                                       
                            | T_ICONST                                                                  { $$ = AST_iconst($1); }                                       
                            | T_FCONST                                                                  { $$ = AST_fconst($1); }                                       
                            ;
init_values:                  init_values T_COMMA init_value                                            { $$ = list_add($1, (void * )$3); }                                     
                            | init_value                                                                { $$ = list_add(NULL, (void * )$1); }                                   
                            ;
class_declaration:            T_CLASS T_ID class_body T_SEMI                                            { $$ = AST_class_dcl($2, $3); }                                   
                            ;
class_body:                   parent T_LBRACE members_methods T_RBRACE                                  { $$ = AST_class_body($1, $3); }                               
                            ;
parent:                       T_COLON T_ID                                                              { $$ = $2; }                                 
                            | %empty                                                                    { $$ = NULL; }
                            ;
members_methods:              members_methods access member_or_method                                   { $$ = list_add($1, (void * )AST_member_or_method_w_acc($2, $3)); }     
                            | access member_or_method                                                   { $$ = list_add(NULL, (void * )AST_member_or_method_w_acc($1, $2)); }   
                            ;
access:                       T_PRIVATE T_COLON                                                         { $$ = ACCESS_PRIVATE; }                                       
                            | T_PROTECTED T_COLON                                                       { $$ = ACCESS_PROTECTED; }                                     
                            | T_PUBLIC T_COLON                                                          { $$ = ACCESS_PUBLIC; }                                                                                                                           
                            | %empty                                                                    { $$ = ACCESS_EMPTY; }                                         
                            ;
member_or_method:             member                                                                    { $$ = AST_mom_member($1); }                                   
                            | method                                                                    { $$ = AST_mom_method($1); }                                   
                            ;
member:                       var_declaration                                                           { $$ = $1; }                                                   
                            ;
var_declaration:              typename variabledefs T_SEMI                                              { $$ = AST_var_dcl($1, $2); }                                  
                            ;
variabledefs:                 variabledefs T_COMMA variabledef                                          { $$ = list_add($1, (void * )$3); }                            
                            | variabledef                                                               { $$ = list_add(NULL, (void * )$1); }                          
                            ;
variabledef:                  T_ID dims                                                                 { $$ = AST_variabledef($1, $2); } 
                            ;                             
method:                       short_func_declaration                                                    { $$ = $1; }                                                                   
                            ;
short_func_declaration:       short_par_func_header T_SEMI                                              { $$ = AST_short_func_dcl_short_par($1); }                     
                            | nopar_func_header T_SEMI                                                  { $$ = AST_short_func_dcl_no_par($1); }                        
                            ;
short_par_func_header:        func_header_start T_LPAREN parameter_type_list T_RPAREN                   { $$ = AST_short_par_func_header($1, $3); }                    
                            ;
func_header_start:            typename T_ID                                                             { $$ = AST_func_header_start($1, $2); }                          
                            ;
parameter_type_list:          parameter_type_list T_COMMA typename pass_dims                            { $$ = list_add($1, (void * )AST_parameter_type($3, $4)); }    
                            | typename pass_dims                                                        { $$ = list_add(NULL, (void * )AST_parameter_type($1, $2)); }  
                            ;
pass_dims:                    dims                                                                      { $$ = $1; }                                                   
                            | T_REFER                                                                   { $$ = type_ref(); }                                           
                            ;
nopar_func_header:            func_header_start T_LPAREN T_RPAREN                                       { $$ = $1; }                                                   
                            ;
global_var_declaration:       typename init_variabledefs T_SEMI                                         { $$ = AST_gvar_dcl($1, $2); }                         
                            ;
init_variabledefs:            init_variabledefs T_COMMA init_variabledef                                { $$ = list_add($1, (void * )$3); }                            
                            | init_variabledef                                                          { $$ = list_add(NULL, (void * )$1); }                          
                            ;
init_variabledef:             variabledef initializer                                                   { $$ = AST_init_variabledef($1, $2); }                         
                            ;
initializer:                  T_ASSIGN init_value                                                       { $$ = AST_initializer_init_value($2); }                       
                            | %empty                                                                    { $$ = AST_initializer_empty(); }                               
                            ;
func_declaration:             short_func_declaration                                                    { SEM_short_func_insert($1, NULL); $$ = NULL; }                               
                            | full_func_declaration                                                     { SEM_full_func_insert($1); $$ = $1; }             
                            ;
full_func_declaration:        full_par_func_header T_LBRACE decl_statements T_RBRACE                    { $$ = AST_full_func_dcl_full_par($1, $3); }                     
                            | nopar_class_func_header T_LBRACE decl_statements T_RBRACE                 { $$ = AST_full_func_dcl_nopar_class($1, $3); }                
                            | nopar_func_header T_LBRACE decl_statements T_RBRACE                       { $$ = AST_full_func_dcl_nopar($1, $3); }                      
                            ;
full_par_func_header:         class_func_header_start T_LPAREN parameter_list T_RPAREN                  { $$ = AST_full_par_func_header_class($1, $3); }               
                            | func_header_start T_LPAREN parameter_list T_RPAREN                        { $$ = AST_full_par_func_header_normal($1, $3); }              
                            ;
class_func_header_start:      typename func_class T_ID                                                  { $$ = AST_class_func_header_start($1, $2, $3); }                         
                            ;
func_class:                   T_ID T_METH                                                               { $$ = $1; }                                                 
                            ;
parameter_list:               parameter_list T_COMMA typename pass_variabledef                          { $$ = list_add($1, (void * )AST_parameter($3, $4)); }                             
                            | typename pass_variabledef                                                 { $$ = list_add(NULL, (void * )AST_parameter($1, $2)); }                
                            ;
pass_variabledef:             variabledef                                                               { $$ = AST_pass_variabledef($1, NULL, NULL); }                 
                            | T_REFER T_ID                                                              { $$ = AST_pass_variabledef(NULL, type_ref(), $2); }                                     
                            ;
nopar_class_func_header:      class_func_header_start T_LPAREN T_RPAREN                                 { $$ = $1; }                                                   
                            ;
decl_statements:              declarations statements                                                   { $$ = AST_dcl_stmt($1, $2); }                                     
                            | declarations                                                              { $$ = AST_dcl_stmt($1, NULL); }                                  
                            | statements                                                                { $$ = AST_dcl_stmt(NULL, $1); }                                  
                            | %empty                                                                    { $$ = AST_dcl_stmt(NULL, NULL); }                                
                            ;
declarations:                 declarations decltype typename variabledefs T_SEMI                        { $$ = list_add($1, (void*)AST_dcl($2, $3, $4)); }                     
                            | decltype typename variabledefs T_SEMI                                     { $$ = list_add(NULL, (void*)AST_dcl($1, $2, $3)); }                   
                            ;
decltype:                     T_STATIC                                                                  { $$ = true; }                                                 
                            | %empty                                                                    { $$ = false; }                                                
                            ;
statements:                   statements statement                                                      { $$ = list_add($1, (void * )$2); }                                     
                            | statement                                                                 { $$ = list_add(NULL, (void * )$1); }                                   
                            ;
statement:                    expression_statement                                                      { $$ = $1; }                                                   
                            | if_statement                                                              { $$ = $1; }                                                   
                            | while_statement                                                           { $$ = $1; }                                                   
                            | for_statement                                                             { $$ = $1; }                                                   
                            | return_statement                                                          { $$ = $1; }                                                   
                            | io_statement                                                              { $$ = $1; }                                                   
                            | comp_statement                                                            { $$ = $1; }                                                   
                            | T_CONTINUE T_SEMI                                                         { $$ = AST_stmt_basic(STMT_CONTINUE); }                        
                            | T_BREAK T_SEMI                                                            { $$ = AST_stmt_basic(STMT_BREAK); }                           
                            | T_SEMI                                                                    { $$ = AST_stmt_basic(STMT_EMPTY); }                           
                            ;
expression_statement:         general_expression T_SEMI                                                 { $$ = AST_stmt_expr($1); }                                    
                            ;
if_statement:                 T_IF T_LPAREN general_expression T_RPAREN statement if_tail               { $$ = AST_stmt_if($3, $5, $6); }                              
                            ;
if_tail:                      T_ELSE statement                                                          { $$ = $2; }                                                   
                            | %empty %prec LOWER_THAN_ELSE                                              { $$ = AST_stmt_basic(STMT_EMPTY); }          
                            ;
while_statement:              T_WHILE T_LPAREN general_expression T_RPAREN statement                    { $$ = AST_stmt_while($3, $5); }                               
                            ;
for_statement:                T_FOR T_LPAREN optexpr T_SEMI optexpr T_SEMI optexpr T_RPAREN statement   { $$ = AST_stmt_for($3, $5, $7, $9); }                         
                            ;

optexpr:                      general_expression                                                        { $$ = $1; }                                                   
                            | %empty                                                                    { $$ = AST_gen_expr_empty(); }                                 
                            ;
return_statement:             T_RETURN optexpr T_SEMI                                                   { $$ = AST_stmt_return($2); }                                                                        
                            ;
io_statement:                 T_CIN T_INP in_list T_SEMI                                                { $$ = AST_stmt_io($3, true); }                                
                            | T_COUT T_OUT out_list T_SEMI                                              { $$ = AST_stmt_io($3, false); }                               
                            ;
in_list:                      in_list T_INP in_item                                                     { $$ = list_add($1, (void * )$3); }                                     
                            | in_item                                                                   { $$ = list_add(NULL, (void * )$1); }                                    
                            ;
in_item:                      variable                                                                  { $$ = $1; }                                                   
                            ;
out_list:                     out_list T_OUT out_item                                                   { $$ = list_add($1, (void * )$3); }                                     
                            | out_item                                                                  { $$ = list_add(NULL, (void * )$1); }                                   
                            ;
out_item:                     general_expression                                                        { $$ = AST_o_item_gen_expr($1); }                              
                            | T_SCONST                                                                  { $$ = AST_o_item_str($1); }                                   
                            ;
comp_statement:               T_LBRACE decl_statements T_RBRACE                                         { $$ = AST_stmt_comp($2); }	                                   
                            ;
main_function:                main_header T_LBRACE decl_statements T_RBRACE                             { $$ = SEM_main_traverse($3); }                                                   
                            ;
main_header:                  T_INT T_MAIN T_LPAREN T_RPAREN                                            {  }                                                           
                            ;
%%

int main(int argc, char *argv[]) {
    char *input_file = NULL;
    bool optimize = false;

    // ========== 1. Argument Parsing ========== //
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-O1") == 0 || strcmp(argv[i], "-O") == 0) {
            optimize = true;
        } else if (strcmp(argv[i], "-Wall") == 0) {
            enable_warnings = true;
        } else if (argv[i][0] == '-') {
            printf("Unknown option: %s\n", argv[i]);
            return 1;
        } else {
            input_file = argv[i];
        }
    }

    if (input_file) {
        yyin = fopen(input_file, "r");
        if (yyin == NULL) {
            perror("Error opening file");
            return -1;
        }
    }

    // ========== 2. Frontend: Parsing & Semantics ========== //
    SYMTBL_create();
    gds = DS_create_global();

    int parse_result = yyparse();
    if (yyin) fclose(yyin);

    if (parse_result != 0 || !ast) {
        fprintf(stderr, "Parsing or Semantic analysis failed.\n");
        DS_destroy_global(gds);
        SYMTBL_destroy();
        return 1; 
    }

    #if (AST_DEBUG)
        AST_dump(ast, "ast.output");
    #endif

    // ========== 3. Middle-End: Ir Generation ========== //
    struct ir_program *prog = generate_ir(ast);
    if (!prog) {
        fprintf(stderr, "Critical Error: IR Generation failed.\n");
        return 1;
    }

    build_program_cfg(prog);

    // ========== 4. Optimization ========== //
    if (optimize) {
        printf("\n--- [ Running Optimization Pipeline (-O1) ] ---\n");

        cfg_simplify_program(prog);
        optimize_program_local(prog);
        cfg_simplify_program(prog);
        printf("Optimization complete.\n");
    }
    else {
        printf("\n--- [ Skipping Optimizations (-O0) ] ---\n");
    }

    // ========== 5. Output & Visualization ========== //
    printf("\n--- [ Final IR Code ] ---\n");
    print_program(prog);

    printf("\n--- [ Final CFG Analysis ] ---\n");
    Function *f = prog->functions;
    while (f) {
        print_cfg_edges(f);
        f = f->next;
    }

    // ========== 6. Cleanup ========== //
    #if (DATASPACE_DEBUG)
        DS_dump("ds.output");
    #endif

    DS_destroy_global(gds);
    SYMTBL_clear_scope();
    SYMTBL_destroy();
    program_destroy(prog);

    return 0;
}