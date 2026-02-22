/*Analisador recursivo descendente de expressões inteiras
que pode incluir variáveis e chamdas de funções*/

#include <setjmp.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define NUM_FUNC        100
#define NUM_GLOBAL_VARS 100
#define NUM_LOCAL_VARS  100
#define ID_LEN          31
#define FUNC_CALLS      31
#define PROG_SIZE       10000
#define FOR_NEST        31

enum tok_types{DELIMITER, IDENTIFIER, NUMBER, KEYWORD, TEMP,
			   STRING, BLOCK};
			   
enum tokens{ARG, CHAR, INT, IF, ELSE, FOR, DO, WHILE,
			SWITCH, RETURN, EOL, FINISHID, END};

enum double_ops{LT=1, LE, GT, GE, EQ, NE};

enum error_msg{
	SYNTAX, UNBAL_PARENS, NO_EXP, EQUALS_EXPENTED,
	NOT_VAR, PARAM_ERR, SEMI_EXPECTED,
	UNBAL_BRACES, FUNC_UNDEF, TYPE_EXPECTED,
	NEST_FUNC, RET_NOCALL, PAREM_EXPECTED,
	WHILE_EXPECTED, QUOTE_EXPECTED, NOT_TEMP,
	TOO_MANY_LVARS};

extern char *prog;/*posiçaão corrente no código fonte*/
extern char *p_buf;/*aponta para o início do buffer do código fonte*/
extern jmp_buf e_buf;/*mantém o endereço para o longjmp()*/

/*Uma matriz dessas estruturas manterá a informação associada
com as variáveis globais.*/
extern struct var_type{
	char var_name[ID_LEN];
	int var_type;
	int value;
}globla_vars[NUM_GLOBAL_VARS];			   

/*pilha de chamadas de função*/
extern struct func_type{
	char func_name[ID_LEN];
	char *loc; /*posiçao do ponto de entrada da função no arquivo*/
}func_stack[NUM_FUNC];

/*Tabela de busca de palavras reservadas*/
extern struct commands{
	char command[20];
	char tok;
}table[];

/*Funções da "biblioteca padrão" são declaradas aqui para que
possam ser colocadas na tabela interna de funções que segue*/

int call_getche(void), call_putch(void);
int call_puts(void), print(void), getnum(void);

struct intern_func_type{
	char *f_name;
	int (*p)();/*ponteiro para função*/
}intern_func[]={
	"getche", call_getche,
	"putch",  call_putch,
	"puts",   call_puts,
	"print",  print,
	"getnum", getnum,
	"", 0/*fim da lista*/
};

extern char token[80]; /*representção string do token*/
extern char token_type;
extern char tok;/*reprentação interna do token*/

extern int ret_value;/*valor de retorno da função*/

/*Funções que fazem a magia acontecer.*/
void eval_exp (int *value), eval_exp1(int *value);
void eval_exp2(int *value);
void eval_exp3(int *value), eval_exp4(int *value);
void eval_exp5(int *value), atom(int *value);
void eval_exp0(int *value);
void sntx_err(int error), putback(void);
void assign_var(char *var_name, int value);
int isdelim(char c), look_up(char *s), iswhite(char c);
int find_var(char *s), get_token(void);
int internal_func(char *s);
int is_var(char *s);
char *find_func(char *name);
void call(void);

/*ponto de entrada do analisador*/
void eval_exp(int *value){
	get_token();
	if(!*token){
		sntx_err(NO_EXP);
		return;
	}
	if(*token==';'){
		*value = 0;/*expressão vazia. Testa o caso em que ternimanos o sinal de multiplicação
		e logo em seguida vem o ponto e vírgula isso pode causar problemas, se não estiveres a
		tratar corretamente este erro de sintaxe.*/
		return;
	}
	eval_exp0(value);
	putback();/*devolve o último token lido para a entrada*/
}

/*processa uma expressão de atribuição*/
void eval_exp0(int *value){
	char temp[ID_LEN];/*guarda nome da variável que está recebendo a atribuição*/
	
	register int temp_tok;
	if(token_type == IDENTIFIER){
		if(is_var(token)){/*se é uma variável veja se é uma atribuição*/
			strcpy(temp, token);
			temp_tok = token_type;
			get_token();
			if(*token == '='){/*é uma atribuição*/
				get_token();
				eval_exp0(value);/*obtém o valor atribuir*/
				assign_var(temp, *value);/*atribui o valor*/
				return;
			}
			else{/*não é uma atribução.*/
				putback();/*restaura a valor do token*/
				strcpy(token, temp);
				token_type = temp_tok;
			}
		}
	}
	eval_exp1(value);
}
/*Esta matriz é usada por eval_exp1().Como alguns 
compiladores não permitem inicializar uma matriz dentro
de uma função ela é definida como variável global*/

