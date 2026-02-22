/**Interpretador whachinga**/
#include <stdio.h>
#include <setjmp.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define NUM_FUNC        100
#define NUM_GLOBAL_VARS 100
#define NUM_LOCAL_VARS  200
#define NUM_BLOOK       100
#define ID_LEN          31
#define FUNC_CALLS      31
#define NUM_PARAMS      31
#define PROG_SIZE       10000
#define LOOP_NEST       31 

enum tok_types{DELIMITER, IDENTIFIER, NUMBER, KEYWORD, TEMP,
				STRING, BLOCK};
				
/* tokens c devem ser adicionados aqui. */
enum tokens {ARG, CHAR, INT, IF, ELSE, FOR, DO, WHILE,
			 SWITCH, RETURN, EOL, FINISHID, END};
			 
/* Operadores duplos devem ser adicionados aqui. */
enum double_ops{LT=1, LE, GT, GE, EQ, NE};

/* Contantes para chamar sntx_err(). */
enum error_msg
	{SYNTAX, UNBAL_PARENS, NO_EXP, EQUALS_EXPENTED,
	NOT_VAR, PARAM_ERR, SEMI_EXPECTED,
	UNBAL_BRACES, FUNC_UNDEF, TYPE_EXPECTED,
	NEST_FUNC, RET_NOCALL, PAREM_EXPECTED,
	WHILE_EXPECTED, QUOTE_EXPECTED, NOT_TEMP,
	TOO_MANY_LVARS};
	
char *prog;  /* Posição corente no código-fonte. */
char *p_buf; /* Aponta para o imício do buffer do programa. */	

jmp_buf e_buf; /*Mantém ambiente para longjmp. */

/*Uma matriz dessas estruturas manterá a informação associada
com as variáveis globais.*/
struct var_type{
	char var_name[32];
	int  var_type;
	int  value;
}global_vars[NUM_GLOBAL_VARS], local_var_stack[NUM_LOCAL_VARS];

struct func_type{
	char func_name[32];
	char *loc; /*posiçao do ponto de entrada da função no arquivo*/
}func_table[NUM_FUNC];

int call_stack[NUM_FUNC]; /*pilha de chamada, a chave para recursividade rsrs.*/

/*Tabela de busca de palavras reservadas*/
struct commands{
	char command[20];
	char tok;
}table[]={/* Comandos devem ser escritos aqui. */
	"if",     IF,
	"else",   ELSE,
	"for",    FOR,
	"do",     DO,
	"while",  WHILE,
	"char",   CHAR,
	"int",    INT,
	"return", RETURN,
	"end",    END,
	"",       END, /* Marca o fim da tabela. */
};

/*Pilha de formatos internos do wachinga.*/
struct inter_format{
	char name;
	int id;
	struct inter_format* next;
}
char token[80];
char token_type, tok;

int stack_call_top;	
int func_index;/* Índice para a tabela de funções. */
int gvar_index; /* Índice na tabela global de variáveis locais. */
int stack_localvar_top;

int ret_value; /* valor de retorno de função. */

void print(void), prescan(void);

void decl_global(void), call(void), putback(void);
void decl_local(void), local_push(struct var_type i);
void eval_exp(int *value), sntx_err(int error);
void exec_if(void), find_eob(void), exec_for(void);
void get_params(void), get_args(void);
void exec_while(void), func_push(int i), exec_do(void);
void assign_var(char *var_name, int value);
int load_progam(char *p, char *fname), find_var(char *s);
void interp_block(void), func_ret(void);
int func_pop(void), is_var(char *s), get_token(void);

char *find_func(char *name);

int main(int argc, char *argv[]){
	if(argc!=2){
		printf("Sintaxe: %s <nome_arquivo>\n",argv[0]);
		exit(1);
	}
	printf("\t\t\tInterpretando %s...\n\n\n\n", argv[1]);
	
	/* Aloca memória para o progama. */
	if((p_buf=(char*) malloc(PROG_SIZE))==NULL){
		printf("Falha de alocação\n");
		exit(1);
	}
	
	/* Carrega o programa a executar. */
	if(!load_progam(p_buf, argv[1])) exit(1);
	
	/* Inicializa buffer de long jmp. */
	if(setjmp(e_buf)) exit(1);
	
	/* Define ponteiro de programa para o início do buffer. */
	prog = p_buf;
	prescan(); /* Procura a posição de todas as funções e variáveis 
				globais no programa e converte seus nomes no formato
				interno do wachinga.*/			
				
	gvar_index = 0; /*Inicializa índice de variáveis globais. */
	lvartos    = 0; /* Inicializa índice da pilha de variáveis locais. */
	functos    = 0; /* Inicializa o índice da pilha de CALL. */
	
	/* Prepara chamada de main()*/
	prog = find_func("main"); /* Acha o ponto de ínicio do programa. */
	prog--; /* Volta para inicial (. */
	strcpy(token, "main");
	
	call(); /* inicia a interpretação de main(). */
	return 0;
}

