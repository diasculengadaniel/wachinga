/*Programa #6*/
/*Os comandos do laço.*/
main(){
	int a;
	char ch;
	
	/*O while*/
	puts("Digite um nº: ");
	a = getnum();
	
	while(a){
		print(a);
		print(a*a);
		puts("");
		a = a - 1;
	}
	
	/* O do-while*/
	puts("digite caracteres, 's' para sair");
	do{
		ch = getche();
	}while(ch!='s');
	
	/*O for*/
	for(a = 0; a<10; a= a+1){
		print(a);
	}
}