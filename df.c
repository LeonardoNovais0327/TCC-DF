 /******************************************informado

Arquivo df.c
detector de falhas com grafo - algoritmo inicial

simulador de eventos SMPL, simulando um sistema com
o algoritmo de detector de falhas com grafo

A princípio este algoritmo não gera um grafo. Ele precisa ser informado antes.
O grafo informado possui 5 processos.
Caso deseja mais processos ou um grafo diferente, 
	informe um grafo novo com suas arestas e pesos no procedimento inicializa_grafo(),
	e atualize a quantidade de processos na variável N no início do procedimento main().

compilação:
	make df
execução:
	./df
	
v04 - utiliza vetor booleano para indicar correto(0)/suspeito(1)
	+acrescenta grafo no simulador
	+decisões simplistas para funcionamento mínimo de um grafo
	+controle de mais de um heartbeat na fila
	+eleição de líder
	+métricas de detecção de evento, eleição de líder e conectividade do grafo

******************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "smpl.h"
#include "df.h"

/* cada processo conta seu tempo */
/* um evento no sistema é dado como a mudança de estado de um ou mais nó num determinado tempo */
/* diferente do evento do smpl, que apenas serve para agendar e processar a simulação */

void imprime_info_simulacao(int qtd_nos_total) {
	printf("!Parâmetros da simulação!\n");
	printf("\tPossui %d processos.\n", qtd_nos_total);
	printf("\tO grafo é informado previamente.\n");
	printf("\tUm evento indica a mudança de estado de algum processo. Falho->Correto ou Correto->Falho.\n");
	printf("\tUm evento novo só é gerado quando o evento anterior foi finalizado.\n");
	printf("\tAlém disso, espera-se os cálculos das métricas em andamento finalizarem para ser gerado um novo evento.\n");
	printf("\tUm evento é tido como finalizado quando todos processos corretos o detectam.\n");
	printf("\tO valor de timeout inicial é de %5.1f uni. de tempo.\n", timeout_inicial);
	printf("\tO valor de acrescimo no timeout é de %5.1f uni. de tempo.\n", timeout_incremento);
	printf("\tO detector de falha é invocado a cada %5.1f uni. de tempo.\n", latencia_ret_sus);
	printf("\tOs processos enviam heartbeats a cada %5.1f uni. de tempo.\n", latencia_env_hb);
	printf("\tPara receber os heartbeats, os processos possuem uma latência a mais de %5.1f uni. de tempo.\n", latencia_rec_hb);
	printf("\tUm evento novo é gerado a cada %5.1f uni. de tempo.\n", latencia_novo_evento);
	printf("\tA seleção de líder possui uma latencia adicional de %5.1f uni. de tempo.\n", latencia_add_sel_lid);
	printf("\tA seleção de líder ocorre a cada x uni. de tempo, onde x = (maior timeout calculado por ele) + (latência adicional).\n");
	printf("\tA conversão de uni. de distância para uni. de tempo é %5.1f. Onde tempo = distância * conversão.\n", mult_dt);
	printf("\n\tO valor no inicio de cada linha é um relógio que indica o tempo em que a ação acontece.\n");
	printf("\tO tempo maximo da simulacao é de %5.1f uni. de tempo.\n", TEMPO_MAXIMO);
	printf("\tO primeiro evento acontece em %5.1f uni. de tempo.\n", PRIMEIRO_EVENTO);
	printf("\n==========================================================================================================================\n\n");
}// fim imprime_info_simulacao

