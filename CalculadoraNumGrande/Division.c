/*
 * Division.c
 * División entera de números grandes representados con listas ligadas.
 */

#include "NumGrande.h"

/* Indica si un número normalizado vale 0 */
static int es_cero(NumGrande n) {
    return n.digitos->sig == NULL && n.digitos->info == 0;
}

/* Deja n con el valor 0 */
static void poner_cero(NumGrande *n) {
    n->digitos = Crear_Lista();
    n->signo = 1;
    ng_normalizar(n);
}

/* Resta b del resto sin crear nodos nuevos: resto = resto - b.
   Requiere |resto| >= |b|, que es justo la condición del while que la llama.
   Al terminar puede haber ceros sobrantes, que se quitan con ng_normalizar. */
static void restar_en_lugar(NumGrande *resto, NumGrande b) {
    struct nodo *p = resto->digitos;
    struct nodo *q = b.digitos;
    int prestamo = 0;

    while (p != NULL && (q != NULL || prestamo != 0)) {
        int d = p->info - prestamo;
        if (q != NULL) {                     /* si b ya se acabó, cuenta como 0 */
            d -= q->info;
            q = q->sig;
        }
        if (d < 0) {                         /* no alcanza: pedimos prestado */
            d += 10;
            prestamo = 1;
        } else {
            prestamo = 0;
        }
        p->info = d;
        p = p->sig;
    }
    ng_normalizar(resto);
}

/* División entera con signo: a / b
   Guarda el cociente en *cociente y, si residuo no es NULL, el residuo en *residuo.
   Devuelve 1 si se pudo dividir y 0 si b vale 0 (en ese caso ambos quedan en 0).

   Se usa la división larga que se hace a mano: se bajan los dígitos de a
   uno por uno, del más significativo al menos significativo, y se cuenta
   cuántas veces cabe b en lo que se lleva acumulado (siempre de 0 a 9 veces).

   Ejemplo: 1234 / 5
     bajo 1  ->  1: cabe 0 veces  -> cociente 0, resto 1
     bajo 2  -> 12: cabe 2 veces  -> cociente 2, resto 2
     bajo 3  -> 23: cabe 4 veces  -> cociente 4, resto 3
     bajo 4  -> 34: cabe 6 veces  -> cociente 6, resto 4
     resultado: 1234 / 5 = 246, residuo 4

   Los signos siguen la regla del lenguaje C (se trunca hacia el cero):
     el cociente es negativo si los signos son distintos y
     el residuo tiene el signo de a. Así siempre se cumple a = b*q + r.
     Ejemplo: -7 / 2 = -3, residuo -1  porque  2*(-3) + (-1) = -7 */
int ng_dividir(NumGrande a, NumGrande b, NumGrande *cociente, NumGrande *residuo) {
    NumGrande q, resto;

    if (es_cero(b)) {
        poner_cero(cociente);
        if (residuo != NULL)
            poner_cero(residuo);
        return 0;
    }

    /* La lista de a va de unidades a millares. Para bajar los dígitos del
       más significativo al menos significativo se copia al revés. */
    struct nodo *alreves = Crear_Lista();
    for (struct nodo *p = a.digitos; p != NULL; p = p->sig)
        Insertar_Principio(&alreves, p->info);

    q.digitos = Crear_Lista();
    q.signo = 1;
    poner_cero(&resto);

    for (struct nodo *p = alreves; p != NULL; p = p->sig) {
        /* "Bajar" un dígito es resto = resto * 10 + dígito.
           Como el primer nodo son las unidades, basta con insertarlo al principio. */
        Insertar_Principio(&resto.digitos, p->info);
        ng_normalizar(&resto);               /* si resto era 0, quita el 0 sobrante */

        int veces = 0;                       /* cuántas veces cabe b en el resto */
        while (ng_comparar_magnitud(resto, b) >= 0) {
            restar_en_lugar(&resto, b);
            veces++;
        }

        /* Los dígitos del cociente salen del más significativo al menos
           significativo; insertarlos al principio deja las unidades primero. */
        Insertar_Principio(&q.digitos, veces);
    }
    Eliminar_Lista(&alreves);

    q.signo = a.signo * b.signo;
    ng_normalizar(&q);                       /* quita ceros a la izquierda y evita -0 */
    *cociente = q;

    if (residuo != NULL) {
        resto.signo = a.signo;
        ng_normalizar(&resto);
        *residuo = resto;
    } else {
        ng_liberar(&resto);
    }
    return 1;
}
