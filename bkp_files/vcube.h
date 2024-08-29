/******************************************

Arquivo vcube.h

******************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define FAULTY_FREE(num) (num % 2 == 0)
#define PRIMEIRO_EVENTO 40.0
#define TEMPO_MAXIMO 1000.0

#define latencia_teste 4.0 			/* realiza os testes a cada x intervalos de tempo */
#define latencia_recuperacao 1.0 	/* leva x unidade de tempo para começar os testes após recuperação */
#define latencia_novo_evento 10.0 	/* a cada x unidades de tempo gera um novo evento */

/*---- aqui definimos os eventos ----*/
#define test   1
#define fault  2
#define recovery 3
#define create_event 4

/*---- declaramos agora o TipoProcesso ----*/
typedef struct {
   int id;       /* identificador de facility SMPL */
   /* variáveis locais do processo são declaradas aqui */
   int* state;   /* vetor state dos processos. -1 desconhecido, par é correto e ímpar é falho */
} TipoProcesso;

/*---- aqui definimos as variáveis globais de controle ----*/
// métrica de detecção de evento	(mde) 	= quantas unidades de tempo todos identificam o evento
double mde_inicio, mde_fim, mde_total, mde_qtd;
bool mde_flag;

static void met_detec_even_simulacao(bool* evento_status, int qtd_nos_falhos, int qtd_nos_total);
static void mde_imprime_simulacao(int numero_evento, int qtd_nos_falhos, int qtd_nos_total);
static bool verifica_status_evento(bool* evento_status, int qtd_nos_falhos, int qtd_nos_total);
static int procura_id_processo(bool status_desejado, int qtd_nos_total);
static int testa_processo(int i, int j, int qtd_nos_total, int evento, bool* evento_status);