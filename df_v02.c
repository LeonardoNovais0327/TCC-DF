/******************************************

Arquivo df.c
detector de falhas - algoritmo básico

simulador de eventos SMPL, simulando um sistema totalmente conectado com
o algoritmo de detector de falhas

A entrada consiste na quantidade de processos desejada

compilação:
	make df
execução:
	./df n

v02 - utiliza vetor inteiro para indicar correto(número par)/suspeito(número ímpar)
	a cada evento/troca de estado o vetor é incrementado na posição do processo do evento

******************************************/

#include <stdio.h>
#include <stdlib.h>
#include "smpl.h"
#include "df.h"

TipoProcesso* processo; 

/* cada processo conta seu tempo */
/* um evento no sistema é dado como a mudança de estado de um ou mais nó num determinado tempo */
/* diferente do evento do smpl, que apenas serve para agendar e processar a simulação */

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

void inicializa_processo(int i, int qtd_nos_total, int to_init) {
	for (int j=0; j<qtd_nos_total; j++) {
		processo[i].suspeitos[j] = 0; // inicializa todas posições com 0. Acredita que os processos inicializam corretamente
		processo[i].timeoutp[j] = to_init; // inicializa todas posições com o valor inicial de timeout
		processo[i].timeoutp_tempo[j] = 0; // inicializa vetor
		processo[i].heartbeatp_tempo[j] = 0; // inicializa vetor
	}// fim for
}// fim inicializa_processo

void prepara_processo(int i, int qtd_nos_total, int lat_rec_hb, int lat_env_hb) {
	printf("o processo %d enviou um heartbeat para os demais processos no tempo %5.1f\n", i, time_s());
	for (int j=0; j<qtd_nos_total; j++) {
		if (j != i) {
			// aloca evento onde o timeout do processo j calculado pelo processo i terá esgotado
			schedule(timeout_expirou, processo[i].timeoutp[j], i);
			
			// atualiza o tempo em que o timeout de j calculado pelo processo i acontece
			processo[i].timeoutp_tempo[j] = time_s() + processo[i].timeoutp[j];
			
			// processo i "envia" o heartbeat para o processo j
			// aloca evento onde o processo j "recebe" o heartbeat do processo i
			schedule(recebe_heartbeat, lat_rec_hb, j);
			
			// atualiza o tempo em que o processo j irá receber o heartbeat do processo i
			processo[j].heartbeatp_tempo[i] = time_s() + lat_rec_hb;
		}// fim if
	}// fim for
	
	// aloca evento onde o processo i "envia" o seu heartbeat para os demais
	schedule(envia_heartbeat, lat_env_hb, i);
}// fim prepara_processo

