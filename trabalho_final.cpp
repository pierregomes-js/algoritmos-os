
#include <stdio.h>
#include <iostream>
#include <string.h>
#include <stdlib.h>
 
using namespace std;
 
//definir parametros
#define QUANTUM 15
#define TROCA_RR 4            
#define TROCA_PREEMPTIVO 0  
#define MODO_PRIORIDADE 0
#define MODO_SRTF 1

 
typedef struct tarefa {
    int id;
    int ingresso;
    int duracao;
    int prioridade;    
    int restante;       
    int fim;              
    const char *estado;   
    struct tarefa *prox;
 
} Tarefa;
 
Tarefa *inicio, *fim;
int contador = 0;     // total de tarefas
 


//Elementos gerais de filas, encadeamento por nós(no, enfileira, addOrdenado)>


// fila de prontos de RR
typedef struct no_fila {
    Tarefa *tarefa;
    struct no_fila *prox;
} NoFila;
 


NoFila *filaIni, *filaFim;
 
 
Tarefa *no(int ing, int dur, int prio, Tarefa *p){
 
    Tarefa *novo = (struct tarefa *)malloc(sizeof(Tarefa));
    novo->id = ++contador;
    novo->ingresso = ing;
    novo->duracao = dur;
    novo->prioridade = prio;
    novo->restante = dur;
    novo->fim = 0;
    novo->estado = "novo";
    novo->prox = p;
 
    return novo;
 
}
 
void addOrdenado(int ing, int dur, int prio){
    Tarefa *novo = no(ing, dur, prio, NULL);
    Tarefa *atual = inicio;
 
    if (atual == NULL) {
        inicio = novo;
        fim = novo;
    } else if (atual->ingresso > novo->ingresso) {
        novo->prox = atual;
        inicio = novo;
        return;
    } else {
        while (atual != NULL) {
 
            Tarefa *proximo = atual->prox;
 
            if (proximo == NULL) {
                atual->prox = novo;
                fim = novo;
                break;
            }
 
            if (proximo->ingresso > novo->ingresso) {
                novo->prox = proximo;
                atual->prox = novo;
                break;
            }
 
            atual = proximo;
        }
    }
}
 
 
void enfileira(Tarefa *a) {
    NoFila *n = (NoFila *)malloc(sizeof(NoFila));
    n->tarefa = a;
    n->prox = NULL;
 
    if (filaFim == NULL) filaIni = n;
    else filaFim->prox = n;
    filaFim = n;
}
 
Tarefa *desenfileira() {
    NoFila *n = filaIni;
    Tarefa *a = n->tarefa;
 
    filaIni = n->prox;
    if (filaIni == NULL) filaFim = NULL;
    free(n);
    return a;
}
 


void reiniciar() {
    for (Tarefa *a = inicio; a != NULL; a = a->prox) {
        a->restante = a->duracao;
        a->fim = 0;
        a->estado = "novo";
    }
    filaIni = NULL;
    filaFim = NULL;
}
 




//funcoes de escalonamento

// muda o estado e mostra mudanca
void atualizarEstado(Tarefa *a, const char *novo, int tempo) {
    if (strcmp(a->estado, novo) == 0) return;
    printf("  t=%3d: t%d  %s -> %s\n", tempo, a->id, a->estado, novo);
    a->estado = novo;
}
 
//novo para pronto
void prontas(int t, int Fila) {
    for (Tarefa *a = inicio; a != NULL; a = a->prox) {
        if (strcmp(a->estado, "novo") == 0 && a->ingresso <= t) {
            atualizarEstado(a, "pronto", a->ingresso);
            if (Fila) enfileira(a);
        }
    }
}
 
void resultado(int trocas) {
    double s_vida = 0;
    double s_espera = 0;
    int n = 0;
 
    cout << "\n";
    for (Tarefa *a = inicio; a != NULL; a = a->prox) {


        int vida = a->fim - a->ingresso; //calculos de vida e espera
        int espera = vida - a->duracao;
 
        printf("tarefa t%d\n", a->id);
        printf("termino: %d\n", a->fim);
        printf("espera: %d\n", espera);
        printf("vida: %d\n\n", vida);


        //somatorios
        s_vida += vida;
        s_espera += espera;
        n++;
    }
 
    printf("media de vida: %.2f\n", s_vida / n);
    printf("media de espera: %.2f\n", s_espera / n);
    printf("trocas de contexto: %d\n", trocas);
}
 

