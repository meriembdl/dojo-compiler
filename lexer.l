%option noyywrap yylineno nodefault nounput noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "sem.h"
#include "errors.h"
#include "parser.tab.h"

/* every token records its line for B's @n.first_line */
#define LOC do { \
    yylloc.first_line = yylloc.last_line = yylineno; /* It records the line number where the token was found. */ \
    yylloc.first_column = yylloc.last_column = 0; \
} while (0)

static char *dupstr(const char *s, size_t n) {
    char *r = malloc(n + 1);
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

/* identifiers are case-insensitive: store them in lowercase */
static char *lower_dup(const char *s) {
    char *r = dupstr(s, strlen(s));
    for (char *p = r; *p; p++) *p = (char)tolower((unsigned char)*p);
    return r;
}
%}

DIGIT   [0-9]
LETTER  [A-Za-z]

%%
[ \t\r\n]+                  { }                              /* ignore spaces */

"--".*                      { }                              /* ignore comments */

"hajime"                    { LOC; return HAJIME; }          /* LOC to save which line we found hajime in, then return HAJIME to bison */
"matte"                     { LOC; return MATTE; }

"Soto"                      { LOC; return T_INT; }
"Uchi"                      { LOC; return T_FLOAT; }
"Kochi"                     { LOC; return T_STRING; }
"Chi"                       { LOC; return T_CHAR; }
"Void"                      { LOC; return T_VOID; }

"Kiai"                      { LOC; return PRINT; }
"Ukemi"                     { LOC; return READ; }
"Renrakuwaza"               { LOC; return IF; }
"Kaeshi"                    { LOC; return ELSE; }
"Tomoe-nage"                { LOC; return LOOP; }
"Kuzushi"                   { LOC; return BREAK; }
"Seoi-nage"                 { LOC; return RETURN; }
"Osaekomi"                  { LOC; return END; }

"AND"                       { LOC; return AND; }
"OR"                        { LOC; return OR; }
"NOT"                       { LOC; return NOT; }

"/tai-otchi/"               { LOC; return CAST; }
"/+"                        { LOC; return INC; }
"/-"                        { LOC; return DEC; }

"^_"                        { LOC; return OPENPARENTH; }     /* functions parentheses to declare variables*/
"_^"                        { LOC; return CLOSEPARENTH; }
"|"                         { LOC; return BAR; }             /* when you have many parameters*/
"("                         { LOC; return OPENGR; }          /* parentheses are used only when grouping eg : (a+b)/c */
")"                         { LOC; return CLOSEGR; }

":"                         { LOC; return DECLAREINIT; }
"~"                         { LOC; return ASSIGN; }

"=="                        { LOC; return EQ; }
"!="                        { LOC; return NE; }
">="                        { LOC; return GE; }
"<="                        { LOC; return LE; }
">"                         { LOC; return GT; }
"<"                         { LOC; return LT; }

"+"                         { LOC; return PLUS; }
"-"                         { LOC; return MINUS; }
"*"                         { LOC; return STAR; }
"/"                         { LOC; return SLASH; }
"%"                         { LOC; return MOD; }

{LETTER}({LETTER}|{DIGIT}|_)*   {LOC;
                            yylval.str = lower_dup(yytext); /* identifiers are case-insensitive, so store the lowercase version */
                            return IDENT;
                            }

{DIGIT}+"."{DIGIT}+         {LOC;
                            yylval.fval = (float)atof(yytext); /* text to numeric */
                            return FLOAT_LIT;
                            }/*float*/

{DIGIT}+                    {LOC;
                            yylval.ival = atoi(yytext); /* text to numeric */
                            return INT_LIT;
                            }/*int*/

\"[^"\n]*\"                 {LOC;
                            yylval.str = dupstr(yytext + 1, (size_t)yyleng - 2); /*recognize only the text inside the "text" */
                            return STRING_LIT;
                            }/*string*/

\"[^"\n]*                   {report_error(yylineno, "unterminated string");}/* unterminated string => shall report an error */

\'[^'\n]\'                  {LOC;
                            yylval.cval = yytext[1]; /*extract only the char inside the 'chat' */
                            return CHAR_LIT;
                            }/*char*/

\'[^'\n]*\'                 {report_error(yylineno,
                            "invalid character literal %s (must hold exactly one character)",
                            yytext);
                            }/*unterminated char*/

\'[^'\n]*                   {report_error(yylineno, "unterminated character literal");}

.                           { report_error(yylineno, "unexpected character: %s", yytext); }

%%
