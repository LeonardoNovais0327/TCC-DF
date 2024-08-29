/* Disciplina Sistemas Distribuídos 
   Prof. Elias P. Duarte Jr.
   O primeiro programa de simulação: tempo.c
   Cada processo simplesmente conta o tempo
   Esta atualização: 29/11/2022
*/

#include <stdio.h>
#include <stdlib.h>
#include "smpl.h"

/* cada processo conta seu tempo */

/*---- aqui definimos os eventos ----*/
#define test   1
#define fault  2
#define recovery 3

/*---- declaramos agora o TipoProcesso ----*/
typedef struct {
   int id;       /* identificador de facility SMPL */
   /* variáveis locais do processo são declaradas aqui */
   int *state;   /* vetor state dos processos. -1 unknown, 0 correto ou 1 falho */
} TipoProcesso;

TipoProcesso *processo; 

int main (int argc, char *argv[]) {
    static int N,      /* number of nodes is parameter */
               token,  /* node identifier, natural number */ 
               event,
               r,
               i,
			   j,
			   proxProcesso;

    static char fa_name[5];

    if (argc != 2) {
      puts("Uso correto: tempo <num-processos>");
      exit(1);
    }

    N = atoi(argv[1]);
    smpl(0, "Um Exemplo de Simulação");
    reset();
    stream(1);
 
/*----- inicializacao -----*/

    processo = (TipoProcesso *) malloc(sizeof(TipoProcesso)*N);

    for (i=0; i<N; i++) {
       memset (fa_name, '\0', 5);
       sprintf(fa_name, "%d", i);
       processo[i].id = facility(fa_name,1);
       //printf("fa_name = %s, processo[%d].id = %d\n", fa_name, i, processo[i].id);
	   
	   processo[i].state = (int *) malloc(sizeof(int)*N); // aloca vetor state[N] local
	   for (j=0; j<N; j++) {
		   processo[i].state[j] = -1; // inicializa todas posições com -1
	   }// fim for2
	   processo[i].state[i] = 0; // inicializa próprio processo como correto
    } /* end for */
        
/*----- vamos escalonar os eventos iniciais -----*/

    for (i=0; i<N; i++) {
       schedule(test, 30.0, i);
     } 
    schedule(fault, 31.0, 1);
    schedule(recovery, 61.0, 1);
	
    schedule(fault, 42.0, 0);
    schedule(fault, 53.0, 3);
    schedule(recovery, 56.0, 0);
    schedule(recovery, 96.0, 3);
	
    schedule(fault, 101.0, 0);
    schedule(fault, 115.0, 1);
    schedule(fault, 127.0, 2);
    schedule(fault, 139.0, 4);
    
/*----- agora vem o loop principal do simulador -----*/

    while (time() < 150.0) {
      cause(&event, &token);
      switch(event) {
       case test: 
         if (status(processo[token].id) != 0) break; // processo falho não testa!
		 // status 0/false = processo correto; status 1/true = processo falho
		 
		 proxProcesso = (token + 1) % N; //token do próximo processo no anel
		 while(proxProcesso != token) {
			 if (!status(processo[proxProcesso].id)) { // se processo correto
				printf("o processo %d testou o processo %d correto no tempo %5.1f\n", token, proxProcesso, time());
				processo[token].state[proxProcesso] = 0; // atualiza estado do processo testado pra correto
				break;
			 } else { // processo falho
				 processo[token].state[proxProcesso] = 1; // atualiza estado do processo testado pra falho
			 }// fim if else
			proxProcesso = (proxProcesso + 1) % N; // token do processo seguinte
		 }// fim while
		 
		 // caso tenha verificado todos os demais processos e nenhum esteja correto
		 if (proxProcesso == token)
			 printf("o processo %d nao encontrou nenhum processo correto no tempo %5.1f\n", token, time());
		 else { 
		 // se encontrar algum processo correto, o processo atual atualiza seu vetor..
		 //..state dos processos restantes não testados através do vetor state do processo..
		 //..correto testado.
			 j = proxProcesso; // salva indice do processo correto testado
			 proxProcesso = (proxProcesso + 1) % N; //token do próximo processo no anel
			 while(proxProcesso != token) {
				 // atualiza o restante do vetor state do processo atual
				 processo[token].state[proxProcesso] = processo[j].state[proxProcesso];
				 proxProcesso = (proxProcesso + 1) % N; // token do processo seguinte
			 }// fim while			 
		 }// fim if else
		 
		 // imprime vetor state[N] do processo[token]
		 printf("\tvetor state[%d] do processo %d nesse tempo: %d", N, token,processo[token].state[0]);
		 for (i=1; i<N; i++) {
			 printf(", %d", processo[token].state[i]); // printa estado do processo i
		 }// fim for
		 printf("\n");
		 
		 /*
		 if (status(processo[proxProcesso].id)) {
			 printf("o processo %d testou o processo %d falho no tempo %5.1f\n", token, proxProcesso, time());
		 } else {
			 printf("o processo %d testou o processo %d correto no tempo %5.1f\n", token, proxProcesso, time());
		 }// fim if else
		 */
	 
         //printf("o processo %d vai testar no tempo %5.1f\n", token, time());
		 
         schedule(test, 10.0, token);
		 //schedule(test, 30.0, token);
         break;
       case fault:
         r = request(processo[token].id, token, 0);
         printf("o processo %d falhou no tempo %5.1f\n", token, time());
         break;
       case recovery:
         release(processo[token].id, token);
         schedule(test, 1.0, token);
         printf("o processo %d recuperou no tempo %5.1f\n", token, time());
         break;
      } /* end switch */
    } /* end while */
} /* end tempo.c */