/* Interpreta um único comando ou bloco de código, ela só retona da sua 
chamada inicial, se chame final ou um return for encontrado em main()*/
void interp_block(void){
	int value;
	char block = 0;
	
	do{
		token_type = get_token();
		/* Se estiver a interpretar um único comando retona ao
		encotrar o primeiro ponto-e-vírgula. */
		
		if(token_type==IDENTIFIER){
			/*não é palavra chave logo processa expressão. */
			putback();/* Devolve token para a entrada para posterior
						processamento. */
			eval_exp(&value);/*processa a expressão. */
			if(*token!=';') sntx_err(SEMI_EXPECTED);
		}
		else if(token_type==BLOCK){/* se delimitador de bloco*/
			if(*token == '{')/* é  um bloco*/
				block = 1; /* interpretando bloco não comando*/
			else return; /* é um } protanto devolve. */	
		}
		else /* é palavra chave. */
			switch(tok){
				case CHAR:
				case INT: /* declara variáveis locais. */
					putback();
					decl_local();
					break;
				case RETURN: /* retorna da chamada de função. */
					func_ret();
					return;
				case IF:
					exec_if();
					break;
				case ELSE:
					find_eob();
					break;
				case WHILE:
					exec_while();
					break;
				case DO:
					exec_do();
					break;
				case FOR:
					exec_for();
					break;
				case END:
					exit(0);
			}
	}while(tok!= FINISHID && block);
}

/* carrega um programa.*/
int load_progam(char *p, char *fname){
	FILE *fp;
	int i = 0;
	
	if((fp=fopen(fname, "rb"))== NULL) return 0;
	
	do{
		*p = getc(fp);
		*p++; i++;
	}while(!feof(fp) && i<PROG_SIZE);
	if(*(p-2)==0x1a) *(p-2)= '\0'; /* encera o programa com nulo. */
	
	else *(p-1) = '\0';
	fclose(fp);
	return 1;
}

/* Acha a posição de todas as funções no programa e armazena
	todas as variáveis globais. */
void prescan(void){
	char *p;
	char temp[32];
	int brace = 0;/* Quando 0, indica que a posição corrente está fora de 
					qualquer função.*/
	p = prog;
	func_index = 0;
	do{
		while(brace){/* Ignora código dentro de funções. */
			get_token();
			if(*token=='{') brace++;
			if(*token=='}') brace--;
		}
		get_token();
		
		if(tok == CHAR || tok == INT){/*É uma variável global. */
			putback();
			decl_global();
		}
		else if(token_type==IDENTIFIER){
			strcpy(temp, token);
			get_token();
			if(*token=='('){/* Tem que ser uma função. */
				func_table[func_index].loc = prog;
				strcpy(func_table[func_index].func_name, temp);
				func_index++;
				while(*prog!=')') prog++;
				prog++;
				/* Agora prog aponta para o abre chaves da função. */
			}
			else putback();
		}
		else if(*token == '{')brace++;
	}while(tok!=FINISHID);
	prog = p;
}

/*Devolve o ponto de entrada da função especificada. Devolve NULL se não encontrou.*/
char *find_func(char *name){
	register int i;
	for(i = 0; i<func_index; i++)
		if(!strcmp(name,func_table[i].func_name))
			return func_table[i].loc;
	return NULL;	
}

/* Declara uma variável global. */
void decl_global(void){
	get_token(); /*obtém o tipo*/
	
	global_vars[gvar_index].var_type = tok;
	global_vars[gvar_index].value = 0; /* inicializa com 0 */
	
	do{/* processa lista separada por vírgulas. */
		get_token(); /*obtém o nome*/
		strcpy(global_vars[gvar_index].var_name, token);
		get_token();
		gvar_index++;
		/* Essas variáveis não terão o campo tipo nem valor preenchidos
		temos que resolver isso. */
	}while(*token == ',');
	if(*token != ';') sntx_err(SEMI_EXPECTED);
}

