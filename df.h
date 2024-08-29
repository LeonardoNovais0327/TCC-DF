/******************************************

Arquivo df.h
header do detector de falhas com grafo

v04 - utiliza vetor booleano para indicar correto(0)/suspeito(1)
	+acrescenta grafo no simulador
	+decisões simplistas para funcionamento mínimo de um grafo
	+controle de mais de um heartbeat na fila
	+eleição de líder
	+métricas de detecção de evento, eleição de líder e conectividade do grafo

******************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

/*---- aqui definimos os eventos ----*/
#define envia_heartbeat 1
#define recebe_heartbeat 2
#define timeout_expirou 3
#define retornar_suspeitos 4
#define seleciona_lider 5
#define create_event 90

/*---- aqui definimos os parâmetros ----*/
#define PRIMEIRO_EVENTO 20.0
#define TEMPO_MAXIMO 400.0

#define timeout_inicial 4.0 		         /* unidade de tempo inicial em que cada processo aguarda um heartbeat antes do timeout */
#define timeout_incremento 4.0 		      /* incrementa em x no timeout de um processo que deixou de ser suspeito */
#define latencia_ret_sus 15.0 		         /* invoca a cada x unidades de tempo o detector de falhas com as suspeitas */
#define latencia_env_hb 4.0 	            	/*       envia a cada x unidades de tempo o heartbeat para outros processos */
#define latencia_rec_hb 1.0 		         /* leva x unidade de tempo para um processo receber o heartbeat */
#define latencia_novo_evento 10.0         	/* a cada x unidades de tempo gera um novo evento */
#define latencia_add_sel_lid 1.0          	/* adiciona x unidades de tempo ao cálculo de seleção de líder adaptativo */
#define mult_dt 1.0 				            /* multiplicador para transformar distância em "tempo". 
									                A ideia é que x unidades de distância seja x*mult_dt unidades de tempo*/

#define INT_MAXIMO 9000000

/* registro representando um temporizador de heartbeat */
typedef struct TipoHBTempo TipoHBTempo;	// pre-declarando o tipo TipoHBTempo
struct TipoHBTempo {
   TipoHBTempo* prox_hb;	/* ponteiro para próximo evento de heartbeat de p previsto para receber, caso houver */
   double hbp_tempo;		/* tempo escalonado no SMPL em que o processo atual receberá o heartbeat de p. Vetor necessário para identificar qual o processo p */
};

/*---- declaramos agora o TipoProcesso ----*/
typedef struct {
   int id;       /* identificador de facility SMPL */
   
   /* variáveis locais do processo são declaradas aqui */
   
   int encarnacao;		/* frequência com que o processo falhou. Incrementado quando um processo se recupera de uma falha. É um campo salvo, então não se perde. Começa com valor 1 */
   int lider;			/* atual líder dos processos determinado por esse processo */
   double alcance;		/* determina o raio de alcance do processo */
   bool* suspeitos; 	/* vetor de processos no sistema. Consta 1 para processo suspeito e 0 para processo não suspeito (supostamente correto) */
   int* candidatos_enc;			/* valor da encarnação dos demais processos */
   double* timeoutp;		/* tempo máximo de timeout para o processo p se tornar suspeito de falha. É o tempo que será alocado para o processo p até ocorrer seu timeout */
   double* distanciap;	/* distancia entre esse processo e o processo p */
   int coord_x; //Coordenada X do processo que representa um UAV no processo.
   int coord_y; //Coordenada Y do processo que representa um UAV no processo.
//LEO
   int coord_z; //Coordenada Z do processo que representa um UAV no processo.

   /* variáveis de controle do processo */
   
   double* timeoutp_tempo;	/* tempo escalonado no SMPL em que o timeout de p acontecerá. Vetor necessário para identificar qual o processo p */
   TipoHBTempo** heartbeatp_tempo;	/* tempo escalonado no SMPL em que o processo atual receberá o heartbeat de p. Vetor necessário para identificar qual o processo p */
} TipoProcesso;

/* registro representando um grafo */
typedef struct {
   bool** adjacencias;	/* matriz indicando a adjacencia entre os vértices. tem conexão entre os vértices = 1 / não tem conexão = 0 */
   int* cor_vertice;	/* vetor indicando cor do vértice. Útil para validação de o grafo está conexo ou não. 0=branco/ 1=cinza/ 2=preto */
} TipoGrafo;