// métrica de detecção de evento
void met_detec_even_simulacao(int p_evento, int stat_evento, int qtd_nos_falhos, int qtd_nos_total) {
	// caso não tenha finalizado a métrica e detectado o evento, salva valores
	if(!mde_flag && verifica_status_evento(p_evento,stat_evento,qtd_nos_falhos,qtd_nos_total)) {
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

// métrica de consenso de líder
void met_cons_lid_simulacao(int qtd_nos_total) {
	int i,j,lider; 
	i = 1;
	// procura primeiro processo correto
	while(i<qtd_nos_total && status(processo[i].id))
		i++;
	
	// realiza processo apenas se tiver pelo menos 1 processo correto
	if(i<qtd_nos_total) {
		lider = processo[i].lider; // inicializa líder com o valor de líder definido por um processo correto
		
		// flag ativa. Aguardando consenso do líder entre os processos corretos
		if(mcl_flag) {
			// procura entra os processos corretos se não há consenso na decisão do líder
			for(j=0; j<qtd_nos_total; j++) {
				if(!status(processo[j].id) && processo[j].lider!=lider) {
					j = qtd_nos_total; // sair do loop
				}//fim if
			}// fim for	
			
			// indica que percorreu todos os processos e o consenso de líder foi alcançado
			if(j==qtd_nos_total) {
				double aux;
				mcl_fim = time_s(); // salva tempo final
				aux = mcl_fim - mcl_inicio; // tempo que levou para alcançar o consenso
				mcl_total += aux; // soma no total
				mcl_qtd++; // acrescenta 1 na quantidade de métricas de conseso de líder finalizadas
				printf("\n%5.1f -- \tLevou-se %5.1f uni. de tempo para os processos corretos alcançarem um consenso na eleição de líder. MÉTRICA FIM.\n\n", time_s(), aux);
				mcl_flag = 0; // desliga flag
			}// fim if
			
		}// flag inativa. Verifica se inicia cálculo da métrica, vendo se os processos corretos estão em consenso com o líder
		else {
			// procura entra os processos corretos se não há consenso na decisão do líder
			for(j=0; j<qtd_nos_total; j++) {
				if(!status(processo[j].id) && processo[j].lider!=lider) {
					mcl_flag = 1; // liga flag
					printf("\n%5.1f -- \tFalta de consenso na eleição de líder encontrada entre os processos corretos. MÉTRICA INÍCIO.\n\n", time_s());
					mcl_inicio = time_s(); // salva tempo inicial
					j = qtd_nos_total; // sair do loop
				}//fim if
			}// fim for			
		}// fim if else
	} else {
		mcl_flag = 0; // reseta flag
	} // fim if else
}// fim met_cons_lid_simulacao

// métrica de grafo conexo
void met_graf_conex_simulacao(int qtd_nos_total) {
	int i,j,proc_ok,proc_conec; 
	i = proc_ok = proc_conec = 0;
	reseta_cor_grafo(qtd_nos_total);
	// procura primeiro processo correto
	while(i<qtd_nos_total && status(processo[i].id))
		i++;
	
	// realiza processo apenas se tiver pelo menos 1 processo correto
	if(i<qtd_nos_total) {
		// realiza a busca em profundidade começando pelo vértice i
		dsfVisit(i,qtd_nos_total);
		
		// conta quantos processos estão corretos e quantos processos possui no componente encontrado
		for(j=0; j<qtd_nos_total; j++) {
			// contagem de processos corretos
			if(!status(processo[j].id))
				proc_ok++;
			// contagem de processos no componente
			if(grafo->cor_vertice[j]>0)
				proc_conec++;
		}// fim for	
		
		// flag ativa. Aguardando os processos corretos se tornarem conectados
		if(mgc_flag) {
			printf("oi ai");
			// a quantidade de processos conectados entre si é igual a quantidade de processos corretos
			if(proc_conec==proc_ok) {
				double aux;
				mgc_fim = time_s(); // salva tempo final
				aux = mgc_fim - mgc_inicio; // tempo que levou para alcançar a conectividade
				mgc_total += aux; // soma no total
				mgc_qtd++; // acrescenta 1 na quantidade de métricas de grafo se tornar conexo finalizadas
				printf("\n%5.1f -- \tLevou-se %5.1f uni. de tempo para os processos corretos tornarem o grafo conexo entre si. MÉTRICA FIM.\n\n", time_s(), aux);
				mgc_flag = 0; // desliga flag
			}// fim if
			
		}// flag inativa. Verifica se inicia cálculo da métrica, vendo se os processos corretos não estão conectados
		else {
			// a quantidade de processos conectados entre si é menor que a quantidade de processos corretos, ou seja, grafo desconexo
			if(proc_conec<proc_ok) {
				mgc_flag = 1; // liga flag
				printf("\n%5.1f -- \tGrafo encontrado desconexo entre os processos corretos. MÉTRICA INÍCIO.\n\n", time_s());
				mgc_inicio = time_s(); // salva tempo inicial
			}// fim if
		}// fim if else
	} else {
		mgc_flag = 0; // reseta flag
	} // fim if else
}// fim met_graf_conex_simulacao

bool verifica_status_evento(int p_evento, int stat_evento, int qtd_nos_falhos, int qtd_nos_total) {
	bool evento_finalizado = 0;
	
	// caso seja o primeiro evento, retorna verdadeiro para gerá-lo
	if(stat_evento < 0)
		return 1;
	
	int status_ok = 0, i;
	for(i=0; i<qtd_nos_total; i++) {
		// verifica se os processos corretos identificaram o evento ocorrido
		if(!status(processo[i].id) && processo[i].suspeitos[p_evento] == stat_evento)
			status_ok++;		
	}// fim for
	
	// no mímino status_ok é igual a quantidade de processos corretos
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

void inicializa_processo(int i, int qtd_nos_total) {
	for (int j=0; j<qtd_nos_total; j++) {
		processo[i].suspeitos[j] = 0; // inicializa todas posições com 0. Acredita que os processos inicializam corretamente
		processo[i].timeoutp[j] = timeout_inicial; // inicializa todas posições com o valor inicial de timeout
		processo[i].candidatos_enc[j] = 1; // inicializa vetor. Encarnação inicial é 1
		processo[i].timeoutp_tempo[j] = 0; // inicializa vetor
		processo[i].heartbeatp_tempo[j] = NULL; // inicializa vetor
	}// fim for
	
	processo[i].lider = 1; // inicializa como o processo 1 sendo o lider
	processo[i].encarnacao++; // atualiza valor da encarnação (começa com 1)
	processo[i].candidatos_enc[i] = processo[i].encarnacao;	// atualiza encarnação do próprio processo i
}// fim inicializa_processo

void prepara_processo(int i, int qtd_nos_total) {	
	// processo i "envia" o heartbeat para os demais processos
	// aloca evento onde os processos "recebem" o heartbeat do processo i
	// atualiza o tempo em que os processos irão receber o heartbeat do processo i
	envia_hb_processo(i,qtd_nos_total);
	
	printf("%5.1f -- \to processo %d enviou um heartbeat para os demais processos.\n", time_s(), i);
	
	// atualiza e aloca timeouts do ponto de vista do processo i
	for (int j=0; j<qtd_nos_total; j++) {
		if (j != i) {
			// aloca evento onde o timeout do processo j calculado pelo processo i terá esgotado
			schedule(timeout_expirou, processo[i].timeoutp[j], i);
			printf("%5.1f -- \t\to processo %d iniciou a contagem do timeout do processo %d de %5.1f uni. de tempo\n", time_s(), i, j, processo[i].timeoutp[j]);
			
			// atualiza o tempo em que o timeout de j calculado pelo processo i acontece
			processo[i].timeoutp_tempo[j] = time_s() + processo[i].timeoutp[j];
		}// fim if
	}// fim for
	
	// aloca evento onde o processo i "envia" o seu heartbeat para os demais
	schedule(envia_heartbeat, latencia_env_hb, i);
	
	// aloca evento para seleção de líder do processo token
	schedule(seleciona_lider, lat_sel_lid_processo(i,qtd_nos_total), i);
}// fim prepara_processo

// realiza o envio de hb a partir de uma busca em largura do grafo, partindo do processo raiz
void envia_hb_processo(int raiz, int qtd_nos_total) {
	
	reseta_cor_grafo(qtd_nos_total);
	
	// vetor auxiliar para guardar latência do hb da raiz ser recebido por p
	double* lat_p = (double*) malloc(sizeof(double)*qtd_nos_total);
	
	// auxiliar para utilizar de fila
	TipoFila* fila = (TipoFila*) malloc(sizeof(TipoFila));
	criar_fila(fila,qtd_nos_total);
	
	// primeiro calcula e escalona o recebimento do hb do processo raiz para os seus vizinhos
	grafo->cor_vertice[raiz] = 1; // seta para cinza
	for (int j=0; j<qtd_nos_total; j++) {
		printf("\nA");
		// inicializa vetor
		lat_p[j] = 0;
		
		/* caso tenha uma aresta entre os vértices e o vértice j não tenha sido visitado (Branco),
			atualiza cor de j para visitado e escalona seu recebimento do hb*/
		if (grafo->adjacencias[raiz][j] && grafo->cor_vertice[j] == 0) {
			printf("\nB");
			grafo->cor_vertice[j] = 1; // atualiza cor de j
			adicionar_fila(fila,qtd_nos_total,j);
			printf("\nC");
			
			// calcula latencia para o hb ser recebido por j, considerando distância
			lat_p[j] = latencia_rec_hb + (processo[raiz].distanciap[j]*mult_dt);
			printf("\nD");
			
			// processo raiz "envia" o heartbeat para o processo j
			// aloca evento onde o processo j "recebe" o heartbeat do processo raiz
			schedule(recebe_heartbeat, lat_p[j], j);
			printf("\nE");
			
			// atualiza o tempo em que o processo j irá receber o heartbeat do processo raiz
			adicionar_hbt(processo[j].heartbeatp_tempo,raiz,(time_s() + lat_p[j]));
			printf("\nF");
		}// fim if
	}// fim for
	
	int i; // auxiliar para o primeiro da fila
	while(fila->qtd_na_fila>0) {
		i = retirar_fila(fila,qtd_nos_total);
		
		for (int j=0; j<qtd_nos_total; j++) {			
			/* caso tenha uma aresta entre os vértices e o vértice j não tenha sido visitado (Branco),
				atualiza cor de j para visitado e escalona seu recebimento do hb*/
			if (grafo->adjacencias[i][j] && grafo->cor_vertice[j] == 0) {
				grafo->cor_vertice[j] = 1; // atualiza cor de j
				adicionar_fila(fila,qtd_nos_total,j);
				
				// calcula latencia para o hb ser recebido por j, considerando distância e o multihop
				lat_p[j] = latencia_rec_hb + (processo[i].distanciap[j]*mult_dt) + lat_p[i];
				
				// processo raiz "envia" o heartbeat para o processo j
				// aloca evento onde o processo j "recebe" o heartbeat do processo raiz
				schedule(recebe_heartbeat, lat_p[j], j);
				
				// atualiza o tempo em que o processo j irá receber o heartbeat do processo raiz
				adicionar_hbt(processo[j].heartbeatp_tempo,raiz,(time_s() + lat_p[j]));
			}// fim if
		}// fim for
	}// fim while
	
	//limpa memória
	free(fila->fila);
	free(fila);
	free(lat_p);
}// fim envia_hb_processo

// resgata maior timeout calculado por i e devolve como latencia para a próxima seleção de líder do processo i
/* para realizar as validações de líder, é ideal que o processo i tenha recebido o hb dos demais processos.
	Para isso, é definido como intervalo até a próxima seleção de líder o timeout do processo mais lento, ou seja, o maior timeout calculado por i*/
double lat_sel_lid_processo(int i, int qtd_nos_total) {
	double lat_sel_lider = 0.0;	
	
	for (int j=0; j<qtd_nos_total; j++) {
		if(processo[i].timeoutp[j] > lat_sel_lider)
			lat_sel_lider = processo[i].timeoutp[j];
	}// fim for
	
	printf("%5.1f -- \t\tProcesso %d - latencia da proxima selecao de lider: %.1f + %.1f uni. de tempo\n", time_s(), i, lat_sel_lider, latencia_add_sel_lid);
	return (lat_sel_lider+latencia_add_sel_lid);
}// fim lat_sel_lid_processo

void criar_fila(TipoFila* f, int qtd) {
	f->fila = (int*) malloc(sizeof(int)*qtd);
	f->inicio_fila = 0;
	f->fim_fila = 0;
	f->qtd_na_fila = 0;	
}// fim criar_fila

int retirar_fila(TipoFila* f, int qtd) {
	int indice = -1;
	if(f->qtd_na_fila>0) {
		indice = f->fila[f->inicio_fila]; // retira o primeiro da fila
		f->inicio_fila = (f->inicio_fila+1) % qtd; // atualiza próximo da fila
		f->qtd_na_fila--; // atualiza quantidade da fila
	}else {
		printf("\n\n\t\tERRO FILA - RETIRAR\n\n");
	}// fim if else
	return indice;
}// fim retirar_fila

void adicionar_fila(TipoFila* f, int qtd, int novo) {
	if(f->qtd_na_fila<qtd) {
		f->fila[f->fim_fila] = novo; // adiciona no final da fila
		f->fim_fila = (f->fim_fila+1) % qtd; // atualiza última posição da fila
		f->qtd_na_fila++; // atualiza quantidade da fila
	} else {
		printf("\n\n\t\tERRO FILA - ADICIONAR\n\n");
	}//fim if else
}// fim adicionar_fila

int verificar_hbt(TipoHBTempo** i_hbt, int qtd_nos_total, double t_atual) {
	int i, processo;
	
	processo = -1; // inicializa como processo -1, não encontrando quem enviou o hb
	for(i=0; i<qtd_nos_total; i++) {
		// verifica qual processo enviou o hb para este processo através do tempo atual
		if(i_hbt[i] != NULL && i_hbt[i]->hbp_tempo == t_atual) {
				processo = i; // processo i enviou o hb para este processo
				retirar_hbt(i_hbt,i); // retira hbt da fila de controle
				break;
		}// fim if
	}// fim for
	
	return processo;
}// fim verificar_hbt

void retirar_hbt(TipoHBTempo** i_hbt, int i) {
	TipoHBTempo* aux_hbt;	// ponteiro auxiliar
	aux_hbt = i_hbt[i]->prox_hb;	// salva posição do próximo da fila
	free(i_hbt[i]);				// libera/retira da fila o primeiro hb escalonado
	i_hbt[i] = aux_hbt;			// atualiza ponteiro da fila para o próximo
}// fim retirar_hbt

void adicionar_hbt(TipoHBTempo** i_hbt, int i, double tempo) {	
	printf("\nE2");
	TipoHBTempo* aux_hbt;
	printf("\nE2 TIPO HB TEMPO");
	double aux_tempo;
	printf("\nE2 AUX TEMPO");
	if(i_hbt[i]==NULL) {
		printf("\nE31");
		aux_hbt = (TipoHBTempo*) malloc(sizeof(TipoHBTempo)); // cria novo hb na fila de controle
		aux_hbt->prox_hb = NULL;	// inicializa campo
		aux_hbt->hbp_tempo = tempo;	// atribui tempo do novo hb
		i_hbt[i] = aux_hbt; // salva na fila o novo hb
	} else {
		printf("\nE32");
		aux_hbt = i_hbt[i];
		
		// os eventos mais cedos devem acontecer primeiro
		// verifica se evento acontece antes do já escalonado
		if(tempo < aux_hbt->hbp_tempo) {
			aux_tempo = aux_hbt->hbp_tempo;
			aux_hbt->hbp_tempo = tempo;
			tempo = aux_tempo;
		}//fim if
		
		while(aux_hbt->prox_hb!=NULL) {
			aux_hbt=aux_hbt->prox_hb;
			
			// verifica se evento acontece antes do já escalonado
			if(tempo < aux_hbt->hbp_tempo) {
				aux_tempo = aux_hbt->hbp_tempo;
				aux_hbt->hbp_tempo = tempo;
				tempo = aux_tempo;
			}//fim if
		}// fim while
		
		aux_hbt->prox_hb = (TipoHBTempo*) malloc(sizeof(TipoHBTempo)); // cria novo hb na fila de controle
		aux_hbt->prox_hb->prox_hb = NULL;	// inicializa campo
		aux_hbt->prox_hb->hbp_tempo = tempo;	// atribui tempo do novo hb
	}// fim if else
}// fim adicionar_hbt

void esvaziar_hbt(TipoHBTempo** i_hbt, int qtd_nos_total) {
	TipoHBTempo* aux_hbt;
	for(int i=0; i<qtd_nos_total; i++) {
		while(i_hbt[i]!=NULL) {
			aux_hbt = i_hbt[i]->prox_hb;
			free(i_hbt[i]);
			i_hbt[i] = aux_hbt;
		}// fim while
	}// fim for
}// fim esvaziar_hbt

void inicializa_grafo(int qtd_nos_total) 
{
	grafo->adjacencias = (bool**) malloc(sizeof(bool*)*qtd_nos_total);	// matriz de adjacências dos vértices
	grafo->cor_vertice = (int*) malloc(sizeof(int)*qtd_nos_total);	// vetor para utilizar na verificação do grafo se é conexo
	
	/*
	Processo 0 será a ERB. 
	Esse processo não participará da eleição do líder e não terá falha.
	Mas a sua conexão é diretamente com o líder.
	Quando houver uma falha no líder e uma nova eleição acontecer,
	o novo lider deverá ser conectado ao processo 0.		
	*/

	for (int i=0; i<qtd_nos_total; i++) {
		grafo->cor_vertice[i] = 0;	// inicializa a cor dos vértices com branco
		
		// criando linhas da matriz
		grafo->adjacencias[i] = (bool*) malloc(sizeof(bool)*qtd_nos_total);
		for (int j=0; j<qtd_nos_total; j++) {
			grafo->adjacencias[i][j] = 0;	// inicializando matriz de adjacências
		}// fim for
	}// fim for
	
	// atribui o raio de alcance dos processos no grafo
	for (int i=0; i<qtd_nos_total; i++) {
		processo[i].alcance = 25;
	}// fim for
	
	/**********************************************************************/
	/* GRAFOS MONTADOS - DESCOMENTE O GRAFO INFORMADO QUE DESEJA UTILIZAR */
	/**********************************************************************/
	
	// Grafo (5p) 0-1-2-3-4
	// atribui arestas do grafo

	//set_adjacencia_grafo_5p();
	
	// Grafo (5p) estrela com processo 0 central 1-0-2 e 3-0-4
	// atribui arestas do grafo

	//set_adjacencia_grafo_estrela();
	// set_adjacencia_grafo_d1();
	set_adjacencia_grafo_3d();
	printf("foi");
	set_coord_plano_cartesiano_3d();
	// Grafo com 20 processos
	//set_adjacencia_grafo_20p();
	//set_adjacencia_grafo_petersen();
	//set_coord_plano_cartesiano_petersen();
	//set_coord_plano_cartesiano_5p();	
	//set_coord_plano_cartesiano_20p();
	set_distancia_processos( qtd_nos_total );

	

}// fim inicializa_grafo

void set_adjacencia_grafo_petersen()
{
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][5] = grafo->adjacencias[5][0] = 1;
	
	grafo->adjacencias[1][2] = grafo->adjacencias[2][1] = 1;
	grafo->adjacencias[1][3] = grafo->adjacencias[3][1] = 1;
	grafo->adjacencias[1][4] = grafo->adjacencias[4][1] = 1;
	grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	
	grafo->adjacencias[2][3] = grafo->adjacencias[3][2] = 1;
	grafo->adjacencias[2][4] = grafo->adjacencias[4][2] = 1;
	grafo->adjacencias[2][7] = grafo->adjacencias[7][2] = 1;

	grafo->adjacencias[3][4] = grafo->adjacencias[4][3] = 1;
	grafo->adjacencias[3][8] = grafo->adjacencias[8][3] = 1;

	grafo->adjacencias[4][9] = grafo->adjacencias[9][4] = 1;

	grafo->adjacencias[5][6] = grafo->adjacencias[6][5] = 1;
	grafo->adjacencias[5][9] = grafo->adjacencias[9][5] = 1;

	grafo->adjacencias[7][6] = grafo->adjacencias[6][7] = 1;

	grafo->adjacencias[7][8] = grafo->adjacencias[8][7] = 1;
	grafo->adjacencias[8][9] = grafo->adjacencias[9][8] = 1;
}



/* void set_adjacencia_grafo_20p()
{
	//1
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][5] = grafo->adjacencias[5][0] = 1;
	//2
	//grafo->adjacencias[1][2] = grafo->adjacencias[2][1] = 1;
	grafo->adjacencias[1][4] = grafo->adjacencias[4][1] = 1;
	grafo->adjacencias[1][5] = grafo->adjacencias[5][1] = 1;
	//grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	//3
	grafo->adjacencias[2][3] = grafo->adjacencias[3][2] = 1;
	grafo->adjacencias[2][5] = grafo->adjacencias[5][2] = 1;
	grafo->adjacencias[2][6] = grafo->adjacencias[6][2] = 1;
	grafo->adjacencias[2][7] = grafo->adjacencias[7][2] = 1;
	//4
	grafo->adjacencias[3][6] = grafo->adjacencias[6][3] = 1;
	grafo->adjacencias[3][7] = grafo->adjacencias[7][3] = 1;
	//5
	grafo->adjacencias[4][5] = grafo->adjacencias[5][4] = 1;
	grafo->adjacencias[4][8] = grafo->adjacencias[8][4] = 1;
	grafo->adjacencias[4][9] = grafo->adjacencias[9][4] = 1;
	//6
	grafo->adjacencias[5][6] = grafo->adjacencias[6][5] = 1;
	grafo->adjacencias[5][8] = grafo->adjacencias[8][5] = 1;
	grafo->adjacencias[5][9] = grafo->adjacencias[9][5] = 1;
	//grafo->adjacencias[5][10] = grafo->adjacencias[10][5] = 1;
	//7
	grafo->adjacencias[6][7] = grafo->adjacencias[7][6] = 1;
	grafo->adjacencias[6][9] = grafo->adjacencias[9][6] = 1;
	//grafo->adjacencias[6][10] = grafo->adjacencias[10][6] = 1;
	/* grafo->adjacencias[6][11] = grafo->adjacencias[11][6] = 1; */
	//8
	//grafo->adjacencias[7][10] = grafo->adjacencias[10][7] = 1;
	/* grafo->adjacencias[7][11] = grafo->adjacencias[11][7] = 1; */
	//9
	//grafo->adjacencias[8][9] = grafo->adjacencias[9][8] = 1;
	/* grafo->adjacencias[8][12] = grafo->adjacencias[12][8] = 1;
	grafo->adjacencias[8][13] = grafo->adjacencias[13][8] = 1; */
	//10
	//grafo->adjacencias[9][10] = grafo->adjacencias[10][9] = 1;
	/* grafo->adjacencias[9][12] = grafo->adjacencias[12][9] = 1;
	grafo->adjacencias[9][13] = grafo->adjacencias[13][9] = 1;
	grafo->adjacencias[9][14] = grafo->adjacencias[14][9] = 1; */
	/* //11
	grafo->adjacencias[10][11] = grafo->adjacencias[11][10] = 1;
	grafo->adjacencias[10][13] = grafo->adjacencias[13][10] = 1;
	grafo->adjacencias[10][14] = grafo->adjacencias[14][10] = 1;
	grafo->adjacencias[10][15] = grafo->adjacencias[15][10] = 1;
	//12
	grafo->adjacencias[11][14] = grafo->adjacencias[14][11] = 1;
	grafo->adjacencias[11][15] = grafo->adjacencias[15][11] = 1;
	//13
	grafo->adjacencias[12][13] = grafo->adjacencias[13][12] = 1;
	grafo->adjacencias[12][16] = grafo->adjacencias[16][12] = 1;
	grafo->adjacencias[12][17] = grafo->adjacencias[17][2] = 1;
	//14
	grafo->adjacencias[13][14] = grafo->adjacencias[14][13] = 1;
	grafo->adjacencias[13][16] = grafo->adjacencias[16][13] = 1;
	grafo->adjacencias[13][17] = grafo->adjacencias[17][13] = 1;
	grafo->adjacencias[13][18] = grafo->adjacencias[18][13] = 1;
	//15
	grafo->adjacencias[14][15] = grafo->adjacencias[15][14] = 1;
	grafo->adjacencias[14][17] = grafo->adjacencias[17][14] = 1;
	grafo->adjacencias[14][18] = grafo->adjacencias[18][14] = 1;
	grafo->adjacencias[14][19] = grafo->adjacencias[19][14] = 1;
	//16
	grafo->adjacencias[15][18] = grafo->adjacencias[18][15] = 1;
	grafo->adjacencias[15][19] = grafo->adjacencias[19][15] = 1;
	//17
	grafo->adjacencias[16][17] = grafo->adjacencias[17][16] = 1;
	//18
	grafo->adjacencias[17][18] = grafo->adjacencias[18][17] = 1;
	//19 e 20
	grafo->adjacencias[18][19] = grafo->adjacencias[19][18] = 1; 
	
} */

void set_adjacencia_grafo_5p()
{
	// Grafo (5p) 0-1-2-3-4
	// atribui arestas do grafo
	grafo->adjacencias[4][1] = grafo->adjacencias[1][4] = 1;
	grafo->adjacencias[1][2] = grafo->adjacencias[2][1] = 1;
	grafo->adjacencias[2][3] = grafo->adjacencias[3][2] = 1;
	grafo->adjacencias[3][4] = grafo->adjacencias[4][3] = 1;
}

void set_adjacencia_grafo_estrela()
{// Grafo (5p) estrela com processo 0 central 1-0-2 e 3-0-4
	// atribui arestas do grafo
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;

}

//void set_adjacencia_lider_erb( int proc_lider, int qtd_nos_total )
//{
	//atribiu a conexão entre o lider selecionado e a ERB.
//	grafo->adjacencias[0][proc_lider] = grafo->adjacencias[proc_lider][0] = 1;

//	set_distancia_lider_erb( proc_lider, qtd_nos_total);
//}

void set_adjacencia_grafo_b(){
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][17] = grafo->adjacencias[17][0] = 1;
	grafo->adjacencias[0][18] = grafo->adjacencias[18][0] = 1;
	grafo->adjacencias[0][19] = grafo->adjacencias[19][0] = 1;

	grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	grafo->adjacencias[1][7] = grafo->adjacencias[7][1] = 1;
	grafo->adjacencias[1][5] = grafo->adjacencias[5][1] = 1;

	grafo->adjacencias[2][14] = grafo->adjacencias[14][2] = 1;
	grafo->adjacencias[2][15] = grafo->adjacencias[15][2] = 1;
	grafo->adjacencias[2][16] = grafo->adjacencias[16][2] = 1;

	grafo->adjacencias[3][8] = grafo->adjacencias[8][3] = 1;
	grafo->adjacencias[3][9] = grafo->adjacencias[9][3] = 1;
	grafo->adjacencias[3][10] = grafo->adjacencias[10][3] = 1;

	grafo->adjacencias[4][11] = grafo->adjacencias[11][4] = 1;
	grafo->adjacencias[4][12] = grafo->adjacencias[12][4] = 1;
	grafo->adjacencias[4][13] = grafo->adjacencias[13][4] = 1;
	
}

void set_adjacencia_grafo_c(){
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][17] = grafo->adjacencias[17][0] = 1;
	grafo->adjacencias[0][18] = grafo->adjacencias[18][0] = 1;
	grafo->adjacencias[0][19] = grafo->adjacencias[19][0] = 1;
	grafo->adjacencias[0][20] = grafo->adjacencias[20][0] = 1;

	grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	grafo->adjacencias[1][7] = grafo->adjacencias[7][1] = 1;
	grafo->adjacencias[1][5] = grafo->adjacencias[5][1] = 1;

	grafo->adjacencias[2][14] = grafo->adjacencias[14][2] = 1;
	grafo->adjacencias[2][15] = grafo->adjacencias[15][2] = 1;
	grafo->adjacencias[2][16] = grafo->adjacencias[16][2] = 1;

	grafo->adjacencias[3][8] = grafo->adjacencias[8][3] = 1;
	grafo->adjacencias[3][9] = grafo->adjacencias[9][3] = 1;
	grafo->adjacencias[3][10] = grafo->adjacencias[10][3] = 1;

	grafo->adjacencias[4][11] = grafo->adjacencias[11][4] = 1;
	grafo->adjacencias[4][12] = grafo->adjacencias[12][4] = 1;
	grafo->adjacencias[4][13] = grafo->adjacencias[13][4] = 1;
	
	grafo->adjacencias[5][30] = grafo->adjacencias[30][5] = 1;
	grafo->adjacencias[5][31] = grafo->adjacencias[31][5] = 1;
	grafo->adjacencias[5][32] = grafo->adjacencias[32][5] = 1;

	grafo->adjacencias[6][33] = grafo->adjacencias[33][6] = 1;

	grafo->adjacencias[7][29] = grafo->adjacencias[29][7] = 1;
	
	grafo->adjacencias[8][27] = grafo->adjacencias[27][8] = 1;

	grafo->adjacencias[9][47] = grafo->adjacencias[47][9] = 1;

	grafo->adjacencias[10][25] = grafo->adjacencias[25][10] = 1;
	grafo->adjacencias[10][26] = grafo->adjacencias[26][10] = 1;
	grafo->adjacencias[10][48] = grafo->adjacencias[48][10] = 1;

	grafo->adjacencias[45][11] = grafo->adjacencias[11][45] = 1;

	grafo->adjacencias[12][42] = grafo->adjacencias[42][12] = 1;
	grafo->adjacencias[12][43] = grafo->adjacencias[43][12] = 1;
	grafo->adjacencias[12][44] = grafo->adjacencias[44][12] = 1;

	grafo->adjacencias[41][13] = grafo->adjacencias[13][41] = 1;

	grafo->adjacencias[35][14] = grafo->adjacencias[14][35] = 1;

	grafo->adjacencias[15][36] = grafo->adjacencias[36][15] = 1;
	grafo->adjacencias[15][37] = grafo->adjacencias[37][15] = 1;
	grafo->adjacencias[15][38] = grafo->adjacencias[38][15] = 1;

	grafo->adjacencias[16][39] = grafo->adjacencias[39][16] = 1;

	grafo->adjacencias[17][24] = grafo->adjacencias[24][17] = 1;	
	
	grafo->adjacencias[18][22] = grafo->adjacencias[22][18] = 1;

	grafo->adjacencias[19][23] = grafo->adjacencias[23][19] = 1;

	grafo->adjacencias[20][21] = grafo->adjacencias[21][20] = 1;

	grafo->adjacencias[21][40] = grafo->adjacencias[40][21] = 1;

	grafo->adjacencias[23][28] = grafo->adjacencias[28][23] = 1;

	grafo->adjacencias[22][34] = grafo->adjacencias[34][22] = 1;

	grafo->adjacencias[24][46] = grafo->adjacencias[46][24] = 1;
}

