/*
 * Listas.h
 * Por: Dr. Víctor Alberto Gómez Pérez
 * Tecnológico Nacional de México / Instituto Tecnológico de San Juan del Río
 */

#ifndef LISTAS_H
#define LISTAS_H

#include <stdio.h>

/* Valor que devuelven Eliminar_Principio y Eliminar_Final cuando la lista está vacía */
#define LISTA_VACIA -9999

struct nodo{
	int info;
	struct nodo *sig;
};

struct nodo *Crear_Lista (void);
void Insertar_Principio (struct nodo **Lista, int num);
void Insertar_Final(struct nodo **Lista, int num);
void Imprimir_Lista(struct nodo *Lista);
struct nodo *crea_nodo(void);
int Eliminar_Principio(struct nodo **Lista);
int Cuenta_nodo(struct nodo *Lista);
int Eliminar_Final(struct nodo **Lista);
int Buscar_Elemento(struct nodo *Lista,int num);
void Eliminar_Lista(struct nodo **Lista);
void Eliminar_X(struct nodo **Lista, int x);
void Insertar_Despues(struct nodo **Lista, int num, int ele);
void Insertar_Antes(struct nodo **Lista, int num, int ele);

/* ===== FUNCIÓN AGREGADA POR EL EQUIPO ===== */
/* Invierte el orden de los nodos de la lista sin crear ni liberar nodos. */
void Invertir_Lista(struct nodo **L);

#endif
