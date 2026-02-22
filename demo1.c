/* Programa de demonstração do wachinga
	Este programa demonstra todos os recursos de C
	que reconhecidos pelo wachinga*/
	
int i, j; /* Variáveis globais*/
char ch;

main(){
	int i, j; /* Variáveis locais*/
	
	puts("Programa de Demostração wachinga.");
	print_alpha();
	if(1){puts("Não teve reflexos estranhos.");}
	
	do{
		puts("Digite um número (0 para sair): ");
		i = getnum();
		if(i < 0){
			puts("números têm que ser posirivos, tente de novo");
		}
		else{
			for (j = 0; j<i; j=j+1){
				print(j);
				print("somado é");
				print(sum(j));
				puts("");
			}	
		}
	}while(i!=0);
}

/*Soma os valores entre 0 e num*/
sum(int num){
	int running_sum;
	
	while(num){
		running_sum = running_sum + num;
		num = num-1;
	}
	
	return running_sum;
}

/*Imprime o alfabeto.*/
print_alpha(){
	for(ch = 'A'; ch<='Z'; ch = ch+1){
		putch(ch);
	}
	puts("");
}
