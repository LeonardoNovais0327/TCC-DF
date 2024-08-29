/******************************************

Arquivo df.h
header do detector de falhas

v02 - utiliza vetor inteiro para indicar correto(número par)/suspeito(número ímpar)
	a cada evento/troca de estado o vetor é incrementado na posição do processo do evento
	
******************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define PRIMEIRO_EVENTO 20.0
#define TEMPO_MAXIMO 150.0

/*---- aqui definimos os eventos ----*/
#define envia_heartbeat 1
#define recebe_heartbeat 2
#define timeout_expirou 3
#define retornar_suspeitos 4
#define create_event 5

/*---- declaramos agora o TipoProcesso ----*/
typedef struct {
   int id;       /* identificador de facility SMPL */
   /* variáveis locais do processo são declaradas aqui */
   int* suspeitos; 	/* vetor de processos no sistema. Consta ímpar para processo suspeito e par para processo não suspeito (supostamente correto) */
   double* timeoutp;		/* tempo máximo de timeout para o processo p se tornar suspeito de falha. É o tempo que será alocado para o processo p até ocorrer seu timeout */
   double* timeoutp_tempo;	/* tempo escalonado no SMPL em que o timeout de p acontecerá. Vetor necessário para identificar qual o processo p */
   double* heartbeatp_tempo;	/* tempo escalonado no SMPL em que o processo atual receberá o heartbeat de p. Vetor necessário para identificar qual o processo p */
} TipoProcesso;

static int procura_id_processo(bool status_desejado, int qtd_nos_total);
static void inicializa_processo(int i, int qtd_nos_total, int to_init);
static void prepara_processo(int i, int qtd_nos_total, int lat_rec_hb, int lat_env_hb);