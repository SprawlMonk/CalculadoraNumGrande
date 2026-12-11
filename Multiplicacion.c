/*
 * Multiplicacion.c
 * Multiplicación de números grandes representados con listas ligadas.
 */

#include "NumGrande.h"

/* Multiplicación con signo: a * b
   Se usa el método escolar: cada dígito de b multiplica a todo a y el
   producto parcial se suma, ya recorrido, sobre la lista del resultado.

   Ejemplo:     123
              x  45
              -----
                615   <- 123 * 5
               492    <- 123 * 4, recorrido una posición
              -----
               5535

   El producto de un número de "la" dígitos por otro de "lb" dígitos tiene
   como máximo la + lb dígitos, así que primero se crea una lista con
   la + lb ceros y luego se acumulan los productos parciales en ella.
   Costo: O(la * lb). */
NumGrande ng_multiplicar(NumGrande a, NumGrande b) {
    NumGrande r;
    int la = Cuenta_nodo(a.digitos);
    int lb = Cuenta_nodo(b.digitos);

    r.digitos = Crear_Lista();
    for (int i = 0; i < la + lb; i++)
        Insertar_Principio(&r.digitos, 0);

    /* inicio marca la posición donde se suma el producto parcial:
       el dígito j de b se suma a partir del nodo j del resultado */
    struct nodo *inicio = r.digitos;

    for (struct nodo *q = b.digitos; q != NULL; q = q->sig) {
        struct nodo *p = a.digitos;
        struct nodo *t = inicio;
        int acarreo = 0;

        while (p != NULL) {                  /* producto parcial a * q->info */
            int d = t->info + p->info * q->info + acarreo;
            t->info = d % 10;
            acarreo = d / 10;
            p = p->sig;
            t = t->sig;
        }
        while (acarreo != 0) {               /* acarreo que todavía queda */
            int d = t->info + acarreo;
            t->info = d % 10;
            acarreo = d / 10;
            t = t->sig;
        }
        inicio = inicio->sig;                /* el siguiente dígito vale 10 veces más */
    }

    /* Signos iguales dan positivo; signos distintos, negativo */
    r.signo = a.signo * b.signo;
    ng_normalizar(&r);                       /* quita ceros sobrantes y evita -0 */
    return r;
}