void set_adjacencia_grafo_d(){
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][17] = grafo->adjacencias[17][0] = 1;
	grafo->adjacencias[0][18] = grafo->adjacencias[18][0] = 1;
	grafo->adjacencias[0][19] = grafo->adjacencias[19][0] = 1;
	grafo->adjacencias[0][20] = grafo->adjacencias[20][0] = 1;

	grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	grafo->adjacencias[1][7] = grafo->adjacencias[7][1] = 1;
	grafo->adjacencias[1][5] = grafo->adjacencias[5][1] = 1;

	grafo->adjacencias[2][14] = grafo->adjacencias[14][2] = 1;
	grafo->adjacencias[2][15] = grafo->adjacencias[15][2] = 1;
	grafo->adjacencias[2][16] = grafo->adjacencias[16][2] = 1;

	grafo->adjacencias[3][8] = grafo->adjacencias[8][3] = 1;
	grafo->adjacencias[3][9] = grafo->adjacencias[9][3] = 1;
	grafo->adjacencias[3][10] = grafo->adjacencias[10][3] = 1;

	grafo->adjacencias[4][11] = grafo->adjacencias[11][4] = 1;
	grafo->adjacencias[4][12] = grafo->adjacencias[12][4] = 1;
	grafo->adjacencias[4][13] = grafo->adjacencias[13][4] = 1;
	
	grafo->adjacencias[5][30] = grafo->adjacencias[30][5] = 1;
	grafo->adjacencias[5][31] = grafo->adjacencias[31][5] = 1;
	grafo->adjacencias[5][32] = grafo->adjacencias[32][5] = 1;

	grafo->adjacencias[6][33] = grafo->adjacencias[33][6] = 1;

	grafo->adjacencias[7][29] = grafo->adjacencias[29][7] = 1;
	
	grafo->adjacencias[8][27] = grafo->adjacencias[27][8] = 1;

	grafo->adjacencias[9][47] = grafo->adjacencias[47][9] = 1;

	grafo->adjacencias[10][25] = grafo->adjacencias[25][10] = 1;
	grafo->adjacencias[10][26] = grafo->adjacencias[26][10] = 1;
	grafo->adjacencias[10][48] = grafo->adjacencias[48][10] = 1;

	grafo->adjacencias[45][11] = grafo->adjacencias[11][45] = 1;

	grafo->adjacencias[12][42] = grafo->adjacencias[42][12] = 1;
	grafo->adjacencias[12][43] = grafo->adjacencias[43][12] = 1;
	grafo->adjacencias[12][44] = grafo->adjacencias[44][12] = 1;

	grafo->adjacencias[41][13] = grafo->adjacencias[13][41] = 1;

	grafo->adjacencias[35][14] = grafo->adjacencias[14][35] = 1;

	grafo->adjacencias[15][36] = grafo->adjacencias[36][15] = 1;
	grafo->adjacencias[15][37] = grafo->adjacencias[37][15] = 1;
	grafo->adjacencias[15][38] = grafo->adjacencias[38][15] = 1;

	grafo->adjacencias[16][39] = grafo->adjacencias[39][16] = 1;

	grafo->adjacencias[17][24] = grafo->adjacencias[24][17] = 1;	
	
	grafo->adjacencias[18][22] = grafo->adjacencias[22][18] = 1;

	grafo->adjacencias[19][23] = grafo->adjacencias[23][19] = 1;

	grafo->adjacencias[20][21] = grafo->adjacencias[21][20] = 1;

	grafo->adjacencias[21][40] = grafo->adjacencias[40][21] = 1;

	grafo->adjacencias[23][28] = grafo->adjacencias[28][23] = 1;

	grafo->adjacencias[22][34] = grafo->adjacencias[34][22] = 1;

	grafo->adjacencias[24][46] = grafo->adjacencias[46][24] = 1;

	// Esq Inf
	grafo->adjacencias[26][49] = grafo->adjacencias[49][26] = 1;
	grafo->adjacencias[26][50] = grafo->adjacencias[50][26] = 1;
	grafo->adjacencias[26][67] = grafo->adjacencias[67][26] = 1;
	// Dir Sup
	grafo->adjacencias[37][65] = grafo->adjacencias[65][37] = 1;
	grafo->adjacencias[37][66] = grafo->adjacencias[66][37] = 1;
	grafo->adjacencias[37][80] = grafo->adjacencias[80][37] = 1;
	// Esq Sup
	grafo->adjacencias[43][57] = grafo->adjacencias[57][43] = 1;
	grafo->adjacencias[43][56] = grafo->adjacencias[56][43] = 1;
	grafo->adjacencias[43][74] = grafo->adjacencias[74][43] = 1;

	grafo->adjacencias[31][58] = grafo->adjacencias[58][31] = 1;
	grafo->adjacencias[31][59] = grafo->adjacencias[59][31] = 1;
	grafo->adjacencias[31][73] = grafo->adjacencias[73][31] = 1;

	grafo->adjacencias[30][72] = grafo->adjacencias[72][30] = 1;
	grafo->adjacencias[29][71] = grafo->adjacencias[71][29] = 1;
	grafo->adjacencias[28][70] = grafo->adjacencias[70][28] = 1;
	grafo->adjacencias[27][69] = grafo->adjacencias[69][27] = 1;
	grafo->adjacencias[25][68] = grafo->adjacencias[68][25] = 1;

	grafo->adjacencias[32][60] = grafo->adjacencias[60][32] = 1;
	grafo->adjacencias[33][61] = grafo->adjacencias[61][33] = 1;
	grafo->adjacencias[34][62] = grafo->adjacencias[62][34] = 1;
	grafo->adjacencias[35][63] = grafo->adjacencias[63][35] = 1;
	grafo->adjacencias[36][64] = grafo->adjacencias[64][36] = 1;

	grafo->adjacencias[38][79] = grafo->adjacencias[79][38] = 1;
	grafo->adjacencias[39][78] = grafo->adjacencias[78][39] = 1;
	grafo->adjacencias[40][77] = grafo->adjacencias[77][40] = 1;
	grafo->adjacencias[41][76] = grafo->adjacencias[76][41] = 1;
	grafo->adjacencias[42][74] = grafo->adjacencias[74][42] = 1;

	grafo->adjacencias[44][55] = grafo->adjacencias[55][44] = 1;
	grafo->adjacencias[45][54] = grafo->adjacencias[54][45] = 1;
	grafo->adjacencias[46][53] = grafo->adjacencias[53][46] = 1;
	grafo->adjacencias[47][52] = grafo->adjacencias[52][47] = 1;
	grafo->adjacencias[48][51] = grafo->adjacencias[51][48] = 1;






}