/* Declara uma variável local. */
void decl_local(void){
	struct var_type i;
	get_token(); /* obtém o tipo. */
	
	i.var_type = tok;
	i.value = 0;
	
	do{/* Processa uma lista separada por vírgulas. */
		get_token(); /* onbtém o nome. */
		strcpy(i.var_name, token);
		local_push(i);
		get_token();
		gvar_index++; /* Está muito estranho isso daqui. */
	}while(*token == ',');
	if(*token != ';') sntx_err(SEMI_EXPECTED);
}

/* Chama uma função. */
void call(void){
	char *loc, *temp;
	int lvartemp;
	
	loc = find_func(token); /* Encontra o ponto de entrada da função. */
	
	if(loc==NULL){
		printf("Entrei onde não devieria\n");
		sntx_err(FUNC_UNDEF); /* função não definida. */
	}else{
		slvartemp = stack_localvar_top;/* Guarda índice da pilha de var locais. */
		get_args(); /* Obtém argumentos da função. */
		temp = prog;/* Salva endereço de retorno. */
		func_push(slvartemp); /* Salva índice da pilha de var locais. */
		prog = loc; /* Redefine prog para início da funçaõ. */
		
		get_params();/* Carrega os parâmetros da função com os valores dos argumentos. */
		interp_block();/* Interpreta a função. */
		prog = temp; /*redefine o ponteiro do programa.*/
		stack_localvar_top = func_pop(); /* Redefine a pilha de var locais.*/
	}
}

/* Empilha os argumentos de uma função na pilha de variáceis locais. */
void get_args(void){
	int value, count, temp[NUM_PARAMS];
	struct var_type i;
	
	count = 0;
	get_token();
	if(*token!='(')sntx_err(PAREM_EXPECTED);
	
	/* processa uma lista de valores separados por vírgulas.*/
	do{
		eval_exp(&value);
		temp[count] = value; /* salva temporariamente. */
		get_token();
		count++;
	}while(*token==',');
	count--;
	
	/* agora, empilha em local_var_stack na ordem invertida*/
	for(; count>=0; count--){
		i.value = temp[count];
		i.var_type = ARG;
		local_push(i);
	}
}	

/* Obtém parâmetros da função. */
void get_params(void){
	struct var_type *p;
	int i;
	
	i = stack_localvar_top-1;
	do{/* Processa lista de parâmetros separados por vírgulas. */
		get_token();
		p = &local_var_stack[i];
		if(*token!=')'){
			if(tok!= INT && tok!=CHAR) sntx_err(TYPE_EXPECTED);
			p->var_type = token_type;
			get_token();
			/* Liga nome do parâmetro com argumento que já está na pilha de variáveis locais. */
			strcpy(p->var_name, token);
			get_token();
			i--;
		}
		else break;
	}while(*token==',');
	if(*token!=')') sntx_err(PAREM_EXPECTED);
}

/* Retorna de uma função. */
void func_ret(void){
	int value;
	
	value = 0;
	/* Obtem o valor de retorno, se houver. */
	eval_exp(&value);
	ret_value = value;
}

/* Empilha uma variável local*/
void local_push(struct var_type i){
	if(stack_localvar_top>NUM_LOCAL_VARS)
		sntx_err(TOO_MANY_LVARS);
	
	local_var_stack[stack_localvar_top] = i;
	stack_localvar_top++;
}

/* Desempilha índice na pilha de variáveis locais.*/
int func_pop(void){
	stack_call_top--;
	if(stack_call_top<0) sntx_err(RET_NOCALL);
	return(call_stack[stack_call_top]);
}

/* Empilha índice da pilha de variáveis locais. */
void func_push(int i){
	if(stack_call_top>NUM_FUNC)
		sntx_err(NEST_FUNC);
	call_stack[stack_call_top] = i;
	stack_call_top++;
}

/* Atribui um valor a uma variável. */
void assign_var(char *var_name, int value){
	register int i;
	
	/* Primaeiro, veja se é uma variável local. */
	for(i = stack_localvar_top-1; i>=call_stack[stack_call_top-1]; i--){
		if(!strcmp(local_var_stack[i].var_name, var_name)){
			local_var_stack[i].value = value;
			return;
		}
	}
	if(i < call_stack[stack_call_top-1])
		/* Se não é local, tente na tabela de variáveis globais. */
		for(i = 0; i<NUM_GLOBAL_VARS; i++)
			if(!strcmp(global_vars[i].var_name, var_name)){
				global_vars[i].value = value ;
				return;
			}
	sntx_err(NOT_VAR);/* Variável não encontrada. */		
}

