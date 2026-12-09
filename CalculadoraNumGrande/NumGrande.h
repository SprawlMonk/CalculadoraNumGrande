#ifndef NUMGRANDE_H
#define NUMGRANDE_H

#include "Listas.h"

/* Un número grande = lista de dígitos + signo.
   Los dígitos se guardan AL REVÉS (unidades primero):
   4097 se guarda como 7 -> 9 -> 0 -> 4 -> NULL            */
typedef struct {
    struct nodo *digitos;
    int signo;              /* +1 positivo, -1 negativo */
} NumGrande;

/* Conversión y memoria */
int   ng_desde_cadena(const char *s, NumGrande *n);  /* 1 = válido, 0 = inválido (n queda vacío) */
char *ng_a_cadena(NumGrande n);                      /* hay que hacer free() al texto */
void  ng_liberar(NumGrande *n);
void  ng_normalizar(NumGrande *n);

/* Aritmética sin signo (magnitudes) */
int       ng_comparar_magnitud(NumGrande a, NumGrande b);
NumGrande ng_sumar_magnitudes(NumGrande a, NumGrande b);
NumGrande ng_restar_magnitudes(NumGrande a, NumGrande b);   /* requiere |a| >= |b| */

/* Aritmética con signo */
NumGrande ng_sumar(NumGrande a, NumGrande b);
NumGrande ng_restar(NumGrande a, NumGrande b);

/* Multiplicacion.c */
NumGrande ng_multiplicar(NumGrande a, NumGrande b);

/* Division.c
   División entera (se trunca hacia el cero, igual que / y % en C).
   residuo puede ser NULL si no se necesita.
   Devuelve 1 si se pudo dividir y 0 si b vale 0.
   Hay que liberar *cociente y *residuo con ng_liberar. */
int ng_dividir(NumGrande a, NumGrande b, NumGrande *cociente, NumGrande *residuo);

#endif
