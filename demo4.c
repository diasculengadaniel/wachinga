/*Programa #4*/
/*Este programa demonstra funções recursivas*/

main(){
	print(factr(7));
}

/*Retorna o fatorial de i*/
factr(int i){
	if(i<2){
		return 1;
	}
	else{
		return i * factr(i-1);
	}
}