#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>
#include "NumGrande.h"

/* Quita ceros a la izquierda y evita que exista el -0.
   0007 se guarda como 7->0->0->0: los ceros sobrantes quedan al final.
   Se invierte la lista para dejarlos al principio, se quitan en O(1)
   cada uno y se vuelve a invertir. Todo el proceso es O(n). */
void ng_normalizar(NumGrande *n) {
    if (n->digitos == NULL)                     /* lista vacía: la tomamos como 0 */
        Insertar_Principio(&n->digitos, 0);

    Invertir_Lista(&n->digitos);                /* más significativo primero */
    while (n->digitos->sig != NULL && n->digitos->info == 0)
        Eliminar_Principio(&n->digitos);
    Invertir_Lista(&n->digitos);                /* unidades primero otra vez */

    if (n->digitos->sig == NULL && n->digitos->info == 0)
        n->signo = 1;                           /* el cero siempre es positivo */
}

/* Convierte un texto como "-4097" en un NumGrande */
int ng_desde_cadena(const char *s, NumGrande *n) {
    int i = 0;
    n->digitos = Crear_Lista();
    n->signo = 1;

    if (s[i] == '-' || s[i] == '+') {           /* signo opcional al inicio */
        if (s[i] == '-')
            n->signo = -1;
        i++;
    }
    if (s[i] == '\0') {                         /* texto vacío o solo un signo */
        n->signo = 1;
        return 0;
    }

    for (; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) {    /* letra u otro símbolo: inválido */
            Eliminar_Lista(&n->digitos);        /* queda vacío: no hay nada que liberar */
            n->signo = 1;
            return 0;
        }
        /* Insertar al principio deja la lista al revés automáticamente */
        Insertar_Principio(&n->digitos, s[i] - '0');
    }
    ng_normalizar(n);
    return 1;
}

/* Convierte un NumGrande en texto para mostrarlo en pantalla */
char *ng_a_cadena(NumGrande n) {
    int len = Cuenta_nodo(n.digitos);
    int neg = (n.signo < 0);
    char *s = malloc((size_t)(len + neg + 1));  /* +1 para el '\0' final */
    int i = len + neg - 1;

    if (s == NULL) {
        fprintf(stderr, "Error: no hay memoria suficiente para el texto del número.\n");
        exit(EXIT_FAILURE);
    }

    s[len + neg] = '\0';
    /* La lista va de unidades a millares, así que llenamos el texto de derecha a izquierda */
    for (struct nodo *p = n.digitos; p != NULL; p = p->sig)
        s[i--] = (char)('0' + p->info);
    if (neg)
        s[0] = '-';
    return s;
}

/* Libera toda la memoria del número */
void ng_liberar(NumGrande *n) {
    Eliminar_Lista(&n->digitos);
    n->signo = 1;
}

/* Compara los valores absolutos (sin signo) de a y b.
   Devuelve 1 si |a| > |b|, -1 si |a| < |b|, 0 si son iguales.
   Supone que ambos números ya están normalizados. */
int ng_comparar_magnitud(NumGrande a, NumGrande b) {
    int la = Cuenta_nodo(a.digitos);
    int lb = Cuenta_nodo(b.digitos);

    if (la != lb)                       /* el que tiene más dígitos es mayor */
        return (la > lb) ? 1 : -1;

    /* Misma cantidad de dígitos: recorremos de unidades a millares
       y nos quedamos con la ÚLTIMA diferencia encontrada,
       porque esa corresponde al dígito más significativo. */
    int resultado = 0;
    struct nodo *p = a.digitos;
    struct nodo *q = b.digitos;
    while (p != NULL) {
        if (p->info != q->info)
            resultado = (p->info > q->info) ? 1 : -1;
        p = p->sig;
        q = q->sig;
    }
    return resultado;
}

/* Suma los valores absolutos de a y b con propagación de acarreo.
   El resultado siempre es positivo. */
NumGrande ng_sumar_magnitudes(NumGrande a, NumGrande b) {
    NumGrande r;
    r.digitos = Crear_Lista();
    r.signo = 1;

    struct nodo *p = a.digitos;
    struct nodo *q = b.digitos;
    int acarreo = 0;

    /* Seguimos mientras quede algún dígito o acarreo pendiente */
    while (p != NULL || q != NULL || acarreo != 0) {
        int d = acarreo;
        if (p != NULL) { d += p->info; p = p->sig; }   /* si una lista se acaba, */
        if (q != NULL) { d += q->info; q = q->sig; }   /* cuenta como 0          */

        Insertar_Principio(&r.digitos, d % 10);        /* dígito que se queda */
        acarreo = d / 10;                              /* lo que se lleva     */
    }

    Invertir_Lista(&r.digitos);   /* dejamos el resultado con unidades primero */
    ng_normalizar(&r);
    return r;
}

/* Resta los valores absolutos: |a| - |b|, con préstamo.
   IMPORTANTE: requiere que |a| >= |b|. El resultado siempre es positivo. */
NumGrande ng_restar_magnitudes(NumGrande a, NumGrande b) {
    assert(ng_comparar_magnitud(a, b) >= 0);  /* si no, el resultado sería incorrecto */
    NumGrande r;
    r.digitos = Crear_Lista();
    r.signo = 1;

    struct nodo *p = a.digitos;
    struct nodo *q = b.digitos;
    int prestamo = 0;

    while (p != NULL) {                       /* a es el más largo */
        int d = p->info - prestamo;
        if (q != NULL) {                      /* si b ya se acabó, cuenta como 0 */
            d -= q->info;
            q = q->sig;
        }
        if (d < 0) {                          /* no alcanza: pedimos prestado */
            d += 10;
            prestamo = 1;
        } else {
            prestamo = 0;
        }
        Insertar_Principio(&r.digitos, d);
        p = p->sig;
    }

    Invertir_Lista(&r.digitos);
    ng_normalizar(&r);                        /* 1000 - 999 deja 0001 -> 1 */
    return r;
}

/* Suma con signo: a + b */
NumGrande ng_sumar(NumGrande a, NumGrande b) {
    NumGrande r;

    if (a.signo == b.signo) {
        /* Mismo signo: se suman las magnitudes y se conserva el signo.
           (-25) + (-10) = -(25 + 10) = -35 */
        r = ng_sumar_magnitudes(a, b);
        r.signo = a.signo;
    } else if (ng_comparar_magnitud(a, b) >= 0) {
        /* Signos distintos y |a| >= |b|: |a| - |b| con el signo de a.
           25 + (-10) = 15 */
        r = ng_restar_magnitudes(a, b);
        r.signo = a.signo;
    } else {
        /* Signos distintos y |b| > |a|: |b| - |a| con el signo de b.
           (-25) + 10 = -15 */
        r = ng_restar_magnitudes(b, a);
        r.signo = b.signo;
    }

    ng_normalizar(&r);                        /* si dio 0, nunca -0 */
    return r;
}

/* Resta con signo: a - b es lo mismo que a + (-b) */
NumGrande ng_restar(NumGrande a, NumGrande b) {
    b.signo = -b.signo;     /* b es una copia: el número original no cambia */
    return ng_sumar(a, b);
}