char relops[7]={
	LT, LE, GT, EQ, NE, 0
};

/*processa operadores relacionais*/
void eval_exp1(int *value){
	int partial_value;
	register char op;
	
	eval_exp2(value);
	op = *token;
	if(strchr(relops, op)){
		get_token();
		eval_exp2(&partial_value);
		switch(op){/*efectua o operador relacional*/
			case LT:
				*value = *value < partial_value;
				break;
			case LE:
				*value = *value <= partial_value;
				break;
			case GT:
				*value = *value > partial_value;
				break;
			case GE:
				*value = *value >= partial_value;
				break;
			case EQ:
				*value = *value == partial_value;
				break;
			case NE:
				*value = *value != partial_value;
				break;
		}
	}
}

/*soma ou subtarai dois termos*/
void eval_exp2(int *value){
	register char op;
	int partial_value;
	
	eval_exp3(value);
	while((op = *token) == '+'|| op == '-'){
		get_token();
		eval_exp3(&partial_value);
		switch(op){/* soma ou subtrai*/
			case '-':
				*value = *value - partial_value;
				break;
			case '+':
				*value = *value + partial_value;
				break;
		}
	}
}

/*multiplica ou divide dois factores*/
void eval_exp3(int *value){
	register char op;
	int partial_value, t;
	
	eval_exp4(value);
	while((op = *token)=='*' || op == '/' || op == '%'){
		get_token();
		eval_exp4(&partial_value);
		switch(op){
			case '*':
				*value = *value * partial_value;
				break;
			case '/':
				*value = *value * partial_value;
				break;
			case '%':
				t = (*value)/ partial_value; 
				*value = *value-(t * partial_value);
				break;
				/*Edit1:Calculei o resto sem aplicar o operador '%' simplesmente
				porque aplicar o algoritmo da divisão é mais divertido,
				mas ser substituido por "*value = *value % partial_value"
				Edit2: não há qualquer diferença porque '%' é uma função é de certeza que o código
				que roda é o mesmo que eu escrevi*/
		}
	}
}

/*é um + ou - unário.*/
void eval_exp4(int *value){
	register char op;
	op = '\0';
	if(*token=='+' || *token =='-'){
		op = *token;
		get_token();
	}
	eval_exp5(value);
	if(op)
		if(op=='-') *value = -(*value);
}

/*Processa expressões com parênteses.*/
void eval_exp5(int *value){
	if((*token == '(')){
		get_token();
		eval_exp0(value);/*obtém subexpressão*/
		if(*token !=')') sntx_err(PAREM_EXPECTED);
		get_token();
	}
	else atom(value);
}

/*Acha o valor de número, variável ou função*/
void atom(int *value){
	int i;
	switch(token_type){
		case IDENTIFIER:
			i = internal_func(token);
			if(i!= -1){/*chama função da "biblioteca padrão"*/
				*value = (*intern_func[i].p)();
			}
			else
				if(find_func(token)){/*chama função definida pelo usuário*/
					call();
					*value = ret_value;
				}
				else *value = find_var(token);/*obtém vlaor da variável*/
				get_token();
				return;
				
		case NUMBER: /* é uma constante numérica*/
			*value = atoi(token);
			get_token();
			return;
			
		case DELIMITER:/*veja se é uma constante caractere*/
			if(*token =='\''){
				*value = *prog;
				prog++;
				if(*prog!='\'')sntx_err(QUOTE_EXPECTED);
				prog++;
				get_token();
			}
			return;
			
		default:
			if(*token==')') return; /*processo expressão vazia*/
			else sntx_err(SYNTAX); /*erro de sintaxe*/
	}
}

/*Exibe uma mensagem de erro.*/
void sntx_err(int error){
	char *p, *temp;
	int linecount = 0;
	register int i;
	
	static char *e[] ={
		"erro de sintaxe",
		"parênteses desbalanceados",
		"falta uma expressão",
		"esperado sinal de igual",
		"não é uma variável",
		"erro de parâmetro",
		"esperado ponto-e-vírgula",
		"chaves desbalanceadas",
		"função não definida",
		"esperado identificador de tipo",
		"excessivas chamadas aninhadas de função",
		"return sem chamada",
		"esperado parênteses",
		"esperado while",
		"esperando fechar aspas",
		"não é uma string",
		"excessivas variáveis"
	};
	
	printf("%s", e[error]);
	p = p_buf;
	while(p != prog){/*encontra linha do erro*/
		p++;
		if(*p=='\r'){
			linecount++;
		}
	}
	printf("na linha %d\n", linecount);
	
	temp = p;
	for(i = 0; i<20 && p>p_buf && *p!='\n'; i++, p--);
	for(i = 0; i<30 && p<=temp; i++, p++)printf("%c", *p);
	
	longjmp(e_buf, 1); /*retorna para um lugar seguro*/
}

