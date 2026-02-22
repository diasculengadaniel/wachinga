/** Funções da biblioteca interna. */
/* Este arquivo define o interfaceamento apropriado para a chamada de funções da 
biblioteca padrão de C e algumas minhas gambiarras Hahahah.*/

#include <conio.h>
#include <stdio.h>
#include <stdlib.h>

extern char *prog;
extern char token[80];
extern char token_type;
extern char tok;

enum tok_types {DELIMITER, IDENTIFIER, NUMBER, KEYWORD, TEMP,
				STRING, BLOCK};
				
enum error_msg
	{SYNTAX, UNBAL_PARENS, NO_EXP, EQUALS_EXPENTED,
	NOT_VAR, PARAM_ERR, SEMI_EXPECTED,
	UNBAL_BRACES, FUNC_UNDEF, TYPE_EXPECTED,
	NEST_FUNC, RET_NOCALL, PAREM_EXPECTED,
	WHILE_EXPECTED, QUOTE_EXPECTED, NOT_TEMP,
	TOO_MANY_LVARS};
	
/*Funções da biblioteca*/
int getche(void); /* Lê um caractere do teclado e retrona seu valor. */
int putch(int ch);/* Exibe um caractere na tela. */
int puts(const char *s); /* Exibe uma string na tela. */

/*Não fazem parte da biblioteca padrão mas também da biblioteca(minhas gambiarras).*/
int getnum(void); /* Lê um inteiro do teclado e retorna seu valor. */
int print(char *s);/* Envia uma string para tela. */

/* Essas aqui são funções que fazem o trabalho pesado(do interpretador)*/
int get_token(void);
void sntx_err(int error), eval_exp(int *result);
void putback(void);

/* Obtém um caractere do console. */
char call_getche(){
	char ch;
	ch = getche();
	while(*prog!=')') prog++;
	prog++; /* Avança até ao final da linha. */
	return ch;
}

/* Exibe um caractere na tela. */
void call_putch(){
	int value;
	eval_exp(&value);
	printf("%c", value);
}

/* Chama puts()*/
int call_puts(void){
	get_token();
	if(*token!='(') sntx_err(PAREM_EXPECTED);
	get_token();
	if(token_type!=STRING) sntx_err(QUOTE_EXPECTED);
	puts(token);
	get_token();
	if(*token!=')') sntx_err(PAREM_EXPECTED);
	
	get_token();
	if(*token!=';') sntx_err(SEMI_EXPECTED);
	putback();
	return 0;
}

/* Uma função embutida de saída para o console. */
int print(char *s){
	int i;
	
	get_token();
	if(*token!='(') sntx_err(PAREM_EXPECTED);
	
	get_token();
	if(token_type==STRING){
		printf("%s", token);
	}
	else{ /* Exibe um número.*/
		putback();
		eval_exp(&i);
		printf("%d", i);
	}
	get_token();
	if(*token!=')') sntx_err(PAREM_EXPECTED);
	
	get_token();
	if(*token!=';') sntx_err(PAREM_EXPECTED);
	putback();
	return 0;
}

/* Lê um inteiro do teclado. */
int getnum(void){
	char s[80];
	
	gets(s);
	while(*prog!=')') prog++;
	prog++; /* Avança até o fim da linha. */
	return atoi(s);
}