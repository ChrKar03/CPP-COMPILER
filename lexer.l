%{
    #include "utils.h"
    #include "types.h"
    #include "ast.h"
    #include "parser.tab.h" 

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <math.h>
    #include <ctype.h>
    
    char str_buf[MAX_LEX_LEN];
    int error_counter = 0;

    void print_token(int token_id);
    int str_to_int(char *str);
    float str_to_float(char *str);
    char interpret_char_literal(const char *yytext);
    char* delete_char(char* s, char ch);
    void yyerror(const char* err);
%}

%option noyywrap 
%option case-insensitive
%option yylineno

%x STRING 
%x SINGLE_LINE_COMMENT
%x MULTI_LINE_COMMENT

LETTER          [A-Za-z]
ALPHANUM        [A-Za-z0-9]
ALPHANUM_       [A-Za-z0-9_]

BIN_INT         [1][01]*
OCT_INT         [1-7][0-7]*  
DEC_INT         ([1-9][0-9]*|0)   
HEX_INT         [1-9a-fA-F][0-9a-fA-F]*  

EULER           [eE][+-]?{DEC_INT}

/* dekto to 180.100 (2 0's sto telos) alla oxi to 7.00. Gia na mhn 
einai dekta genika panw apo 1 0 sto telos allazw 0* se 0? sta fractional parts*/

/* Apodekto to 0XA. enw leei xreiazetai toulax 1 ari8mo meta apo . */

BIN_FRAC        \.([01]*[1]0*|0)
OCT_FRAC        \.([0-7]*[1-7]0*|0)
DEC_FRAC        ((\.([0-9]*[1-9]0*|0)({EULER})?)|({DEC_INT}{EULER}))
HEX_FRAC        \.([0-9a-fA-F]*[1-9a-fA-F]0*|0)

/* Leave dec at the end for priority reasons (0x would be recognized as 0) */
ID              {LETTER}({ALPHANUM_}*{ALPHANUM})?
ICONST          0[bB]{BIN_INT}|0[oO]{OCT_INT}|0[xX]{HEX_INT}|{DEC_INT} 
FCONST          (0[bB](0|{BIN_INT})?{BIN_FRAC}|0[oO](0|{OCT_INT})?{OCT_FRAC}|0[xX](0|{HEX_INT})?{HEX_FRAC}|{DEC_INT}?{DEC_FRAC}) 
CCONST          '(([^\\])|(\\[nftrbv]))'   

%%  

"TYPEDEF"                       { print_token(T_TYPEDEF); return T_TYPEDEF; }
"CHAR"                          { print_token(T_CHAR); return T_CHAR; }
"INT"                           { print_token(T_INT); return T_INT; }
"FLOAT"                         { print_token(T_FLOAT); return T_FLOAT; }
"CONST"                         { print_token(T_CONST); return T_CONST; }
"CLASS"                         { print_token(T_CLASS); return T_CLASS; }
"PRIVATE"                       { print_token(T_PRIVATE); return T_PRIVATE; }
"PROTECTED"                     { print_token(T_PROTECTED); return T_PROTECTED; }
"PUBLIC"                        { print_token(T_PUBLIC); return T_PUBLIC; }
"VOID"                          { print_token(T_VOID); return T_VOID; }
"STATIC"                        { print_token(T_STATIC); return T_STATIC; }
"CONTINUE"                      { print_token(T_CONTINUE); return T_CONTINUE; }
"BREAK"                         { print_token(T_BREAK); return T_BREAK; }
"THIS"                          { print_token(T_THIS); return T_THIS; }
"IF"                            { print_token(T_IF); return T_IF; }
"ELSE"                          { print_token(T_ELSE); return T_ELSE; }
"WHILE"                         { print_token(T_WHILE); return T_WHILE; }
"FOR"                           { print_token(T_FOR); return T_FOR; }
"RETURN"                        { print_token(T_RETURN); return T_RETURN; }
"CIN"                           { print_token(T_CIN); return T_CIN; }
"COUT"                          { print_token(T_COUT); return T_COUT; }
"MAIN"                          { print_token(T_MAIN); return T_MAIN; }