/* Encontra o valor de uma variável local. */
int find_var(char *s){
	register int i;
	
	/* Primeiro, veja se é uma variável local. */
	for(i = stack_localvar_top-1; i>=call_stack[functos-1]; i--)
		if(!strcmp(local_var_stack[i].var_name, s))
			return local_var_stack[i].value;
		
	/*Se não é local, tente na tabela de variáveis globais. */
	for(i = 0; i<NUM_GLOBAL_VARS; i++)
		if(!strcmp(global_vars[i].var_name, s))
			return global_vars[i].value;
		
	sntx_err(NOT_VAR); /* Variável não encontrada. */	
}

/*Determina se um identificador é uma variável.
	Retorna 1 se a variável é encontrada, 0 caso contrário*/
int is_var(char *s){
	register int i;

	/* Primeiro, veja se é uma variável local. */
	for(i = stack_localvar_top-1; i>=call_stack[functos-1]; i--)
		if(!strcmp(local_var_stack[i].var_name, s))
			return 1;
		
	/*Se não é local, tente na tabela de variáveis globais. */
	for(i = 0; i<NUM_GLOBAL_VARS; i++)
		if(!strcmp(global_vars[i].var_name, s))
			return 1;
	
    return 0;	
}

/* Executa um comando if. */
void exec_if(void){
	int cond;
	eval_exp(&cond);/* Obtém expressão esquerda. */
	if(cond){/* é verdadeira, portanto processa o alvo do if*/
		interp_block();
	}
	else{/* Caso contrário ignore o bloco de if e processa o ELSE, se existir*/
		find_eob();/* Acha o início da próxima linha. */
		get_token();
		
		if(tok!=ELSE){
			putback();/* Devolve o token se não é ELSE. */
			return;
		}
		interp_block();
	}
}

/* Executa um laço while. */
void exec_while(void){
	int cond;
	char *temp;
	
	putback();
	temp = prog; /* slava a posição do início do laço while. */
	get_token();
	eval_exp(&cond); /* Verifica a espressação condicional. */
	if(cond) interp_block(); /* Se verdadeira, interpreta. */
	else{/* Caso contrário ignore o laço. */
		find_eob();
		return;
	}
	prog = temp; /* Volta para o início do laço. */
}

/* Executa um laço do. */
void exec_do(void){
	int cond;
	char *temp;
	
	putback();
	temp = prog;/* Salva posição do início do laço do. */
	
	get_token();/* Obtém o início do loop. */
	interp_block(); /* Interpreta o laço. */
	get_token();
	if(tok!=WHILE) sntx_err(WHILE_EXPECTED);
	eval_exp(&cond); /* Verifica a condição do laço. */
	if(cond) prog = temp; /* Se verdadeiro, repete caso contrário continua. */
}

/*Acha o fin de um bloco*/
void find_eob(void){
	int brace;
	get_token();
	brace = 1;
	do{
		get_token();
		if(*token == '{') brace++;
		else if(*token == '}') brace--;
	}while(brace);
}

/* Executa um laço for. */
void exec_for(void){
	int cond;
	char *temp, *temp2;
	int brace;
	
	get_token();
	eval_exp(&cond); /* Inicializa a expressão. */
	if(*token!=';') sntx_err(SEMI_EXPECTED);
	prog++; /*passa do ;*/
	temp = prog;/* temp aponta para a expressão condicional.*/
	for(;;){
		eval_exp(&cond);/* Verifica a expressão. */
		if(*token!=';') sntx_err(SEMI_EXPECTED);
		prog++; /* Passa do ;. */
		temp2 = prog;/*temp2 aponta para a espressão de incremento.*/
		/* Acha o início do bloco for. */
		brace = 1;
		while(brace){
			get_token();
			if(*token=='(') brace++;
			if(*token==')') brace--;
		}
		
		if(cond) interp_block(); /* Se verdadeiro, interpreta. */
		else{/* Caso contrário, ignora o laço. */
			find_eob();
			return;
		}
		prog = temp2;
		eval_exp(&cond); /* Efectua o inceremnto. */
		prog = temp;/* Volta para o início. */
	}
}