void set_adjacencia_grafo_d1(){
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;
	grafo->adjacencias[0][3] = grafo->adjacencias[3][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][17] = grafo->adjacencias[17][0] = 1;
	grafo->adjacencias[0][18] = grafo->adjacencias[18][0] = 1;
	grafo->adjacencias[0][19] = grafo->adjacencias[19][0] = 1;
	grafo->adjacencias[0][20] = grafo->adjacencias[20][0] = 1;

	grafo->adjacencias[1][6] = grafo->adjacencias[6][1] = 1;
	grafo->adjacencias[1][7] = grafo->adjacencias[7][1] = 1;
	grafo->adjacencias[1][5] = grafo->adjacencias[5][1] = 1;

	grafo->adjacencias[2][14] = grafo->adjacencias[14][2] = 1;
	grafo->adjacencias[2][15] = grafo->adjacencias[15][2] = 1;
	grafo->adjacencias[2][16] = grafo->adjacencias[16][2] = 1;

	grafo->adjacencias[3][8] = grafo->adjacencias[8][3] = 1;
	grafo->adjacencias[3][9] = grafo->adjacencias[9][3] = 1;
	grafo->adjacencias[3][10] = grafo->adjacencias[10][3] = 1;

	grafo->adjacencias[4][11] = grafo->adjacencias[11][4] = 1;
	grafo->adjacencias[4][12] = grafo->adjacencias[12][4] = 1;
	grafo->adjacencias[4][13] = grafo->adjacencias[13][4] = 1;
	
	grafo->adjacencias[5][30] = grafo->adjacencias[30][5] = 1;
	grafo->adjacencias[5][31] = grafo->adjacencias[31][5] = 1;
	grafo->adjacencias[5][32] = grafo->adjacencias[32][5] = 1;

	grafo->adjacencias[6][33] = grafo->adjacencias[33][6] = 1;

	grafo->adjacencias[7][29] = grafo->adjacencias[29][7] = 1;
	
	grafo->adjacencias[8][27] = grafo->adjacencias[27][8] = 1;

	grafo->adjacencias[9][47] = grafo->adjacencias[47][9] = 1;

	grafo->adjacencias[10][25] = grafo->adjacencias[25][10] = 1;
	grafo->adjacencias[10][26] = grafo->adjacencias[26][10] = 1;
	grafo->adjacencias[10][48] = grafo->adjacencias[48][10] = 1;

	grafo->adjacencias[45][11] = grafo->adjacencias[11][45] = 1;

	grafo->adjacencias[12][42] = grafo->adjacencias[42][12] = 1;
	grafo->adjacencias[12][43] = grafo->adjacencias[43][12] = 1;
	grafo->adjacencias[12][44] = grafo->adjacencias[44][12] = 1;

	grafo->adjacencias[41][13] = grafo->adjacencias[13][41] = 1;

	grafo->adjacencias[35][14] = grafo->adjacencias[14][35] = 1;

	grafo->adjacencias[15][36] = grafo->adjacencias[36][15] = 1;
	grafo->adjacencias[15][37] = grafo->adjacencias[37][15] = 1;
	grafo->adjacencias[15][38] = grafo->adjacencias[38][15] = 1;

	grafo->adjacencias[16][39] = grafo->adjacencias[39][16] = 1;

	grafo->adjacencias[17][24] = grafo->adjacencias[24][17] = 1;	
	
	grafo->adjacencias[18][22] = grafo->adjacencias[22][18] = 1;

	grafo->adjacencias[19][23] = grafo->adjacencias[23][19] = 1;

	grafo->adjacencias[20][21] = grafo->adjacencias[21][20] = 1;

	grafo->adjacencias[21][40] = grafo->adjacencias[40][21] = 1;

	grafo->adjacencias[23][28] = grafo->adjacencias[28][23] = 1;

	grafo->adjacencias[22][34] = grafo->adjacencias[34][22] = 1;

	grafo->adjacencias[24][46] = grafo->adjacencias[46][24] = 1;

	// Esq Inf
	grafo->adjacencias[26][49] = grafo->adjacencias[49][26] = 1;
	grafo->adjacencias[26][50] = grafo->adjacencias[50][26] = 1;

	// Dir Sup

	// Esq Sup
	grafo->adjacencias[43][57] = grafo->adjacencias[57][43] = 1;
	grafo->adjacencias[43][56] = grafo->adjacencias[56][43] = 1;


	grafo->adjacencias[31][58] = grafo->adjacencias[58][31] = 1;





	grafo->adjacencias[44][55] = grafo->adjacencias[55][44] = 1;
	grafo->adjacencias[45][54] = grafo->adjacencias[54][45] = 1;
	grafo->adjacencias[46][53] = grafo->adjacencias[53][46] = 1;
	grafo->adjacencias[47][52] = grafo->adjacencias[52][47] = 1;
	grafo->adjacencias[48][51] = grafo->adjacencias[51][48] = 1;

}

void set_adjacencia_grafo_3d(){
	grafo->adjacencias[0][1] = grafo->adjacencias[1][0] = 1;
	grafo->adjacencias[0][4] = grafo->adjacencias[4][0] = 1;
	grafo->adjacencias[0][2] = grafo->adjacencias[2][0] = 1;

	grafo->adjacencias[7][5] = grafo->adjacencias[5][7] = 1;
	grafo->adjacencias[7][3] = grafo->adjacencias[3][7] = 1;
	grafo->adjacencias[7][6] = grafo->adjacencias[6][7] = 1;

	grafo->adjacencias[2][3] = grafo->adjacencias[3][2] = 1;
	grafo->adjacencias[2][6] = grafo->adjacencias[6][2] = 1;

	grafo->adjacencias[3][1] = grafo->adjacencias[1][3] = 1;

	grafo->adjacencias[4][5] = grafo->adjacencias[5][4] = 1;
	grafo->adjacencias[4][6] = grafo->adjacencias[6][4] = 1;

	grafo->adjacencias[5][1] = grafo->adjacencias[1][5] = 1;
	
}

void set_coord_plano_cartesiano_5p()
{
	//Atribuir a coordenada baseado no Grafo desenhado.
	//O plano cartesiano possui o par ordenado de 0 a 100 no eixo das abscissa e da ordenadas

	//Processo 0 --> ERB
    
	//processo[0].coord_x = 50;
	//processo[0].coord_y = 10;	
	processo[0].coord_x = 50;
	processo[0].coord_y = 50;
	processo[1].coord_x = 25;
	processo[1].coord_y = 75;
	processo[2].coord_x = 75;
	processo[2].coord_y = 75;
	processo[3].coord_x = 25;
	processo[3].coord_y = 25;
	processo[4].coord_x = 75;
	processo[4].coord_y = 25;
}