//selecionar proxima tarefa a partir uma condicao
int maiorPrioridade(Tarefa *a, Tarefa *b, int modo) {
    if (modo == MODO_PRIORIDADE) {
        if (a->prioridade != b->prioridade) return a->prioridade > b->prioridade;
    } else {
        if (a->restante != b->restante) return a->restante < b->restante;
    }
    if (a->ingresso != b->ingresso) return a->ingresso < b->ingresso;
    return a->id < b->id;
}
 
 


//funcoes principais
void escalonaPreemptivo(const char *nome, int modo, int troca) {
    reiniciar();
    cout << nome << endl;
    cout << "Mudancas de estado:" << endl;
 
    int tempo = 0;
    int terminadas = 0;
    int trocas = 0;


    Tarefa *ultimo = NULL;
 
    //enquanto nao terminar todas
    while (terminadas < contador) {
 
        prontas(tempo, 0);
 
        // ponteiro para selecionar a tarefa
        Tarefa *ponteiro = NULL;

                 // escolhe entre as que estao prontas com base no criterio
        for (Tarefa *a = inicio; a != NULL; a = a->prox) {
            if (strcmp(a->estado, "novo") != 0 && a->restante > 0 && (ponteiro == NULL || maiorPrioridade(a, ponteiro, modo)))
                ponteiro = a;
        }


        //nenhuma tarefa pronta: CPU ociosa !
        if (ponteiro == NULL) {        
            tempo += 1;
            continue;
        }
 
        if (ultimo != NULL && ultimo != ponteiro) {
            trocas++;
            if (ultimo->restante > 0) atualizarEstado(ultimo, "pronto", tempo);   // preempcao ! TCB atualiza suas informacoes
            
            if (troca > 0) {
                tempo += troca;
                prontas(tempo, 0);
            }
        }
 
        atualizarEstado(ponteiro, "em execucao", tempo);
        ponteiro->restante -= 1;
        tempo += 1;
        ultimo = ponteiro;
 

        if (ponteiro->restante == 0) {
            atualizarEstado(ponteiro, "término", tempo);
            ponteiro->fim = tempo;
           terminadas += 1;
        }
    }
 
    resultado(trocas);
}
 
void Prioridade() {
    escalonaPreemptivo("Prioridade Preemptivo", MODO_PRIORIDADE, TROCA_PREEMPTIVO);
}
 
void SRTF() {
    escalonaPreemptivo("SRTF", MODO_SRTF, TROCA_PREEMPTIVO);
}
 
 
void RR(int quantum, int troca) {
    reiniciar();
    printf("\nRR (quantum = %d, troca de contexto = %d) \n", quantum, troca);

    cout << "Mudancas de estado:" << endl;
 
    int tempo = 0;
    int feitas = 0;
    int trocas = 0;
    Tarefa *ultimo = NULL;
 
    while (feitas < contador) {
 
        prontas(tempo, 1);
 
        //fila vazia
        if (filaIni == NULL) {
            int prox = -1;
            for (Tarefa *a = inicio; a != NULL; a = a->prox) {
                if (strcmp(a->estado, "novo") == 0 && (prox == -1 || a->ingresso < prox))
                    prox = a->ingresso;
            }
            tempo = prox;
            continue;
        }
 
        Tarefa *p = desenfileira();
 
        if (ultimo != NULL && ultimo != p) {
            trocas++;
            tempo += troca;
            prontas(tempo, 1);
        }
        
        //mudanca de estado
        atualizarEstado(p, "em execucao", tempo);
 
        int exec = p->restante < quantum ? p->restante : quantum;
        tempo += exec;
        p->restante -= exec;
        ultimo = p;
 
        prontas(tempo, 1);     // quem chegou durante entra antes de p
 
        if (p->restante == 0) {
            atualizarEstado(p, "término", tempo);
            p->fim = tempo;
            feitas += 1;
        } else {
            atualizarEstado(p, "pronto", tempo);
            enfileira(p);
        }
    }
 
    resultado(trocas);
}
 
 
 
int main(){
    addOrdenado(5, 10, 4);    
    addOrdenado(15, 30, 2);   
    addOrdenado(10, 20, 1);   
    addOrdenado(0, 40, 3);    
 
    RR(QUANTUM, TROCA_RR);
    Prioridade();
    SRTF();
 
    return 0;
}
 