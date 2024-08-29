/******************************************

Arquivo vcube.c

simulador de eventos SMPL, simulando um sistema totalmente conectado com
o algoritmo de detector de falhas vCube
A entrada consiste na dimensão desejada para a rede. A rede terá 2^s nós.

compilação:
	make vcube
execução:
	./vcube s

******************************************/

#include <stdio.h>
#include <stdlib.h>
#include "smpl.h"
#include "node_set.h"
#include "vcube.h"

TipoProcesso* processo; 

/* cada processo conta seu tempo */
/* um evento no sistema é dado como a mudança de estado de um ou mais nó num determinado tempo */
/* diferente do evento do smpl, que apenas serve para agendar e processar a simulação */

// métrica de detecção de evento
void met_detec_even_simulacao(bool* evento_status, int qtd_nos_falhos, int qtd_nos_total) {
	// caso não tenha finalizado a métrica e detectado o evento, salva valores
	if(!mde_flag && verifica_status_evento(evento_status,qtd_nos_falhos,qtd_nos_total)) {
		mde_flag = 1; // finaliza métrica
		mde_fim = time_s(); // pega o tempo em que finalizou a métrica		
	}// fim if
}// fim met_detec_even_simulacao

// mde = métrica de detecção de evento
void mde_imprime_simulacao(int numero_evento, int qtd_nos_falhos, int qtd_nos_total) {
	// verifica se flag está ativa, se houve algum evento gerado e se há pelo menos 1 processo correto
	if(mde_flag && numero_evento>0 && qtd_nos_falhos<qtd_nos_total) {
		mde_qtd++; // incrementa quantidade de detecção de eventos
		double aux;
		aux = mde_fim - mde_inicio;
		mde_total += aux;
		printf("\n%5.1f -- \tLevou-se %5.1f uni. de tempo para detectar o evento %d.\n", time_s(), aux, numero_evento);
	}// fim if
	mde_flag = 0; // inicializa flag
}// fim mde_imprime_simulacao

bool verifica_status_evento(bool* evento_status, int qtd_nos_falhos, int qtd_nos_total) {
	bool evento_finalizado = 0;
	
	int status_ok = 0, i;
	for(i=0; i<qtd_nos_total; i++) {
		if(evento_status[i])
			status_ok++;		
	}// fim for
	
	if(status_ok == (qtd_nos_total - qtd_nos_falhos))
		evento_finalizado = 1;
	
	return evento_finalizado;	
}// fim verifica_status_evento

int procura_id_processo(bool status_desejado, int qtd_nos_total) {
	int i, id_processo = random() % qtd_nos_total; // seleciona um processo aleatório
	
	// caso não seja o desejado, procura sequencialmente o próximo processo
	if (status(processo[id_processo].id) != status_desejado) {
		i = (id_processo+1) % qtd_nos_total;
		while (i != id_processo) {
			if (status(processo[i].id) == status_desejado) {
				id_processo = i; // salva processo com status desejado
			} else {
				i = (i+1) % qtd_nos_total;
			}//fim if else
		}// fim while
	}// fim if
	
	return id_processo;	
}// fim procura_id_processo

int testa_processo(int i, int j, int qtd_nos_total, int evento, bool* evento_status) {
	int k;
	
	// verifica e atualiza se encontrou o evento do sistema
	if(!evento_status[i] && j == evento)
		evento_status[i] = 1;
	
	// caso o status do testado ainda seja indefinido, atualiza para 0 para não afetar o timestamp
	if(processo[i].state[j] == -1)
		processo[i].state[j]++;
	
	if (!status(processo[j].id)) { // se processo j correto
		// atualiza estado da lista de i caso j não seja correto
		if(processo[i].state[j] % 2 == 1)
			processo[i].state[j]++;		
		
		// obtém e atualiza informações do sistema através do processo correto j
		for(k=0; k<qtd_nos_total; k++) {
			if(processo[j].state[k] > processo[i].state[k]) {
				processo[i].state[k] = processo[j].state[k];
				
				// verifica e atualiza se encontrou o evento do sistema
				if(!evento_status[i] && k == evento)
					evento_status[i] = 1;
			}// fim if
		}// fim for
		
		printf("o processo %d testou o processo %d correto no tempo %5.1f\n", i, j, time_s());
	} else { // se processo j falho
		// atualiza estado da lista de i caso j não seja falho
		if(processo[i].state[j] % 2 == 0)
			processo[i].state[j]++;
		
		printf("o processo %d testou o processo %d falho no tempo %5.1f\n", i, j, time_s());
	} //fim if else
}// fim testa_processo