void set_coord_plano_cartesiano_c(){
	processo[0].coord_x = 50;
	processo[0].coord_y = 50;
	processo[1].coord_x = 40;
	processo[1].coord_y = 60;
	processo[2].coord_x = 60;
	processo[2].coord_y = 60;
	processo[3].coord_x = 40;
	processo[3].coord_y = 40;
	processo[4].coord_x = 60;
	processo[4].coord_y = 40;
	processo[5].coord_x = 30;
	processo[5].coord_y = 70;
	processo[6].coord_x = 40;
	processo[6].coord_y = 70;
	processo[7].coord_x = 30;
	processo[7].coord_y = 60;
	processo[8].coord_x = 30;
	processo[8].coord_y = 40;
	processo[9].coord_x = 40;
	processo[9].coord_y = 30;
	processo[10].coord_x = 30;
	processo[10].coord_y = 30;
	processo[11].coord_x = 60;
	processo[11].coord_y = 30;
	processo[12].coord_x = 70;
	processo[12].coord_y = 30;
	processo[13].coord_x = 70;
	processo[13].coord_y = 40;
	processo[14].coord_x = 60;
	processo[14].coord_y = 70;
	processo[15].coord_x = 70;
	processo[15].coord_y = 70;
	processo[16].coord_x = 70;
	processo[16].coord_y = 60;
	processo[17].coord_x = 50;
	processo[17].coord_y = 40;
	processo[18].coord_x = 50;
	processo[18].coord_y = 60;
	processo[19].coord_x = 40;
	processo[19].coord_y = 50;
	processo[20].coord_x = 60;
	processo[20].coord_y = 50;
	processo[21].coord_x = 70;
	processo[21].coord_y = 50;
	processo[22].coord_x = 50;
	processo[22].coord_y = 70;
	processo[23].coord_x = 30;
	processo[23].coord_y = 50;
	processo[24].coord_x = 50;
	processo[24].coord_y = 30;
	processo[25].coord_x = 20;
	processo[25].coord_y = 30;
	processo[26].coord_x = 20;
	processo[26].coord_y = 20;
	processo[27].coord_x = 20;
	processo[27].coord_y = 40;
	processo[28].coord_x = 30;
	processo[28].coord_y = 50;
	processo[29].coord_x = 20;
	processo[29].coord_y = 60;
	processo[30].coord_x = 20;
	processo[30].coord_y = 70;
	processo[31].coord_x = 20;
	processo[31].coord_y = 80;
	processo[32].coord_x = 30;
	processo[32].coord_y = 80;
	processo[33].coord_x = 40;
	processo[33].coord_y = 80;
	processo[34].coord_x = 50;
	processo[34].coord_y = 80;
	processo[35].coord_x = 60;
	processo[35].coord_y = 80;
	processo[36].coord_x = 70;
	processo[36].coord_y = 80;
	processo[37].coord_x = 80;
	processo[37].coord_y = 80;
	processo[38].coord_x = 80;
	processo[38].coord_y = 70;
	processo[39].coord_x = 80;
	processo[39].coord_y = 60;
	processo[40].coord_x = 80;
	processo[40].coord_y = 50;
	processo[41].coord_x = 80;
	processo[41].coord_y = 40;
	processo[42].coord_x = 80;
	processo[42].coord_y = 20;
	processo[43].coord_x = 80;
	processo[43].coord_y = 20;
	processo[44].coord_x = 70;
	processo[44].coord_y = 20;
	processo[45].coord_x = 60;
	processo[45].coord_y = 20;
	processo[46].coord_x = 50;
	processo[46].coord_y = 20;
	processo[47].coord_x = 40;
	processo[47].coord_y = 20;
	processo[48].coord_x = 30;
	processo[48].coord_y = 20;

}

void set_coord_plano_cartesiano_d1(){
	processo[0].coord_x = 50;
	processo[0].coord_y = 50;
	processo[1].coord_x = 40;
	processo[1].coord_y = 60;
	processo[2].coord_x = 60;
	processo[2].coord_y = 60;
	processo[3].coord_x = 40;
	processo[3].coord_y = 40;
	processo[4].coord_x = 60;
	processo[4].coord_y = 40;
	processo[5].coord_x = 30;
	processo[5].coord_y = 70;
	processo[6].coord_x = 40;
	processo[6].coord_y = 70;
	processo[7].coord_x = 30;
	processo[7].coord_y = 60;
	processo[8].coord_x = 30;
	processo[8].coord_y = 40;
	processo[9].coord_x = 40;
	processo[9].coord_y = 30;
	processo[10].coord_x = 30;
	processo[10].coord_y = 30;
	processo[11].coord_x = 60;
	processo[11].coord_y = 30;
	processo[12].coord_x = 70;
	processo[12].coord_y = 30;
	processo[13].coord_x = 70;
	processo[13].coord_y = 40;
	processo[14].coord_x = 60;
	processo[14].coord_y = 70;
	processo[15].coord_x = 70;
	processo[15].coord_y = 70;
	processo[16].coord_x = 70;
	processo[16].coord_y = 60;
	processo[17].coord_x = 50;
	processo[17].coord_y = 40;
	processo[18].coord_x = 50;
	processo[18].coord_y = 60;
	processo[19].coord_x = 40;
	processo[19].coord_y = 50;
	processo[20].coord_x = 60;
	processo[20].coord_y = 50;
	processo[21].coord_x = 70;
	processo[21].coord_y = 50;
	processo[22].coord_x = 50;
	processo[22].coord_y = 70;
	processo[23].coord_x = 30;
	processo[23].coord_y = 50;
	processo[24].coord_x = 50;
	processo[24].coord_y = 30;
	processo[25].coord_x = 20;
	processo[25].coord_y = 30;
	processo[26].coord_x = 20;
	processo[26].coord_y = 20;
	processo[27].coord_x = 20;
	processo[27].coord_y = 40;
	processo[28].coord_x = 30;
	processo[28].coord_y = 50;
	processo[29].coord_x = 20;
	processo[29].coord_y = 60;
	processo[30].coord_x = 20;
	processo[30].coord_y = 70;
	processo[31].coord_x = 20;
	processo[31].coord_y = 80;
	processo[32].coord_x = 30;
	processo[32].coord_y = 80;
	processo[33].coord_x = 40;
	processo[33].coord_y = 80;
	processo[34].coord_x = 50;
	processo[34].coord_y = 80;
	processo[35].coord_x = 60;
	processo[35].coord_y = 80;
	processo[36].coord_x = 70;
	processo[36].coord_y = 80;
	processo[37].coord_x = 80;
	processo[37].coord_y = 80;
	processo[38].coord_x = 80;
	processo[38].coord_y = 70;
	processo[39].coord_x = 80;
	processo[39].coord_y = 60;
	processo[40].coord_x = 80;
	processo[40].coord_y = 50;
	processo[41].coord_x = 80;
	processo[41].coord_y = 40;
	processo[42].coord_x = 80;
	processo[42].coord_y = 20;
	processo[43].coord_x = 80;
	processo[43].coord_y = 20;
	processo[44].coord_x = 70;
	processo[44].coord_y = 20;
	processo[45].coord_x = 60;
	processo[45].coord_y = 20;
	processo[46].coord_x = 50;
	processo[46].coord_y = 20;
	processo[47].coord_x = 40;
	processo[47].coord_y = 20;
	processo[48].coord_x = 30;
	processo[48].coord_y = 20;
	processo[49].coord_x = 10;
	processo[49].coord_y = 10;
	processo[50].coord_x = 20;
	processo[50].coord_y = 10;
	processo[51].coord_x = 30;
	processo[51].coord_y = 10;	
	processo[52].coord_x = 40;
	processo[52].coord_y = 10;
	processo[53].coord_x = 50;
	processo[53].coord_y = 10;	
	processo[54].coord_x = 60;
	processo[54].coord_y = 10;
	processo[55].coord_x = 70;
	processo[55].coord_y = 10;	
	processo[56].coord_x = 80;
	processo[56].coord_y = 10;
	processo[57].coord_x = 90;
	processo[57].coord_y = 10;	
	processo[58].coord_x = 10;
	processo[58].coord_y = 90;

}

void set_coord_plano_cartesiano_d(){
	processo[0].coord_x = 50;
	processo[0].coord_y = 50;
	processo[1].coord_x = 40;
	processo[1].coord_y = 60;
	processo[2].coord_x = 60;
	processo[2].coord_y = 60;
	processo[3].coord_x = 40;
	processo[3].coord_y = 40;
	processo[4].coord_x = 60;
	processo[4].coord_y = 40;
	processo[5].coord_x = 30;
	processo[5].coord_y = 70;
	processo[6].coord_x = 40;
	processo[6].coord_y = 70;
	processo[7].coord_x = 30;
	processo[7].coord_y = 60;
	processo[8].coord_x = 30;
	processo[8].coord_y = 40;
	processo[9].coord_x = 40;
	processo[9].coord_y = 30;
	processo[10].coord_x = 30;
	processo[10].coord_y = 30;
	processo[11].coord_x = 60;
	processo[11].coord_y = 30;
	processo[12].coord_x = 70;
	processo[12].coord_y = 30;
	processo[13].coord_x = 70;
	processo[13].coord_y = 40;
	processo[14].coord_x = 60;
	processo[14].coord_y = 70;
	processo[15].coord_x = 70;
	processo[15].coord_y = 70;
	processo[16].coord_x = 70;
	processo[16].coord_y = 60;
	processo[17].coord_x = 50;
	processo[17].coord_y = 40;
	processo[18].coord_x = 50;
	processo[18].coord_y = 60;
	processo[19].coord_x = 40;
	processo[19].coord_y = 50;
	processo[20].coord_x = 60;
	processo[20].coord_y = 50;
	processo[21].coord_x = 70;
	processo[21].coord_y = 50;
	processo[22].coord_x = 50;
	processo[22].coord_y = 70;
	processo[23].coord_x = 30;
	processo[23].coord_y = 50;
	processo[24].coord_x = 50;
	processo[24].coord_y = 30;
	processo[25].coord_x = 20;
	processo[25].coord_y = 30;
	processo[26].coord_x = 20;
	processo[26].coord_y = 20;
	processo[27].coord_x = 20;
	processo[27].coord_y = 40;
	processo[28].coord_x = 30;
	processo[28].coord_y = 50;
	processo[29].coord_x = 20;
	processo[29].coord_y = 60;
	processo[30].coord_x = 20;
	processo[30].coord_y = 70;
	processo[31].coord_x = 20;
	processo[31].coord_y = 80;
	processo[32].coord_x = 30;
	processo[32].coord_y = 80;
	processo[33].coord_x = 40;
	processo[33].coord_y = 80;
	processo[34].coord_x = 50;
	processo[34].coord_y = 80;
	processo[35].coord_x = 60;
	processo[35].coord_y = 80;
	processo[36].coord_x = 70;
	processo[36].coord_y = 80;
	processo[37].coord_x = 80;
	processo[37].coord_y = 80;
	processo[38].coord_x = 80;
	processo[38].coord_y = 70;
	processo[39].coord_x = 80;
	processo[39].coord_y = 60;
	processo[40].coord_x = 80;
	processo[40].coord_y = 50;
	processo[41].coord_x = 80;
	processo[41].coord_y = 40;
	processo[42].coord_x = 80;
	processo[42].coord_y = 30;
	processo[43].coord_x = 80;
	processo[43].coord_y = 20;
	processo[44].coord_x = 70;
	processo[44].coord_y = 20;
	processo[45].coord_x = 60;
	processo[45].coord_y = 20;
	processo[46].coord_x = 50;
	processo[46].coord_y = 20;
	processo[47].coord_x = 40;
	processo[47].coord_y = 20;
	processo[48].coord_x = 30;
	processo[48].coord_y = 20;
	processo[49].coord_x = 10;
	processo[49].coord_y = 10;
	processo[50].coord_x = 20;
	processo[50].coord_y = 10;
	processo[51].coord_x = 30;
	processo[51].coord_y = 10;	
	processo[52].coord_x = 40;
	processo[52].coord_y = 10;
	processo[53].coord_x = 50;
	processo[53].coord_y = 10;	
	processo[54].coord_x = 60;
	processo[54].coord_y = 10;
	processo[55].coord_x = 70;
	processo[55].coord_y = 10;	
	processo[56].coord_x = 80;
	processo[56].coord_y = 10;
	processo[57].coord_x = 90;
	processo[57].coord_y = 10;	
	processo[58].coord_x = 10;
	processo[58].coord_y = 90;
	
	processo[59].coord_x = 20;
	processo[59].coord_y = 90;	
	processo[60].coord_x = 30;
	processo[60].coord_y = 90;
	processo[61].coord_x = 40;
	processo[61].coord_y = 90;	
	processo[62].coord_x = 50;
	processo[62].coord_y = 90;
	processo[63].coord_x = 60;
	processo[63].coord_y = 90;	
	processo[64].coord_x = 70;
	processo[64].coord_y = 90;
	processo[65].coord_x = 80;
	processo[65].coord_y = 90;	
	processo[66].coord_x = 90;
	processo[66].coord_y = 90;	
	processo[67].coord_x = 10;
	processo[67].coord_y = 20;
	processo[68].coord_x = 10;
	processo[68].coord_y = 30;	
	processo[69].coord_x = 10;
	processo[69].coord_y = 40;
	processo[70].coord_x = 10;
	processo[70].coord_y = 50;	
	processo[71].coord_x = 10;
	processo[71].coord_y = 60;
	processo[72].coord_x = 10;
	processo[72].coord_y = 70;	
	processo[73].coord_x = 10;
	processo[73].coord_y = 80;
	processo[74].coord_x = 90;
	processo[74].coord_y = 20;
	processo[75].coord_x = 90;
	processo[75].coord_y = 30;	
	processo[76].coord_x = 90;
	processo[76].coord_y = 40;
	processo[77].coord_x = 90;
	processo[77].coord_y = 50;	
	processo[78].coord_x = 90;
	processo[78].coord_y = 60;
	processo[79].coord_x = 90;
	processo[79].coord_y = 70;	
	processo[80].coord_x = 90;
	processo[80].coord_y = 80;	


}