"||"                            { print_token(T_OROP);   yylval.strval = strdup(yytext); return T_OROP; }
"&&"                            { print_token(T_ANDOP);  yylval.strval = strdup(yytext); return T_ANDOP; }
"=="|"!="                       { print_token(T_EQUOP);  yylval.strval = strdup(yytext); return T_EQUOP; }
">"|">="|"<"|"<="               { print_token(T_RELOP);  yylval.strval = strdup(yytext); return T_RELOP; }
"+"|"-"                         { print_token(T_ADDOP);  yylval.strval = strdup(yytext); return T_ADDOP; }
"*"|"/"|"%"                     { print_token(T_MULOP);  yylval.strval = strdup(yytext); return T_MULOP; }
"!"                             { print_token(T_NOTOP);  yylval.strval = strdup(yytext); return T_NOTOP; }
"++"|"--"                       { print_token(T_INCDEC); yylval.strval = strdup(yytext); return T_INCDEC; }
"SIZEOF"                        { print_token(T_SIZEOP); yylval.strval = strdup(yytext); return T_SIZEOP; }

"("                             { print_token(T_LPAREN); return T_LPAREN; }
")"                             { print_token(T_RPAREN); return T_RPAREN; }
";"                             { print_token(T_SEMI); return T_SEMI; }
"."                             { print_token(T_DOT); return T_DOT; }
","                             { print_token(T_COMMA); return T_COMMA; }
"="                             { print_token(T_ASSIGN); return T_ASSIGN; }
":"                             { print_token(T_COLON); return T_COLON; }
"["                             { print_token(T_LBRACK); return T_LBRACK; }
"]"                             { print_token(T_RBRACK); return T_RBRACK; }
"&"                             { print_token(T_REFER); return T_REFER; }
"{"                             { print_token(T_LBRACE); return T_LBRACE; }
"}"                             { print_token(T_RBRACE); return T_RBRACE; }
"::"                            { print_token(T_METH); return T_METH; }
">>"                            { print_token(T_INP); return T_INP; }
"<<"                            { print_token(T_OUT); return T_OUT; }

{ID}                            { print_token(T_ID);     yylval.strval = strdup(yytext); return T_ID; }
{ICONST}                        { print_token(T_ICONST); yylval.intval = str_to_int(yytext); return T_ICONST; }
{FCONST}                        { print_token(T_FCONST); yylval.floatval = str_to_float(yytext); return T_FCONST; }
{CCONST}                        { print_token(T_CCONST); yytext = delete_char(yytext, '\''); yylval.charval = interpret_char_literal(yytext); return T_CCONST; }