int main (int argc, char* argv[]) {
    static int 	S,		/* tamanho máxima da dimensão dos clusters - um parâmetro */
				N,      /* number of nodes */
				token,  /* node identifier, natural number */ 
				event,	/* smpl event */
				r,
				i,
				j,
				k,
				qtd_teste,
				qtd_latencia,
				qtd_total_teste,
				qtd_total_latencia,
				qtd_total_eventos,
				numero_evento,	/* contador de eventos */
				N_falhos,	/* quantidade de nós falhos no momento */
				seleciona_evento,	/* identificador de evento. 0 faz algum nó falhar, 1 faz algum nó recuperar */
				processo_evento;	/* token do processo que é o atual evento a ser detectado no sistema */

    static char fa_name[5];
	
	static node_set* node_token, *node_j;
	
	/* vetor de status de detecção de evento para os nós. Caso seja 0/falso, o nó da posição ainda não detectou o evento. Caso seja 1/verdadeiro, o nó da posição detectou o evento */
	static bool* N_evento_status;
	
	srandom((unsigned int) time(NULL));	// gerando seed com base no tempo
	
	/*
	time_t t;
	time(&t);
	srand((unsigned int) t);
	srandom((unsigned int) t);
	printf("Teste rand: %d ",rand() % 100);
	printf("Teste random: %ld ",random() % 100);
	exit(1);
	*/
	
	/*
	bool x = true;
	bool y = false;
	if(x==0) printf("oi\n");
	if(y==1) printf("xau\n");
	exit(1);
	*/

    if (argc != 2) {
      puts("Uso correto: vcube <tamanho-dimensao>");
      exit(1);
    } // fim if
	/* Teste se funciona o cis.c - sim!
	else {
      node_set* nodes = cis(0, atoi(argv[1]));
	  for (i=0; i < nodes->size; i++)
		   printf("%i ", nodes->nodes[i]);
	  puts("");
	  set_free(nodes);
	  exit(1);
	}
	*/

    S = atoi(argv[1]);	// recebe tamanho da dimensão
	N = POW_2(S);	// calcula quantidade de nós
    smpl(0, "Simulação vCube");
    reset();
    stream(1);
 
/*----- inicializacao -----*/

	N_falhos = qtd_teste = qtd_latencia = qtd_total_teste = qtd_total_latencia = numero_evento = processo_evento = 0;
	qtd_total_eventos = 0;
	
	//métricas
	mde_total = 0.0;
	mde_qtd = 0;
	
    processo = (TipoProcesso*) malloc(sizeof(TipoProcesso)*N);
	N_evento_status = (bool*) malloc(sizeof(bool)*N);

    for (i=0; i<N; i++) {
       memset (fa_name, '\0', 5);
       sprintf(fa_name, "%d", i);
       processo[i].id = facility(fa_name,1);
       //printf("fa_name = %s, processo[%d].id = %d\n", fa_name, i, processo[i].id);
	   
	   processo[i].state = (int*) malloc(sizeof(int)*N); // aloca vetor state[N] local
	   for (j=0; j<N; j++) {
		   processo[i].state[j] = -1; // inicializa todas posições com -1
	   }// fim for2
	   processo[i].state[i] = 0; // inicializa próprio processo como correto
	   
	   N_evento_status[i] = 1; // inicializa todos com 1 para indicar que não há evento ativo
    } /* end for */
        
/*----- vamos escalonar os eventos iniciais -----*/

    for (i=0; i<N; i++) {
       schedule(test, latencia_teste, i);
    }// fim for
	schedule(create_event, PRIMEIRO_EVENTO, -1);
    
/*----- agora vem o loop principal do simulador -----*/

	cause(&event, &token);	// busca próximo evento no smpl
    while (time_s() <= TEMPO_MAXIMO) {
		switch(event) {
			case test: 
				if (status(processo[token].id) != 0) break; // processo falho não testa!
				// status 0/false = processo correto; status 1/true = processo falho
				
				// se verdadeiro, há evento ativo. Incrementa latência
				if(!verifica_status_evento(N_evento_status,N_falhos,N))
					qtd_latencia++;
				
				// testa o cluster de cada dimensão
				for(i=1; i<=S; i++) {
					// recupera a lista de nós a serem testados no cluster
					node_token = cis(token,i); 
					
					for(j=0; j<node_token->size; j++) {
						// recupera a lista de nós a serem testados no cluster do nó j
						node_j = cis(node_token->nodes[j],i);
						
						// verifica se o processo token é o primeiro processo correto da lista de j
						// o processo token só testa o processo j caso seja verdadeiro a premissa acima
						for(k=0; k<node_j->size; k++) { 						
							if(node_j->nodes[k] == token) {
								// se verdadeiro, há evento ativo. Incrementa testes
								if(!verifica_status_evento(N_evento_status,N_falhos,N))
									qtd_teste++;
								
								// testa processo j
								testa_processo(token,node_token->nodes[j],N,processo_evento,N_evento_status);
								break;
							}// fim if
							
							// caso não seja o processo token, verifica se este processo está correto
							// caso não esteja, verifica o próximo nó da lista de j
							if(FAULTY_FREE(processo[token].state[node_j->nodes[k]]))
								break;								
						}// fim for
						
						set_free(node_j);
					}// fim for
					
					set_free(node_token);
				}// fim for
				
				
				// imprime vetor state[N] do processo[token]
				printf("\tvetor state[%d] do processo %d nesse tempo: %d", N, token,processo[token].state[0]);
				for (i=1; i<N; i++) {
					printf(", %d", processo[token].state[i]); // printa estado do processo i
				}// fim for
				printf("\n");
				
				schedule(test, latencia_teste, token);
				
				// verifica métrica de detecção de evento
				met_detec_even_simulacao(N_evento_status,N_falhos,N);
				break;
			case create_event:
				// se verdadeiro, gera evento. Se não, aguarda evento atual terminar
				if(verifica_status_evento(N_evento_status,N_falhos,N)) {
					
					// imprime métrica de detecção de evento
					mde_imprime_simulacao(numero_evento,N_falhos,N);
					
					if(N_falhos == 0)
						seleciona_evento = 0;
					else
						if(N_falhos == N)
							seleciona_evento = 1;
						else
							seleciona_evento = random() % 2;
					
					// gera relatório do evento terminado
					if(qtd_teste > 0) {
						// calcula valor real da latencia
						qtd_latencia = (int) ceil((double) qtd_latencia/(N-N_falhos));
						
						printf("\nResultado evento %d!! \n\t quantidade de testes executados: %d \n\t latencia: %d\n\n", numero_evento, qtd_teste, qtd_latencia);
						
						qtd_total_latencia += qtd_latencia;
						qtd_total_teste += qtd_teste;
						qtd_total_eventos++;
						
						qtd_teste = qtd_latencia = 0;
					}// fim if
					
					// inicializa vetor de status do evento
					for(i=0; i<N; i++)
						N_evento_status[i] = 0;
					
					// incrementa numero do evento
					numero_evento++;
					
					mde_inicio = time_s();	// salva tempo em que o evento começou
					
					switch(seleciona_evento){
						// faz algum processo falhar
						case 0:
							// para fazer um processo falhar, ele precisa estar correto
							processo_evento = procura_id_processo(0,N);
							
							// torna processo falho
							r = request(processo[processo_evento].id, processo_evento, 0);
							
							printf("\nEvento %d: o processo %d falhou no tempo %5.1f\n", numero_evento, processo_evento, time_s());
							N_falhos++;
							break;
						// faz algum processo falho recuperar
						case 1:
							// para fazer um processo recuperar, ele precisa estar falho
							processo_evento = procura_id_processo(1,N);
							
							// torna processo correto
							release(processo[processo_evento].id, processo_evento);
							
							// agenda o processo para testes
							schedule(test, latencia_recuperacao, processo_evento);
							
							/* dúvida se contabilizo esse teste 
							   uma vez que todo processo correto precisa detectar o evento
							   o mesmo vai ser contabilizado. Pois apesar do mesmo estar correto, ele precisa se atualizar quanto ao estado, ou seja, o receber o diagnóstico
							   do sistema de outro processo correto
							   pensando por outro lado, o mesmo não tem que ser contabilizado.
							   Na situação de todos os processos terem falhado e esse processo é 
							   recuperado, ele não terá um diagnóstico do sistema de outro processo, 
							   uma vez que todos estão falhos. Assim, o evento nunca terminaria.*/
							// como o processo em questão é o evento, o mesmo não precisa se detectar
							N_evento_status[processo_evento] = 1;
							
							printf("\nEvento %d: o processo %d recuperou no tempo %5.1f\n", numero_evento,processo_evento, time_s());
							N_falhos--;
							break;
					}// fim switch					
				} else {
					printf("\nAguardando evento atual terminar para gerar outro...tempo %5.1f\n", time_s());
				} // fim if else
				
				schedule(create_event, latencia_novo_evento, -1); // agenda próxima tentativa de evento
		} /* end switch */
	  
		cause(&event, &token); // call next event at smpl
    } /* end while */
	
	// imprime métrica de detecção de evento, caso tenha terminado o evento antes de terminar a simulação
	mde_imprime_simulacao(numero_evento,N_falhos,N);
	
	// tem que ter finalizado pelo menos 1 evento. numero_evento-1 > 0
	if(qtd_total_eventos > 0) {
		printf("\n\n\nPara os %d eventos resolvidos houve: \n\t testes totais executados nos eventos: %d \n\t media de testes executados por evento: %.3f \n\t latencia total nos eventos: %d\n \t latencia media por evento: %.3f\n", qtd_total_eventos, qtd_total_teste, (double) qtd_total_teste/qtd_total_eventos, qtd_total_latencia, (double) qtd_total_latencia/qtd_total_eventos);
		
		printf("\n\nNesta simulacao, em %5.1f unidades de tempo:\n", TEMPO_MAXIMO);
		printf("\tQuantidade de eventos tratados: %5.1f\n", mde_qtd);
		printf("\tMédia de unidades de tempo para se detectar um evento: %5.1f udt/e\n", (mde_total/mde_qtd));
	}// fim if
	
	// libera memória
	for (i=0; i<N; i++)
		free(processo[i].state);
	free(processo);
	free(N_evento_status);
	
} /* end vcube.c */