void set_coord_plano_cartesiano_b(){
	processo[0].coord_x = 50;
	processo[0].coord_y = 50;
	processo[1].coord_x = 40;
	processo[1].coord_y = 60;
	processo[2].coord_x = 60;
	processo[2].coord_y = 60;
	processo[3].coord_x = 40;
	processo[3].coord_y = 40;
	processo[4].coord_x = 60;
	processo[4].coord_y = 40;
	processo[5].coord_x = 30;
	processo[5].coord_y = 70;
	processo[6].coord_x = 40;
	processo[6].coord_y = 70;
	processo[7].coord_x = 30;
	processo[7].coord_y = 60;
	processo[8].coord_x = 30;
	processo[8].coord_y = 40;
	processo[9].coord_x = 40;
	processo[9].coord_y = 30;
	processo[10].coord_x = 30;
	processo[10].coord_y = 30;
	processo[11].coord_x = 60;
	processo[11].coord_y = 30;
	processo[12].coord_x = 70;
	processo[12].coord_y = 30;
	processo[13].coord_x = 70;
	processo[13].coord_y = 40;
	processo[14].coord_x = 60;
	processo[14].coord_y = 70;
	processo[15].coord_x = 70;
	processo[15].coord_y = 70;
	processo[16].coord_x = 70;
	processo[16].coord_y = 60;
	processo[17].coord_x = 50;
	processo[17].coord_y = 40;
	processo[18].coord_x = 50;
	processo[18].coord_y = 60;
	processo[19].coord_x = 40;
	processo[19].coord_y = 50;
	processo[20].coord_x = 60;
	processo[20].coord_y = 50;
}

void set_coord_plano_cartesiano_petersen(){
	//Atribuir a coordenada baseado no Grafo desenhado.
	//O plano cartesiano possui o par ordenado de 0 a 100 no eixo das abscissa e da ordenadas

	//Processo 0 --> ERB
    
	//processo[0].coord_x = 50;
	//processo[0].coord_y = 10;	
	processo[0].coord_x = 50;
	processo[0].coord_y = 60;
	processo[1].coord_x = 70;
	processo[1].coord_y = 60;
	processo[2].coord_x = 60;
	processo[2].coord_y = 30;
	processo[3].coord_x = 40;
	processo[3].coord_y = 30;
	processo[4].coord_x = 30;
	processo[4].coord_y = 60;
	processo[5].coord_x = 50;
	processo[5].coord_y = 70;
	processo[6].coord_x = 90;
	processo[6].coord_y = 60;
	processo[7].coord_x = 70;
	processo[7].coord_y = 10;
	processo[8].coord_x = 30;
	processo[8].coord_y = 10;
	processo[9].coord_x = 20;
	processo[9].coord_y = 60;
}

void set_coord_plano_cartesiano_20p(){
	//Atribuir a coordenada baseado no Grafo desenhado.
	//O plano cartesiano possui o par ordenado de 0 a 100 no eixo das abscissa e da ordenadas

	//Processo 0 --> ERB
    
	//processo[0].coord_x = 50;
	//processo[0].coord_y = 10;	
	processo[0].coord_x = 30;
	processo[0].coord_y = 30;
	processo[1].coord_x = 60;
	processo[1].coord_y = 30;
	processo[2].coord_x = 90;
	processo[2].coord_y = 30;
	processo[3].coord_x = 120;
	processo[3].coord_y = 30;
	processo[4].coord_x = 30;
	processo[4].coord_y = 60;
	processo[5].coord_x = 60;
	processo[5].coord_y = 60;
	processo[6].coord_x = 90;
	processo[6].coord_y = 60;
	processo[7].coord_x = 120;
	processo[7].coord_y = 60;
	processo[8].coord_x = 30;
	processo[8].coord_y = 90;
	processo[9].coord_x = 60;
	processo[9].coord_y = 90;
	/*processo[10].coord_x = 90;
	processo[10].coord_y = 90;
	processo[11].coord_x = 120;
	processo[11].coord_y = 90;
	processo[12].coord_x = 30;
	processo[12].coord_y = 120;
	processo[13].coord_x = 60;
	processo[13].coord_y = 120;
	processo[14].coord_x = 90;	
	processo[14].coord_y = 120;
	processo[15].coord_x = 120;
	processo[15].coord_y = 120;
	processo[16].coord_x = 30;
	processo[16].coord_y = 150;
	processo[17].coord_x = 60;
	processo[17].coord_y = 150;
	processo[18].coord_x = 90;
	processo[18].coord_y = 150;
	processo[19].coord_x = 120;
	processo[19].coord_y = 150; */
}

void set_coord_plano_cartesiano_3d(){
	processo[0].coord_x = 0;
	processo[0].coord_y = 0;
	processo[0].coord_z = 10;

	processo[1].coord_x = 10;
	processo[1].coord_y = 0;
	processo[1].coord_z = 10;

	processo[2].coord_x = 0;
	processo[2].coord_y = 10;
	processo[2].coord_z = 10;

	processo[3].coord_x = 10;
	processo[3].coord_y = 10;
	processo[3].coord_z = 10;

	processo[4].coord_x = 0;
	processo[4].coord_y = 0;
	processo[4].coord_z = 0;

	processo[5].coord_x = 10;
	processo[5].coord_y = 0;
	processo[5].coord_z = 0;

	processo[6].coord_x = 0;
	processo[6].coord_y = 10;
	processo[6].coord_z = 0;

	processo[7].coord_x = 10;
	processo[7].coord_y = 10;
	processo[7].coord_z = 0;

};
void set_distancia_processos(int qtd_nos_total)
{
	// Atribui a distancia entre dois processos no grafo
	// Fórmula: sqrt( (x2-x1)² + (y2-y1)² )
	
	for(int i=0; i<qtd_nos_total; i++)
	{
		for(int j=0; j<qtd_nos_total; j++)
		{
			if (status(processo[i].id) != 0 || status(processo[j].id) != 0)
			{
				if (i != j && status(processo[i].id) != 0)
				{
				int distancia_vertices_x = pow( (processo[j].coord_x - processo[i].coord_x), 2 );
				int distancia_vertices_y = pow( (processo[j].coord_y - processo[i].coord_y), 2 );
				int distancia_vertices_z = pow( (processo[j].coord_z - processo[i].coord_z), 2);
				processo[i].distanciap[j] = processo[j].distanciap[i] = sqrt(distancia_vertices_x + distancia_vertices_y + distancia_vertices_z);
				
				printf("\t Processo %d possui a distancia %.1f do processo %d. \n", i,  processo[i].distanciap[j], j);
				printf("\t Processo %d possui a distancia %.1f do processo %d. \n", j,  processo[j].distanciap[i], i);
				}
			}
					
		}
	}
}

/* void set_distancia_lider_erb(int lider, int qtd_nos_total)
{
	// Atribui a distancia entre processos eleito lider e a erb no grafo
	// Fórmula: sqrt( (x2-x1)² + (y2-y1)² )

	//Limpa todas as adjacências da ERB
	limpa_adjacencia_erb( qtd_nos_total );	
	int distancia_vertices_x = pow( (processo[lider].coord_x + processo[0].coord_x), 2 );
	int distancia_vertices_y = pow( (processo[lider].coord_y + processo[0].coord_y), 2 );
    int distancia_proc = sqrt(distancia_vertices_x + distancia_vertices_y);	
    //Verificar a questão da distancia e do alcance
	processo[0].distanciap[lider] = processo[lider].distanciap[0] = distancia_proc;
	//printf("\t A ERB (Processo 0) possui a distancia %f do processo %d.\n", processo[0].distanciap[lider], lider );
	//printf("\t Processo %d possui a distancia %f da ERB (Processo 0).\n", lider, processo[lider].distanciap[0]);
	
	set_adjacencia_erb_lider( lider );
} */

/* void limpa_adjacencia_erb( int qtd_nos_total )
{
	//Limpa as adjacencias que poder ter sido vinculadas anteriormente no processo.
	for (int i = 1; i < qtd_nos_total; i++)	
	{
		grafo->adjacencias[0][i] = grafo->adjacencias[i][0] = 0;
	}
}

void set_adjacencia_erb_lider( int lider )
{
	//Vincula o lider a ERB por meio da adjacência.
	grafo->adjacencias[0][lider] = grafo->adjacencias[lider][0] = 1;
} */

void do_recalculo_coord(int proc_removido, int qtd_nos_total)
{
	printf("\n\tO processo %d foi removido.\n", proc_removido);
	bool l_exist = false;
	for (int i=0; i<qtd_nos_total; i++) {
		if (i != proc_removido)
		{
			printf("A coordenada ATUAL do processo %d é (%d, %d, %d). \n", i, processo[i].coord_x, processo[i].coord_y, processo[i].coord_z);
			printf("A coordenada ATUAL(RM) do processo %d é (%d, %d, %d). \n", proc_removido, processo[proc_removido].coord_x, processo[proc_removido].coord_y, processo[proc_removido].coord_z);
		
			int new_coord_x = ( processo[i].coord_x + processo[proc_removido].coord_x)/2;
			int new_coord_y = ( processo[i].coord_y + processo[proc_removido].coord_y)/2;
			int new_coord_z = ( processo[i].coord_z + processo[proc_removido].coord_z)/2;

			//Verifica se ouro processo está na mesma coordenada.
			//Se sim, não altera para evitar colisão.
			for (int j=0;j<qtd_nos_total;j++)
			{
				if (j!=i && processo[j].coord_x == new_coord_x && processo[j].coord_y == new_coord_y && processo[j].coord_z == new_coord_z)
				{
					l_exist = true;
					printf("Colisão evitada entre os processos %d e %d. \n", i, j );
				}
			} 

			if (l_exist == false)
			{
				processo[i].coord_x	= new_coord_x;
				processo[i].coord_y = new_coord_y;
				processo[i].coord_z = new_coord_z;
			}			

			printf("A coordenada NOVA do processo %d é (%d, %d, %d). \n", i, processo[i].coord_x, processo[i].coord_y, processo[i].coord_z );
		}		
	}
}

void reseta_cor_grafo(int qtd_nos_total) {
	for (int i=0; i<qtd_nos_total; i++) {
		grafo->cor_vertice[i] = 0;	// inicializa a cor dos vértices com branco
	}// fim for
}// fim reseta_cor_grafo