/* registro representando uma fila, armazenando índices */
typedef struct {
   int* fila;
   int inicio_fila, fim_fila, qtd_na_fila;
} TipoFila;


/*---- aqui definimos as variáveis globais ----*/
TipoProcesso* processo; 	// vetor com os processos
TipoGrafo* grafo;			// grafo dos processos

/*---- aqui definimos as variáveis globais de controle ----*/
// métrica de detecção de evento	(mde) 	= quantas unidades de tempo todos identificam o evento
// métrica de consenso de líder 	(mcl) 	= quantas unidades de tempo leva para alcançar o consenso (da eleição) do líder
// métrica de grafo conexo 			(mgc) 	= quantas unidades de tempo leva para o grafo se tornar conexo
double mde_inicio, mde_fim, mde_total, mde_qtd;
double mcl_inicio, mcl_fim, mcl_total, mcl_qtd;
double mgc_inicio, mgc_fim, mgc_total, mgc_qtd;
bool mde_flag, mcl_flag, mgc_flag;


static void imprime_info_simulacao(int qtd_nos_total);
static void met_detec_even_simulacao(int p_evento, int stat_evento, int qtd_nos_falhos, int qtd_nos_total);
static void mde_imprime_simulacao(int numero_evento, int qtd_nos_falhos, int qtd_nos_total);
static void met_cons_lid_simulacao(int qtd_nos_total);
static void met_graf_conex_simulacao(int qtd_nos_total);

static bool verifica_status_evento(int p_evento, int stat_evento, int qtd_nos_falhos, int qtd_nos_total);

static int procura_id_processo(bool status_desejado, int qtd_nos_total);
static void inicializa_processo(int i, int qtd_nos_total);
static void prepara_processo(int i, int qtd_nos_total);
static int procura_id_processo(bool status_desejado, int qtd_nos_total);
static void inicializa_processo(int i, int qtd_nos_total);
static void prepara_processo(int i, int qtd_nos_total);
static void envia_hb_processo(int raiz, int qtd_nos_total);
static double lat_sel_lid_processo(int i, int qtd_nos_total);

static void criar_fila(TipoFila* f, int qtd);
static int retirar_fila(TipoFila* f, int qtd);
static void adicionar_fila(TipoFila* f, int qtd, int novo);

static int verificar_hbt(TipoHBTempo** i_hbt, int qtd_nos_total, double t_atual);
static void retirar_hbt(TipoHBTempo** i_hbt, int i);
static void adicionar_hbt(TipoHBTempo** hbt, int i, double tempo);
static void esvaziar_hbt(TipoHBTempo** i_hbt, int qtd_nos_total);

static void inicializa_grafo(int qtd_nos_total);
//static void set_coord_plano_cartesiano_5p();	
//static void set_coord_plano_cartesiano_20p();	
//static void set_adjacencia_grafo_petersen();
//static void set_coord_plano_cartesiano_petersen();
static void set_distancia_processos(int qtd_nos_total);
static void imprime_coord_processo(int qtd_nos_total);
//static void set_adjacencia_grafo_20p();
//static void set_adjacencia_grafo_5p();
//static void set_adjacencia_grafo_estrela();
// static void set_adjacencia_grafo_b();
// static void set_coord_plano_cartesiano_b();
// static void set_adjacencia_grafo_d1();
// static void set_coord_plano_cartesiano_d1();
static void set_adjacencia_grafo_3d();
static void set_coord_plano_cartesiano_3d();

//static void set_adjacencia_lider_erb( int proc_lider, int qtd_nos_total );
//static void set_distancia_lider_erb(int lider, int qtd_nos_total);
//static void limpa_adjacencia_erb( int qtd_nos_total );
//static void set_adjacencia_erb_lider( int lider );
static void do_recalculo_coord(int proc_removido, int qtd_nos_total);
static void reseta_cor_grafo(int qtd_nos_total);
static void desconecta_proc_grafo(int i, int qtd_nos_total);
static void conecta_proc_grafo(int i, int qtd_nos_total);
static void imprime_grafo(int qtd_nos_total);
static void seleciona_lider_grafo(int i, int qtd_nos_total);
static bool eh_conexo_grafo(int i, int qtd_nos_total);
static void dsfVisit(int i, int qtd_nos_total);
static bool valida_comp_grafo(int i, int qtd_nos_total);
static void tonar_conexo_grafo(int i, int qtd_nos_total);