int main (int argc, char* argv[]) {
    static int	N,      /* number of nodes */
				token,  /* node identifier, natural number */ 
				event,	/* smpl event */
				r,
				i,
				j,
				numero_evento,	/* contador de eventos */
				N_falhos,	/* quantidade de nós falhos no momento */
				seleciona_evento,	/* identificador de evento. 0 faz algum nó falhar, 1 faz algum nó recuperar */
				processo_evento;	/* token do processo que é o atual evento a ser detectado no sistema */
	
	static double 	timeout_inicial,	/* valor inicial para timeout dos processos */
					timeout_incremento,	/* valor a ser incrementado no timeout em caso de um suspeito voltar a ser correto */
					latencia_ret_sus,	/* frequencia em que o detector de falhas é chamado (evento retornar_suspeitos) */
					latencia_env_hb,	/* frequencia em que o processo i irá enviar seu heartbeat */
					latencia_rec_hb,	/* latencia de recebimento do hearbeat. EX: Se for 2, processo i envia no tempo x e processo j recebe no tempo x+2 */
					latencia_novo_evento; /* latencia para geração de novo evento */
	
    static char fa_name[5];
	
	srandom((unsigned int) time(NULL));	// gerando seed com base no tempo

    if (argc != 2) {
      puts("Uso correto: df <num-processos>");
      exit(1);
    } // fim if

    N = atoi(argv[1]);	// recebe quantidade de processos
    smpl(0, "Simulação Detector de Falhas");
    reset();
    stream(1);
 
 
/*----- inicializacao -----*/


	N_falhos = numero_evento = processo_evento = 0;
	timeout_inicial = 6.0; /* unidade de tempo inicial em que cada processo aguarda um heartbeat antes do timeout */
	timeout_incremento = 4.0; /* incrementa em 4 no timeout de um processo que deixou de ser suspeito */
	latencia_ret_sus = 15.0; /* invoca a cada 15 unidades de tempo o detector de falhas com as suspeitas */
	latencia_env_hb = 4.0; /* envia a cada 4 unidades de tempo o heartbeat para outros processos */
	latencia_rec_hb = 1.0; /* leva 1 unidade de tempo para um processo receber o heartbeat */
	
	latencia_novo_evento = 10.0; /* a cada 10 unidades de tempo gera um novo evento */
	
    processo = (TipoProcesso*) malloc(sizeof(TipoProcesso)*N);

    for (i=0; i<N; i++) {
		memset (fa_name, '\0', 5);
		sprintf(fa_name, "%d", i);
		processo[i].id = facility(fa_name,1);
		//printf("fa_name = %s, processo[%d].id = %d\n", fa_name, i, processo[i].id);
		
		processo[i].suspeitos = (int*) malloc(sizeof(int)*N); // aloca vetor local de tamanho N. Indica quem é suspeitado pelo processo i. Ímpar é suspeito de falha, par não é suspeito.
		processo[i].timeoutp = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o tempo de esperar do processo i receber o heartbeat de p antes de seu timeout.
		processo[i].timeoutp_tempo = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o tempo em que o timeout de p vai acontecer, calculado pelo processo i.
		processo[i].heartbeatp_tempo = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o tempo em que o heartbeat de p será recebido pelo processo i.
		
		inicializa_processo(i, N, timeout_inicial);
    } /* end for */
        
		
/*----- vamos escalonar os eventos iniciais -----*/

	printf("INICIALIZANDO!!\n\n");
    for (i=0; i<N; i++) {
		prepara_processo(i, N, latencia_rec_hb, latencia_env_hb);
    }// fim for
	
	// cada processo imprime os seus suspeitos
	schedule(retornar_suspeitos, latencia_ret_sus, -1); // invoca o detector de falhas
	
	schedule(create_event, PRIMEIRO_EVENTO, -1);
	
    
/*----- agora vem o loop principal do simulador -----*/


	cause(&event, &token);	// busca próximo evento no smpl
    while (time_s() <= TEMPO_MAXIMO) {
		switch(event) {
			case envia_heartbeat: 
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				
				// processo token "envia" o heartbeat para os demais processos
				for(i=0; i<N; i++) {
					if(i != token) {
						// aloca evento onde o processo i "recebe" o heartbeat do processo token
						schedule(recebe_heartbeat, latencia_rec_hb, i);
						
						// atualiza o tempo em que o processo i irá receber o heartbeat do processo token
						processo[i].heartbeatp_tempo[token] = time_s() + latencia_rec_hb;
					}// fim if
				}// fim for
				
				printf("o processo %d enviou um heartbeat para os demais processos no tempo %5.1f\n", token, time_s());
				
				// proximo evento para enviar os heartbeats de token para os demais
				schedule(envia_heartbeat, latencia_env_hb, token);
				break;
			case recebe_heartbeat: 
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				
				// processo token "recebe" o heartbeat de um processo
				for(i=0; i<N; i++) {
					// identifica de quem é o heartbeat pela unidade de tempo em que está recebendo
					if(time_s() == processo[token].heartbeatp_tempo[i]) {
						//zera temporizador desse heartbeat para não ser contabilizado novamente
						processo[token].heartbeatp_tempo[i] = 0;
						break;
					}// fim if
				}// fim for
				
				// valida se houve erro
				if(i == N) 
					printf("ERRO!!!!!! - Processo %d não encontrou quem enviou o heartbeat no tempo %5.1f\n\n",token, time_s());
				
				// verifica se o processo i estava suspeito pelo processo token
				// valor ímpar indica processo suspeito
				if(processo[token].suspeitos[i] % 2 == 1) {
					// atualiza estado do processo para correto
					// valor par indica processo correto
					processo[token].suspeitos[i]++;
					
					// atualiza valor do timeout de i
					processo[token].timeoutp[i] += timeout_incremento;
				}// fim if
				
				printf("o processo %d recebeu um heartbeat do processo %d no tempo %5.1f\n", token, i, time_s());
				
				// atualiza temporizador do timeout para o processo i
				processo[token].timeoutp_tempo[i] = time_s() + processo[token].timeoutp[i];
				
				// proximo evento em caso de timeout de i
				schedule(timeout_expirou, processo[token].timeoutp[i], token);
				break;
			case timeout_expirou: 
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				
				// processo token verifica se "nesse timeout" houve um processo para suspeitar
				for(i=0; i<N; i++) {
					// identifica de quem é o timeout pela unidade de tempo em que está recebendo
					if(time_s() == processo[token].timeoutp_tempo[i]) {
						//zera temporizador desse timeout para não ser contabilizado novamente
						processo[token].timeoutp_tempo[i] = 0;
						break;
					}// fim if
				}// fim for
				
				// caso tenha encontrado um processo suspeito
				if(i < N) {
					// atualiza estado do processo para suspeito
					processo[token].suspeitos[i]++;
					
					printf("TIMEOUT! O processo %d suspeita do processo %d no tempo %5.1f\n", token, i, time_s());
				}// fim if
				
				break;
			case retornar_suspeitos: 
				printf("\nDETECTOR DE FALHA INVOCADO! Listagem ocorrendo no tempo %5.1f\n", time_s());
				// imprime lista de suspeitos de cada processo correto
				for(i=0; i<N; i++) {
					// processo falho não executa função!
					// status 0/false = processo correto; status 1/true = processo falho
					if(status(processo[i].id) == 0) {
						printf("\tLista de suspeitos do processo %d:", i);
						for(j=0; j<N; j++) {
							if(processo[i].suspeitos[j] % 2 == 1)
								printf(" %d", j);
						}//fim for
						puts(""); // imprime uma quebra de linha
					}//fim if
				}// fim for
				
				puts(""); // imprime uma quebra de linha
				
				// proximo evento para invocar o detector de falha
				schedule(retornar_suspeitos, latencia_ret_sus, -1);
				break;
			case create_event:
				// gera evento de um processo falhar ou restaurar
				if(N_falhos == 0)
					seleciona_evento = 0;
				else
					if(N_falhos == N)
						seleciona_evento = 1;
					else
						seleciona_evento = random() % 2;
				
				// incrementa numero do evento
				numero_evento++;
				
				switch(seleciona_evento){
					// faz algum processo falhar
					case 0:
						// para fazer um processo falhar, ele precisa estar correto
						processo_evento = procura_id_processo(0,N);
						
						// torna processo falho
						r = request(processo[processo_evento].id, processo_evento, 0);
						
						printf("\nEvento %d: o processo %d falhou no tempo %5.1f\n\n", numero_evento, processo_evento, time_s());
						N_falhos++;
						break;
					// faz algum processo falho recuperar
					case 1:
						// para fazer um processo recuperar, ele precisa estar falho
						processo_evento = procura_id_processo(1,N);
						
						// torna processo correto
						release(processo[processo_evento].id, processo_evento);
						
						printf("\nEvento %d: o processo %d recuperou no tempo %5.1f\n\n", numero_evento,processo_evento, time_s());
						
						// prepara o processo recém recuperado
						inicializa_processo(processo_evento, N, timeout_inicial);
						prepara_processo(processo_evento, N, latencia_rec_hb, latencia_env_hb);
						
						N_falhos--;
						break;
				}// fim switch
				
				schedule(create_event, latencia_novo_evento, -1); // agenda próximo evento
		} /* end switch */
	  
		cause(&event, &token); // call next event at smpl
    } /* end while */
	
	// tem que ter executado pelo menos 1 evento
	if(numero_evento > 0)
		printf("\n\n\nQuantidade de eventos executados: %d\n", numero_evento);
	
	// libera memória
	for (i=0; i<N; i++) {
		free(processo[i].suspeitos);
		free(processo[i].timeoutp);
		free(processo[i].timeoutp_tempo);
		free(processo[i].heartbeatp_tempo);
	}// fim for
	free(processo);
	
} /* end df.c */