void desconecta_proc_grafo(int i, int qtd_nos_total) {
	for (int j=0; j<qtd_nos_total; j++) {
		grafo->adjacencias[i][j] = grafo->adjacencias[j][i] = 0;	// retira arestas referente ao processo que falhou
	}// fim for
}// fim desconecta_proc_grafo

void conecta_proc_grafo(int i, int qtd_nos_total) {
	// processo i procura o primeiro processo correto a seu alcance para conectar (criar aresta)
	for (int j=0; j<qtd_nos_total; j++) {
		// processo j está no alcance de i
		if(j!=i && processo[i].distanciap[j] <= processo[i].alcance) {
			
			// testa se processo j está correto para realizar a conexão (criar aresta)
			if(!status(processo[j].id)) {
				processo[i].suspeitos[j] = 0; // atualiza processo como correto na lista de suspeitos
				grafo->adjacencias[i][j] = grafo->adjacencias[j][i] = 1; // cria aresta/conexão entre processo i e j
				j = qtd_nos_total; // sai do laço for, pois já criou uma conexão
			} else {
				processo[i].suspeitos[j] = 1; // atualiza processo como suspeito na lista de suspeitos
			}// fim if else
		}// fim if
	}// fim for
}// fim conecta_proc_grafo

void imprime_grafo(int qtd_nos_total) {
	for (int i=0; i<qtd_nos_total; i++) {
		for (int j=i; j<qtd_nos_total; j++) {
			if(grafo->adjacencias[i][j])
				printf("(%d,%d); ", i, j);
		}// fim for
	}// fim for
}// fim imprime_grafo

void imprime_coord_processo(int qtd_nos_total)
{
	for (int j=0; j<qtd_nos_total; j++)
	{
		if (status(processo[j].id) == 0)
		{
			printf("\n\t\t\tProcesso %d = (%d,%d, %d); ", j, processo[j].coord_x, processo[j].coord_y, processo[j].coord_z);
		}		
	}
}

void seleciona_lider_grafo(int i, int qtd_nos_total) {
	int lider = processo[i].lider; // inicializa lider com o seu atual lider
	int encarnacao_lider = processo[i].candidatos_enc[lider]; // inicializa valor da encarnação do lider
	
	// caso o líder seja suspeito, altera valor auxiliar de encarnação para que o próximo processo não-suspeito seja eleito líder
	if(processo[i].suspeitos[lider])
		encarnacao_lider = INT_MAXIMO;
	
	for (int j=0; j<qtd_nos_total; j++) {
		// verifica se a encarnação de j é menor do que a do líder, de acordo com o processo i. Apenas para processos não-suspeitos por i
		if(!processo[i].suspeitos[j]) {
			if(processo[i].candidatos_enc[j] < encarnacao_lider) {
				lider = j; // se for, atualiza líder
				encarnacao_lider = processo[i].candidatos_enc[j]; // atualiza valor auxiliar da encarnação do líder
			} else if(processo[i].candidatos_enc[j] == encarnacao_lider && j < lider) {
				lider = j; // se for valor igual, atualiza líder para o menor índice
			}// fim if else
		}// fim if
	}// fim for
	
	// atualiza líder do processo i caso seja um novo líder
	if(lider != processo[i].lider)
		processo[i].lider = lider;

	//# TO DO --> CONECTAR O LIDER A ERB. Verificar a distancia entre eles e 
	//e caso necessário trocar as coordenadas 

	//set_adjacencia_lider_erb( lider, qtd_nos_total );
	
	printf("%5.1f -- \to processo %d selecionou o processo %d como LIDER\n", time_s(), i, lider);
}// fim seleciona_lider_grafo

// utiliza dfs - depth-first search - busca em profundidade
bool eh_conexo_grafo(int i, int qtd_nos_total) {
	bool grafo_conexo = 0; // inicializa com falso
	int visitados, qtd_nos_suspeitos; // contador de vértices visitados no grafo
	visitados = qtd_nos_suspeitos = 0;
	
	// realiza a busca em profundidade começando pelo vértice i
	dsfVisit(i,qtd_nos_total);	
	
	// conta quantos vértices não-suspeitos por i foram visitados
	for (int j=0; j<qtd_nos_total; j++) {
		// se processo for suspeito por i
		if(processo[i].suspeitos[j]) {
			qtd_nos_suspeitos++;
			
		// processo não é suspeito por i
		} else { 
			// vértice foi visitado
			if(grafo->cor_vertice[j] > 0)
				visitados++;
		}// fim if else
	}// fim for
	
	// se não encontrou nenhum vértice branco, é porque o grafo é conexo
	if(visitados == (qtd_nos_total - qtd_nos_suspeitos))
		grafo_conexo = 1;
	
	return grafo_conexo;	
}// fim eh_conexo_grafo

// realiza busca em profundidade começando do vértice i
void dsfVisit(int i, int qtd_nos_total) {
	
	grafo->cor_vertice[i] = 1; // seta para cinza
	for (int j=0; j<qtd_nos_total; j++) {
		// caso tenha uma aresta entre os vértices e o vértice j não tenha sido visitado (Branco), caminha para o vértice j e realiza a próxima busca
		if (grafo->adjacencias[i][j] && grafo->cor_vertice[j] == 0)
			dsfVisit(j,qtd_nos_total);
	}// fim for
	grafo->cor_vertice[i] = 2; // seta para preto
	
}// fim dsfVisit

bool valida_comp_grafo(int i, int qtd_nos_total) {
	bool grafo_atualizado = 0; // inicializa com falso
	bool suspeitos_atualizados = 0; // inicializa com falso
	
	/* processo i procura, dentre os processos suspeitos, o primeiro processo correto a seu alcance para conectar (criar aresta).
		Isso é feito para verificar se há outros componentes além do de i. 
		i pode ter erroneamente suspeitado de um processo que perdeu a conexão (aresta)*/
	for (int j=0; j<qtd_nos_total; j++) {
		// processo j é suspeitado por i e está no alcance de i
		if(processo[i].suspeitos[j] && processo[i].distanciap[j] <= processo[i].alcance) {
			
			// verifica se realmente não há conexão entre eles
			if(grafo->adjacencias[i][j]) {
				// há conexão entre eles
				processo[i].suspeitos[j] = 0; // atualiza processo como correto na lista de suspeitos, suspeitado erroneamente
				suspeitos_atualizados = 1; // lista de suspeitos do processo i foi atualizada
			}// fim if
			// caso não houver conexão entre eles
			// testa se processo j está correto para realizar a conexão (criar aresta)
			else if(!status(processo[j].id)) {
				processo[i].suspeitos[j] = 0; // atualiza processo como correto na lista de suspeitos, suspeitado erroneamente
				grafo->adjacencias[i][j] = grafo->adjacencias[j][i] = 1; // cria aresta/conexão entre processo i e j
				grafo_atualizado = 1; // informa que o grafo foi atualizado
				j = qtd_nos_total; // sai do laço for, pois já criou uma conexão
			}// fim if
		}// fim if
	}// fim for
	
	if(suspeitos_atualizados)
		printf("%5.1f -- \t\t\tapos validacao, a lista de suspeitos do lider foi atualizada\n", time_s());
	
	return grafo_atualizado;
}// fim valida_comp_grafo

void tonar_conexo_grafo(int i, int qtd_nos_total) {
	
	for (int j=0; j<qtd_nos_total; j++) {
		// cria uma aresta entre i e j, caso j seja branco (desconexo do componente de i) e esteja no alcance de i. Apenas para vértices não-suspeitos por i
		if (!processo[i].suspeitos[j] && grafo->cor_vertice[j] == 0 && processo[i].distanciap[j] <= processo[i].alcance) {
			// processo i testa o processo j para saber se está correto. Só é possível conectar com um processo correto
			if(!status(processo[j].id)) {
				grafo->adjacencias[i][j] = grafo->adjacencias[j][i] = 1;
			} 
			// caso não consiga conectar, atualiza lista de suspeitos
			else {
				processo[i].suspeitos[j] = 1;
				printf("%5.1f -- \t\t\tprocesso %d suspeito por falha na comunicacao\n", time_s(), j);
			}// fim if else
		}// fim if
	}// fim for
	
}// fim tonar_conexo_grafo