\"                              { strcpy(str_buf, ""); BEGIN(STRING); }
<STRING>\"                      { yylval.strval = strdup(str_buf); BEGIN(INITIAL); return T_SCONST; }
<STRING>\\(\n|\r\n)             { }
<STRING>(\n|\r\n)               { yyerror("New line found without \\."); }
<STRING>(\\.|[^"\\])            {   
                                    char c = interpret_char_literal(yytext);
                                    strncat(str_buf, &c, 1);
                                }                  
<STRING><<EOF>>                 { yyerror("End of string without closing it."); }
<STRING>.                       { yyerror("Unknown character."); }

"//"                            { BEGIN(SINGLE_LINE_COMMENT); }
<SINGLE_LINE_COMMENT>(\n|\r\n)  { BEGIN(INITIAL); }
<SINGLE_LINE_COMMENT>.          { }

"/*"                            { BEGIN(MULTI_LINE_COMMENT); }
<MULTI_LINE_COMMENT>"*/"        { BEGIN(INITIAL); }
<MULTI_LINE_COMMENT>.|\n        { }

[ \t]+                          { } 
[\n|\r\n]                       { }

<<EOF>>                         { print_token(T_EOF); return T_EOF; }

.                               { yyerror("Unknown character."); }

%%

void print_token(int token_id) {
    if(FLEX_DEBUG == 0) return;
    
    if(token_id == T_ICONST)
        printf("[LINE %d] INTEGER TOKEN '\%s\' (%d). Base 10: %d\n", yylineno, yytext, token_id, str_to_int(yytext));
    else if(token_id == T_FCONST)
        printf("[LINE %d] FLOATING TOKEN '\%s\' (%d). Base 10: %f\n", yylineno, yytext, token_id, str_to_float(yytext));
    else
        printf("[LINE %d] TOKEN '\%s\' (%d)\n", yylineno, yytext, token_id);
}

float BinToFloat(char *str) {
    float num = strtoll(str + 2, &str, 2); // skip 0b
    char *dot = str;

    int i = 1;
    dot++; 
    while (*dot) {
        num += (*dot - '0') * (1.0f / pow(2, i++));
        dot++;
    }

    return num;
}

float OctToFloat(char *str) {
    float num = strtoll(str + 2, &str, 8); // skip 0o 
    char *dot = str;

    int i = 1;
    dot++; 
    while (*dot) {
        num += (*dot - '0') * (1.0f / pow(8, i++));
        dot++;
    }

    return num;
}

float DecToFloat(char *str) {
    float num = strtoll(str, &str, 10); // no prefix
    char *dot = str;

    if (*dot == '.') {
        dot++; 
        int i = 1;
        while (isdigit(*dot)) {
            num += (*dot - '0') * (1.0f / pow(10, i++));
            dot++;
        }
    }

    if (*dot == 'e' || *dot == 'E') {
        dot++;
        int exp_sign = 1;
        if (*dot == '+') dot++;
        else if (*dot == '-') { exp_sign = -1; dot++; }

        int exp = (int) strtoll(dot, NULL, 10);
        num *= powf(10, exp_sign * exp);
    }

    return num;
}

float HexToFloat(char *str) {
    float num = strtoll(str + 2, &str, 16); // skip 0x 
    char *dot = str;

    int i = 1;
    dot++; 
    while (*dot) {
        int digit;
        if (isdigit(*dot)) digit = *dot - '0';
        else digit = 10 + (tolower(*dot) - 'a');
        num += digit * (1.0f / pow(16, i++));
        dot++;
    }

    return num;
}

int str_to_int(char *str) {
    switch (tolower(str[1])) {
        case 'b': return (int) strtoll(&str[2], NULL, 2);
        case 'o': return (int) strtoll(&str[2], NULL, 8);
        case 'x': return (int) strtoll(&str[2], NULL, 16);
        default:  return (int) strtoll(str, NULL, 10);
    }
}

float str_to_float(char *str) {
    switch (tolower(str[1])) {
        case 'b': return BinToFloat(str);
        case 'o': return OctToFloat(str);
        case 'x': return HexToFloat(str);
        default:  return DecToFloat(str);
    }
}

char interpret_char_literal(const char *yytext) {
    char c;

    if (strlen(yytext) == 2) {
        switch (yytext[1]) {
            case 'n':  c = '\n'; break;
            case 't':  c = '\t'; break;
            case 'f':  c = '\f'; break;
            case 'r':  c = '\r'; break;
            case 'b':  c = '\b'; break;
            case 'v':  c = '\v'; break;
            default:   c = yytext[1]; break;
        }
    } else {
        c = yytext[0];
    }

    return c;
}

char* delete_char(char* s, char ch) {
    int i, j;
    int len = strlen(s);
    for (i = j = 0; i < len; i++) {
        if (s[i] != ch) {
            s[j++] = s[i];
        }
    }
    s[j] = '\0';
    return s;
}

void yyerror(const char* err) {
    error_counter++;
    printf("[ERROR - LINE %d] %s\n", yylineno, err);

    if(error_counter == 5) { 
        printf("MAXIMUM ERRORS FOUND.\n");
        exit(EXIT_FAILURE);
    }

    yyless(1);
}