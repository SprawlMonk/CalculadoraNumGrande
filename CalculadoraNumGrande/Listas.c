/*
 * Listas.c
 * Por: Dr. Víctor Alberto Gómez Pérez
 * Tecnológico Nacional de México / Instituto Tecnológico de San Juan del Río
 */

#include <stdio.h>
#include <stdlib.h>
#include "Listas.h"

struct nodo *Crear_Lista(void){
	return NULL;
}

void Insertar_Principio (struct nodo **Lista, int num){
	struct nodo *p;
	p=crea_nodo();
	p->info=num;
	p->sig=*Lista;
	*Lista=p;
}

void Insertar_Final (struct nodo **Lista, int num){
	struct nodo *p,*aux;
	if(*Lista==NULL){
		Insertar_Principio(Lista,num);
	}
	else{
		aux=*Lista;
		p=crea_nodo();
		p->info=num;
		p->sig=NULL;
		for(;aux->sig!=NULL;)
			aux=aux->sig;
		aux->sig=p;
	}
}

int Eliminar_Principio(struct nodo **Lista)
{
	int e;
	struct nodo *p;
	p=*Lista;
	if (p==NULL)
	{
		printf ("La lista está vacía...\n");
		return LISTA_VACIA;
	}
	*Lista=p->sig;
	e=p->info;
	free (p);
	return e;
}

int Eliminar_Final(struct nodo **Lista) {
	int ele;
	struct nodo *p=NULL, *aux;
	aux=*Lista;
	if(aux == NULL)
	{
		printf("La lista está vacía...\n");
		return LISTA_VACIA;
	}
	if(aux->sig == NULL){
		*Lista=NULL;
	}
	else{
		for(;aux->sig!=NULL;){
			p=aux;
			aux=aux->sig;
		}
		p->sig = NULL;
	}
	ele = aux->info;
	free(aux);
	return ele;
}


int Buscar_Elemento(struct nodo *Lista,int num){
	struct nodo *aux;
	int x=0,ban=0;
	aux=Lista;
	if(Lista==NULL)
		printf("\nLista vacía Buscar_Elemento\n");
	else{
		for( ;aux!=NULL && ban==0; ){
			if(aux->info==num)
				ban=1;
			aux=aux->sig;
			x++;
		}
	}
	if(ban==0)
		return 0;
	else
		return x;
}


void Eliminar_Lista(struct nodo **Lista){
	/* Se elimina siempre el primer nodo: cada paso es O(1) */
	while(*Lista!=NULL)
		Eliminar_Principio(Lista);
}

struct nodo *crea_nodo(void){
	struct nodo *p;
	p=(struct nodo *)malloc(sizeof(struct nodo));
	if(p==NULL){
		fprintf(stderr,"Error: no hay memoria suficiente para crear un nodo.\n");
		exit(EXIT_FAILURE);
	}
	return p;
}

void Imprimir_Lista(struct nodo *Lista){
	for(;Lista!=NULL;Lista=Lista->sig)
		printf("%d->",Lista->info);
	printf("NULL");
	printf("\n");
}

int Cuenta_nodo(struct nodo *Lista){
	int i=0;
	for( ;Lista!=NULL; Lista=Lista->sig)
		i++;
	return i;
}

void Insertar_Antes(struct nodo **Lista, int num, int ele){
	struct nodo *Q, *X, *T=NULL;
	int band=1;
	Q=*Lista;
	if(Q==NULL)
		band=0;
	while(band == 1 && Q->info != ele){
		if(Q->sig!=NULL){
			T = Q;
			Q = Q->sig;
		}
		else
			band = 0;
	}
	if(band==1){
		if(*Lista == Q)
			Insertar_Principio(Lista, num);
		else{
			X=crea_nodo();
			X->info=num;
			T->sig=X;
			X->sig =Q;
		}
	}
	else
		printf("El nodo %d dado como referencia no se encuentra en la lista.\n",ele);
}

void Insertar_Despues(struct nodo **Lista, int num, int ele){
	struct nodo *Q, *T;
	int band =1;
	Q=*Lista;
	if(Q==NULL)
		band=0;
	while(band==1 && Q->info!=ele){
		if(Q->sig!=NULL)
			Q=Q->sig;
		else
			band = 0;
	}
	if(band==1){
		T=crea_nodo();
		T->info=num;
		T->sig=Q->sig;
		Q->sig=T;
	}
	else
		printf("El nodo %d dado como referencia no se encuentra en la lista.\n",ele);
}

void Eliminar_X(struct nodo **Lista, int x){
	struct nodo *Q, *T=NULL;
	int band = 1;
	Q=*Lista;
	if(Q==NULL)
		band=0;
	while(band == 1 && Q->info!=x){
		if(Q->sig!=NULL){
			T=Q;
			Q=Q->sig;
		}
		else
			band = 0;
	}
	if(band==0){
		printf("El nodo con informacion %d no se encuentra en la lista.\n",x);
	}
	else{
		if(*Lista == Q)
			*Lista=Q->sig;
		else
			T->sig=Q->sig;
		free(Q);
	}

}
/* ===== FUNCIÓN AGREGADA POR EL EQUIPO ===== */
/* Invierte la lista cambiando la dirección de los apuntadores.
   Ejemplo: 1 -> 2 -> 3 -> NULL  queda  3 -> 2 -> 1 -> NULL
   Recorre la lista una sola vez, así que es rápida aun con miles de nodos. */
void Invertir_Lista(struct nodo **L) {
    struct nodo *anterior = NULL;
    struct nodo *actual = *L;
    struct nodo *siguiente;

    while (actual != NULL) {
        siguiente = actual->sig;    /* guardamos el resto de la lista */
        actual->sig = anterior;     /* el nodo ahora apunta hacia atrás */
        anterior = actual;          /* avanzamos */
        actual = siguiente;
    }
    *L = anterior;                  /* el último nodo es la nueva cabeza */
}