int main (int argc, char* argv[]) {
    static int	N,      /* number of nodes */
				token,  /* node identifier, natural number */ 
				event,	/* smpl event */
				r,
				i,
				j,
				numero_evento,	/* contador de eventos */
				N_falhos,	/* quantidade de nós falhos no momento */
				seleciona_evento,	/* identificador de evento. 0 faz algum nó recuperar, 1 faz algum nó falhar */
				processo_evento;	/* token do processo que é o atual evento a ser detectado no sistema */
	
    static char fa_name[5];
	
	srandom((unsigned int) time(NULL));	// gerando seed com base no tempo

	/* Utilizar quando o grafo for dinâmico e gerado pelo programa */
	/*
    if (argc != 2) {
      puts("Uso correto: df <num-processos>");
      exit(1);
    } // fim if

    N = atoi(argv[1]);	// recebe quantidade de processos
	*/
	
	/***************************/
	/* QUANTIDADE DE PROCESSOS */
	/***************************/
	N = 8; // grafo com 5 processos
    smpl(0, "Simulação Detector de Falhas");
    reset();
    stream(1);
 
 
/*----- inicializacao -----*/


	N_falhos = numero_evento = processo_evento = 0;
	seleciona_evento = -1; // para setar que o primeiro evento ainda não aconteceu
	
	//métricas
	mde_total = mcl_total = mgc_total = 0.0;
	mde_qtd = mcl_qtd = mgc_qtd = 0;
	int qte_falha_lider = 0;
	int qte_falha_proc = 0;
	int qte_rec_proc = 0;
	
	
    processo = (TipoProcesso*) malloc(sizeof(TipoProcesso)*N);
	grafo = (TipoGrafo*) malloc(sizeof(TipoGrafo));
	
	// cria os processos
    for (i=0; i<N; i++) {
		//memset (fa_name, '\0', 5);
		memset (fa_name, '\0', 10);
		sprintf(fa_name, "%d", i);
		processo[i].id = facility(fa_name,1);
		//printf("fa_name = %s, processo[%d].id = %d\n", fa_name, i, processo[i].id);
		
		processo[i].suspeitos = (bool*) malloc(sizeof(bool)*N); // aloca vetor local de tamanho N. Indica quem é suspeitado pelo processo i. 1 é suspeito de falha, 0 não é suspeito.
		processo[i].timeoutp = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o tempo de esperar do processo i receber o heartbeat de p antes de seu timeout.
		processo[i].distanciap = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o a distância entre o processo i e p.
		processo[i].candidatos_enc = (int*) malloc(sizeof(int)*N); // aloca vetor local de tamanho N. Indica a encarnação de cada processo, salvo pelo i.
		processo[i].timeoutp_tempo = (double*) malloc(sizeof(double)*N); // aloca vetor local de tamanho N. Indica o tempo em que o timeout de p vai acontecer, calculado pelo processo i.
		processo[i].heartbeatp_tempo = (TipoHBTempo**) malloc(sizeof(TipoHBTempo*)*N);	// aloca vetor dinâmico de ponteiros de tamanho N. Indica o tempo em que o heartbeat de p será recebido pelo processo i.
		
		processo[i].encarnacao = 0;	// inicializa campo. Processo começa com encarnação 1 ao ser inicializado
		
		inicializa_processo(i, N);
    } /* end for */
	
	// cria o grafo
	inicializa_grafo(N);
	
	// imprime parâmetros da simulação
	imprime_info_simulacao(N);
        
		
/*----- vamos escalonar os eventos iniciais -----*/

	printf("INICIALIZANDO!!\n\n");
    for (i=0; i<N; i++) {
		prepara_processo(i, N);
    }// fim for
	
	// cada processo imprime os seus suspeitos
	schedule(retornar_suspeitos, latencia_ret_sus, -1); // invoca o detector de falhas
	
	schedule(create_event, PRIMEIRO_EVENTO, -1);
	
    
/*----- agora vem o loop principal do simulador -----*/


	cause(&event, &token);	// busca próximo evento no smpl
    while (time_s() <= TEMPO_MAXIMO) {
		//printf("\n\nDEU_AQUI-0!! evento: %d , token: %d , tempo: %5.1f\n\n",event,token,time_s());
		switch(event) {
			case envia_heartbeat: 
			printf("Processo %d: status - %d\n", token, status(processo[token].id));
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				
				// processo token "envia" o heartbeat para os demais processos
				envia_hb_processo(token,N);				
				printf("%5.1f -- \to processo %d enviou um heartbeat para os demais processos\n", time_s(), token);
				// printf("%5.1f -- \to processo %d enviou um heartbeat para os demais processos\n", time_s(), token);
				// proximo evento para enviar os heartbeats de token para os demais
				schedule(envia_heartbeat, latencia_env_hb, token);
				break;
			case recebe_heartbeat: 
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				
				// processo token "recebe" o heartbeat de um processo
				// identifica de quem é o heartbeat pela unidade de tempo em que está recebendo
				i = verificar_hbt(processo[token].heartbeatp_tempo,N,time_s());
				
				// valida se houve erro
				if(i<0) 
					printf("ERRO!!!!!! - Processo %d não encontrou quem enviou o heartbeat no tempo %5.1f\n\n",token, time_s());
				
				printf("%5.1f -- \to processo %d recebeu um heartbeat do processo %d\n", time_s(), token, i);
				
				// verifica se o processo i estava suspeito pelo processo token
				if(processo[token].suspeitos[i]) {
					// atualiza estado do processo para correto
					processo[token].suspeitos[i] = 0;
					
					// atualiza valor do timeout de i apenas se o timeout foi equivocado
					if(processo[token].candidatos_enc[i] == processo[i].encarnacao) {
						processo[token].timeoutp[i] += timeout_incremento;
						printf("%5.1f -- \t\to processo %d suspeitou erroneamente do processo %d. Timeout atualizado!\n", time_s(), token, i);
					}//fim if
				}// fim if
				
				// atualiza encarnação do processo i caso o valor retido esteja desatualizado
				if(processo[token].candidatos_enc[i] < processo[i].encarnacao)
					processo[token].candidatos_enc[i] = processo[i].encarnacao;
				
				// atualiza temporizador do timeout para o processo i
				processo[token].timeoutp_tempo[i] = time_s() + processo[token].timeoutp[i];
				
				// proximo evento em caso de timeout de i
				schedule(timeout_expirou, processo[token].timeoutp[i], token);
				printf("%5.1f -- \t\to processo %d iniciou a contagem do timeout do processo %d de %5.1f uni. de tempo\n", time_s(), token, i, processo[token].timeoutp[i]);
				
				// verifica métrica de detecção de evento
				met_detec_even_simulacao(processo_evento,seleciona_evento,N_falhos,N);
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
					processo[token].suspeitos[i] = 1;
					
					printf("%5.1f -- \tTIMEOUT! O processo %d suspeita do processo %d\n", time_s(), token, i);
				}// fim if
				
				// verifica métrica de detecção de evento
				met_detec_even_simulacao(processo_evento,seleciona_evento,N_falhos,N);
				break;
			case retornar_suspeitos: 
				printf("\n%5.1f -- \tDETECTOR DE FALHA INVOCADO!\n", time_s());
				// imprime lista de suspeitos de cada processo correto
				for(i=0; i<N; i++) {
					// processo falho não executa função!
					// status 0/false = processo correto; status 1/true = processo falho
					if(status(processo[i].id) == 0) {
						printf("%5.1f -- \t\tLista de suspeitos do processo %d:", time_s(), i);
						for(j=0; j<N; j++) {
							if(processo[i].suspeitos[j])
								printf(" %d", j);
						}//fim for
						puts(""); // imprime uma quebra de linha
					}//fim if
				}// fim for
				
				puts(""); // imprime uma quebra de linha
				
				// proximo evento para invocar o detector de falha
				schedule(retornar_suspeitos, latencia_ret_sus, -1);
				break;
			case seleciona_lider: 
				if (status(processo[token].id) != 0) break; // processo falho não executa função!
				// status 0/false = processo correto; status 1/true = processo falho
				
				// atualiza líder
				seleciona_lider_grafo(token,N);
				
				// métrica de consenso de líder
				met_cons_lid_simulacao(N);
				
				// se for o líder, verifica se o grafo continua conexo. Caso não esteja, o torna conexo novamente
				if(token == processo[token].lider) {
					printf("%5.1f -- \t\to Lider %d informa: \n", time_s(), token);
					//imprime arestas do grafo
					printf("%5.1f -- \t\t\tarestas do grafo: ", time_s());
					imprime_grafo(N);
					puts(""); // imprime uma quebra de linha
					imprime_coord_processo(N);
					puts(""); // imprime uma quebra de linha	
					
					reseta_cor_grafo(N); // reseta cores do grafo para realizar a busca profunda
					
					// verifica se grafo está conexo atráves do líder
					if(!eh_conexo_grafo(token,N)) {
						//imprime que grafo estava desconexo
						printf("%5.1f -- \t\t\tGRAFO DESCONEXO!\n", time_s());
						
						// tornar grafo conexo caso não esteja. O líder se conecta com os vértices de fora do componente
						tonar_conexo_grafo(token,N);
						
						//imprime grafo atualizado
						printf("%5.1f -- \t\t\tarestas do grafo ATUALIZADO: ", time_s());
						imprime_grafo(N);
						puts(""); // imprime uma quebra de linha
						imprime_coord_processo(N);
						puts(""); // imprime uma quebra de linha	
					} else {
						// validando se há algum componente correto isolado do componente atual
						if(valida_comp_grafo(token,N)) {
							//imprime que grafo estava desconexo
							printf("%5.1f -- \t\t\tGRAFO DESCONEXO!\n", time_s());
							printf("%5.1f -- \t\t\tapos validacao, foi descoberto um processo suspeitado erroneamente em outro componente\n", time_s());
							
							//imprime grafo atualizado
							printf("%5.1f -- \t\t\tarestas do grafo ATUALIZADO: ", time_s());
							imprime_grafo(N);
							puts(""); // imprime uma quebra de linha
							imprime_coord_processo(N);
							puts(""); // imprime uma quebra de linha
						}// fim if
						// validação feita e o grafo não foi atualizado. Está realmente conexo
						else {
							//imprime que grafo continua conexo
							printf("%5.1f -- \t\t\tGrafo continua conexo!\n", time_s());
						}// fim else
					}// fim if else
				}// fim if
				
				// proximo evento para seleção de líder do processo token
				schedule(seleciona_lider, lat_sel_lid_processo(token,N), token);
				
				// verifica métrica de detecção de evento
				met_detec_even_simulacao(processo_evento,seleciona_evento,N_falhos,N);
				// métrica de grafo conexo
				met_graf_conex_simulacao(N);
				break;
			case create_event:
				// aguarda o fim do cálculo do mcl e mgc também
				if(verifica_status_evento(processo_evento,seleciona_evento,N_falhos,N) && !mcl_flag && !mgc_flag) {
					
					// imprime métrica de detecção de evento
					mde_imprime_simulacao(numero_evento,N_falhos,N);
					
					// gera evento de um processo falhar ou restaurar
					if(N_falhos == 0)
						seleciona_evento = 1;
					else
						if(N_falhos == N)
							seleciona_evento = 0;
						else
							seleciona_evento = random() % 2;
					
					// incrementa numero do evento
					numero_evento++;
					
					mde_inicio = time_s();	// salva tempo em que o evento começou
					
					switch(seleciona_evento){
						// faz algum processo falho recuperar
						case 0:
							// para fazer um processo recuperar, ele precisa estar falho
							processo_evento = procura_id_processo(1,N);
							qte_rec_proc = qte_rec_proc + 1;							
							// torna processo correto
							release(processo[processo_evento].id, processo_evento);
							
							printf("\n%5.1f -- \tEvento %d: o processo %d recuperou\n\n", time_s(), numero_evento,processo_evento);
							
							// prepara o processo recém recuperado
							inicializa_processo(processo_evento, N);
							conecta_proc_grafo(processo_evento,N); // procura o primeiro processo correto no alcance para criar uma conexão (aresta)
							prepara_processo(processo_evento, N);
							//Volto todos os nós às suas posições iniciais
							//set_coord_plano_cartesiano_5p();
							set_coord_plano_cartesiano_c();
							// O calculo da coordenada é refeito para o local correto.
							printf("Event 0");
							for (i=0; i<N;i++)
							{
								if (status(processo[i].id) != 0)
								{
									do_recalculo_coord(i, N);
								}
							}
							set_distancia_processos(N);
							N_falhos--;
							break;
							
						// faz algum processo falhar
						case 1:
							// para fazer um processo falhar, ele precisa estar correto
							processo_evento = procura_id_processo(0,N);
							qte_falha_proc = qte_falha_proc + 1;
							if (processo_evento == processo[processo_evento].lider)
							{
								qte_falha_lider = qte_falha_lider + 1;
								printf("\nO lider é: %d\n", processo[processo_evento].lider);
								printf("LIDER FALHOU\n");
							}
							// torna processo falho
							r = request(processo[processo_evento].id, processo_evento, 0);
							printf("\nProcesso falho = %d, Status: %d\n", processo_evento, status(processo[token].id));
							// atualiza processo falho no grafo
							desconecta_proc_grafo(processo_evento,N);
							esvaziar_hbt(processo[processo_evento].heartbeatp_tempo,N); /* esvazia fila de hb a receber */
							//set_coord_plano_cartesiano_5p();
							set_coord_plano_cartesiano_d1();
							printf("Evento 1");
							do_recalculo_coord(processo_evento, N);	
							set_distancia_processos(N);	
							
							printf("\n%5.1f -- \tEvento %d: o processo %d falhou\n\n", time_s(), numero_evento, processo_evento);
							N_falhos++;
							break;
					}// fim switch
					
					// métrica de consenso de líder
					met_cons_lid_simulacao(N);
					// métrica de grafo conexo
					met_graf_conex_simulacao(N);
				
				} else {
					printf("\n%5.1f -- \tAguardando evento atual terminar para gerar outro...\n\n", time_s());
				}// fim if else
					
				schedule(create_event, latencia_novo_evento, -1); // agenda próximo evento
		} /* end switch */
	  
		cause(&event, &token); // call next event at smpl
    } /* end while */
	
	// imprime métrica de detecção de evento, caso tenha terminado o evento antes de terminar a simulação
	mde_imprime_simulacao(numero_evento,N_falhos,N);
	
	// tem que ter executado pelo menos 1 evento
	// printf("\n\nNum Evendo: %d", numero_evento);
	if(numero_evento > 0) {
		printf("\n\n\nNesta simulacao, foram gerados %d eventos em %5.1f unidades de tempo\n", numero_evento, TEMPO_MAXIMO);
		printf("Média de unidades de tempo para se detectar um evento: %5.1f udt/e\n", (mde_total/mde_qtd));
		printf("%5.1f",mgc_total);
		printf("Média de unidades de tempo para se alcançar um consenso no líder: %5.1f udt/e\n", (mcl_total/mcl_qtd));
		printf("Média de unidades de tempo para tornar o grafo conexo: %5.1f udt/e\n", (mgc_total/mgc_qtd));
		printf("Numero de vezes que o líder falhou: %d. \n", qte_falha_lider);
		printf("Numero de vezes que o processos falharam: %d. \n", qte_falha_proc);
		printf("Numero de vezes que o processos recuperaram: %d. \n", qte_rec_proc);

	}// fim if
	
	// libera memória
	/*
	for (i=0; i<N; i++) {
		free(processo[i].suspeitos);
		free(processo[i].candidatos_enc);
		free(processo[i].timeoutp);
		free(processo[i].distanciap);
		free(processo[i].timeoutp_tempo);
		free(processo[i].heartbeatp_tempo);
		
		free(grafo->adjacencias[i]);
	}// fim for
	*/
	free(processo);
	free(grafo);
	
	/*
	free(grafo->adjacencias);
	free(grafo->cor_vertice);
	*/
	
} /* end df.c */