/*obtém um token*/
int get_token(void){
	register char *temp;
	
	token_type = 0; tok =0;
	
	temp = token;
	*temp = '\0';
	
	/*ignora espaço vazio*/
	while(iswhite(*prog)&& *prog) ++prog;
	
	if(*prog=='\r'){
		++prog; ++prog;
		/*ignora espaço vazio*/
		while(iswhite(*prog)&& *prog) ++prog;
	}
	
	if(*prog =='\0'){/*fim do arquivo*/
		*token = '\0';
		tok = FINISHID;
		return(token_type = DELIMITER);
	}
	
	if(strchr("{}", *prog)){/*delimitador de bloco*/
		*temp = *prog;
		temp++;
		*temp = '\0';
		prog++;
		return (token_type = BLOCK);
	}
	
	/*procura por comentário*/
	if(*prog=='/'){
		if(*(prog+1)=='*'){/*é um comentário*/
			prog +=2;
			do{/*procura fim do comentário*/
				while(*prog != '*')prog++;
				prog++;
			}while(*prog != '/');
			prog++;
		}
	}
	
	if(strchr("!<>=", *prog)){/*é ou pode ser um operador relacional*/
		switch(*prog){
			case '=': if(*(prog+1)=='='){
						prog++; prog++;
						*temp = EQ;
						temp++; *temp = EQ; temp++;
						*temp = '\0';
					}
			break;
		
			case '!': if(*(prog+1)=='='){
						prog++; prog++;
						*temp = NE;
						temp++; *temp = NE; temp++;
						*temp = '\0';
					}
			break;

			case '<': if(*(prog+1)=='='){
						prog++; prog++;
						*temp = LE; temp++; *temp = LE;
					}else{
						prog++;
						*temp = LT;
					}
					temp++;
					*temp = '\0';
					break;
					
			case '>': if(*(prog+1)=='='){
						prog++; prog++;
						*temp = GE; temp++; *temp = GE;
					}else{
						prog++;
						*temp = GT;
					}
					temp++;
					*temp = '\0';
					break;
		}
		if(*token) return(token_type = DELIMITER);
	}

	if(strchr("+-*^/%=;(),'", *prog)){/*delimitador*/
		*temp = *prog;
		prog++;/*avança para a próxima posição*/
		temp++;
		*temp = '\0';
		return (token_type = DELIMITER);
	}

	if(*prog=='"'){/*string entre aspas*/
		prog++;
		while(*prog!='"' && *prog!='\r') *temp++ = *prog++;
		if(*prog == '\r') sntx_err(SYNTAX);
		prog++; *temp = '\0';
		return(token_type = STRING);
	}
 
	if(isdigit(*prog)){/*número*/
		while(!isdelim(*prog)) *temp++ = *prog++;
		*temp = '\0';
		return(token_type = NUMBER);
	}
	
	if(isalpha(*prog)){/*variável ou comando*/
		while(!isdelim(*prog))	*temp++ = *prog++;
		token_type = TEMP;
	}
	
	*temp = '\0';
	
	/*verifica se uma string é um comando ou uma variável*/
	if(token_type == TEMP){
		tok = look_up(token);/*converte para representção interna*/
		
		if(tok) token_type = KEYWORD;/*pois só palavras chaves têm representção interna*/
		else token_type = IDENTIFIER;
	}
	
	/*Esboço do mecanismo de debuger*/
	return token_type;
}

/*Devolve um token para a entrada*/
void putback(void){
	char *t;
	t = token;
	for(; *t; t++) prog--;
}

/*procura pela representação interna de um token na tabela de token*/
int look_up(char *s){
	register int i;
	char *p;
	
	/*converte para minúscula*/
	p = s;
	while(*p){*p = tolower(*p); p++;}
	
	/*verifica se o token está na tabela*/
	for(i = 0; *table[i].command; i++)
		if(!strcmp(table[i].command, s))return table[i].tok;
	return 0; /*comando desconhecido*/
}

/*retorna índice de função da biblioteca interna ou -1 se não encontrada.*/
int internal_func(char *s){
	int i;
	
	for(i = 0; intern_func[i].f_name[0]; i++)
		if(!strcmp(intern_func[i].f_name, s)) return i;
	return -1;
}

/* Retorna verdadeiro se c é um delimitador. */
int isdelim(char c){
	if(strchr(" !;,+-<>'/*%^=(){}", c) || c==9 || c=='\r' || c==0)
		return 1;
	return 0;
}

/* Retorna 1 se c é espaço ou tabulação */
int iswhite(char c){
	if(c == ' ' || c == '\t') return 1;
	return 0;
}