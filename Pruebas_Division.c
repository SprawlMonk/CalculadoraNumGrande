/*
 * Pruebas_Division.c
 * Pruebas de ng_dividir (Division.c).
 *
 * Compilar:  make pruebas_div
 * Ejecutar:  ./pruebas_div
 * El programa termina con código 0 si todas las pruebas pasan.
 *
 * Regla de signos que se prueba (la misma que / y % en C):
 *   - el cociente se trunca hacia el cero;
 *   - el residuo tiene el signo del dividendo (o es 0);
 *   - siempre se cumple a = b*q + r con |r| < |b|.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "NumGrande.h"

static int pruebas = 0;
static int fallas = 0;

/* ---------- Utilidades ---------- */

/* Generador pseudoaleatorio xorshift64 con semilla fija.
   Se usa en lugar de rand() porque RAND_MAX cambia entre sistemas
   (en Windows es 32767) y así las pruebas son iguales en cualquier máquina. */
static unsigned long long estado = 88172645463325252ULL;
static unsigned long long aleatorio(void) {
    estado ^= estado << 13;
    estado ^= estado >> 7;
    estado ^= estado << 17;
    return estado;
}

/* Crea un texto con 'inicio' seguido de n veces el carácter c.
   Ejemplo: repetir("1", '0', 3) -> "1000" */
static char *repetir(const char *inicio, char c, int n) {
    size_t li = strlen(inicio);
    char *s = malloc(li + n + 1);
    if (s == NULL) { fprintf(stderr, "Sin memoria\n"); exit(EXIT_FAILURE); }
    strcpy(s, inicio);
    memset(s + li, c, n);
    s[li + n] = '\0';
    return s;
}

/* Crea un número aleatorio de n dígitos (sin ceros a la izquierda).
   Si con_signo es 1, la mitad de las veces sale negativo. */
static char *numero_aleatorio(int n, int con_signo) {
    int neg = con_signo && (aleatorio() % 2 == 0);
    char *s = malloc(n + neg + 1);
    if (s == NULL) { fprintf(stderr, "Sin memoria\n"); exit(EXIT_FAILURE); }
    int i = 0;
    if (neg)
        s[i++] = '-';
    s[i++] = '1' + aleatorio() % 9;              /* primer dígito de 1 a 9 */
    for (int k = 1; k < n; k++)
        s[i++] = '0' + aleatorio() % 10;
    s[i] = '\0';
    return s;
}

/* Muestra un texto largo abreviado para que no llene la pantalla */
static void mostrar(const char *s) {
    size_t n = strlen(s);
    if (n <= 30)
        printf("%s", s);
    else
        printf("%.10s...%s (%zu dígitos)", s, s + n - 10, n);
}

/* Convierte un texto en NumGrande; si es inválido detiene el programa,
   porque eso sería un error en la prueba, no en el TDA */
static NumGrande leer(const char *s) {
    NumGrande n;
    if (!ng_desde_cadena(s, &n)) {
        fprintf(stderr, "Error en la prueba: \"%s\" no es un número válido\n", s);
        exit(EXIT_FAILURE);
    }
    return n;
}

/* Indica si dos números grandes tienen el mismo valor */
static int iguales(NumGrande a, NumGrande b) {
    char *sa = ng_a_cadena(a);
    char *sb = ng_a_cadena(b);
    int r = strcmp(sa, sb) == 0;
    free(sa);
    free(sb);
    return r;
}

static int es_cero(NumGrande n) {
    return n.digitos->sig == NULL && n.digitos->info == 0;
}

/* Registra el resultado de una prueba */
static void registrar(int ok) {
    pruebas++;
    if (!ok)
        fallas++;
}

/* Comprueba las tres condiciones que debe cumplir cualquier división:
   1) a = b*q + r
   2) |r| < |b|
   3) r = 0 o r tiene el signo de a
   Devuelve 1 si se cumplen todas. */
static int division_valida(NumGrande a, NumGrande b, NumGrande q, NumGrande r) {
    NumGrande bq = ng_multiplicar(b, q);
    NumGrande rec = ng_sumar(bq, r);
    int ok = iguales(rec, a)
          && ng_comparar_magnitud(r, b) < 0
          && (es_cero(r) || r.signo == a.signo);
    ng_liberar(&bq);
    ng_liberar(&rec);
    return ok;
}

/* ---------- Prueba de un caso con resultado conocido ---------- */
static void probar(const char *x, const char *y, const char *q_esp, const char *r_esp) {
    NumGrande a = leer(x), b = leer(y), q, r;
    int pudo = ng_dividir(a, b, &q, &r);
    char *sq = ng_a_cadena(q);
    char *sr = ng_a_cadena(r);
    int ok = pudo && strcmp(sq, q_esp) == 0 && strcmp(sr, r_esp) == 0;

    printf("%-6s ", ok ? "OK" : "FALLA");
    mostrar(x);
    printf(" / ");
    if (y[0] == '-') { printf("("); mostrar(y); printf(")"); } else mostrar(y);
    printf(" = ");
    mostrar(sq);
    printf(", residuo ");
    mostrar(sr);
    if (!ok) {
        printf("   [se esperaba ");
        mostrar(q_esp);
        printf(", residuo ");
        mostrar(r_esp);
        printf("]");
    }
    printf("\n");
    registrar(ok);

    free(sq); free(sr);
    ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
}

/* ---------- División entre cero ----------
   Debe devolver 0 y dejar el cociente y el residuo en 0 */
static void probar_entre_cero(const char *x, const char *y) {
    NumGrande a = leer(x), b = leer(y), q, r;
    int pudo = ng_dividir(a, b, &q, &r);
    int ok = !pudo && es_cero(q) && es_cero(r);

    printf("%-6s %s / %s -> ng_dividir devolvió %d (se espera 0, cociente y residuo en 0)\n",
           ok ? "OK" : "FALLA", x, y, pudo);
    registrar(ok);
    ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
}

/* ---------- Residuo NULL ----------
   Si no se pide el residuo, el cociente debe salir igual */
static void probar_sin_residuo(const char *x, const char *y, const char *q_esp) {
    NumGrande a = leer(x), b = leer(y), q;
    int pudo = ng_dividir(a, b, &q, NULL);
    char *sq = ng_a_cadena(q);
    int ok = pudo && strcmp(sq, q_esp) == 0;

    printf("%-6s %s / %s = %s (sin pedir residuo)\n", ok ? "OK" : "FALLA", x, y, sq);
    registrar(ok);
    free(sq);
    ng_liberar(&a); ng_liberar(&b); ng_liberar(&q);
}

/* ---------- Los datos de entrada no deben cambiar ---------- */
static void probar_no_modifica(void) {
    NumGrande a = leer("-123456789"), b = leer("1000"), q, r;
    ng_dividir(a, b, &q, &r);
    char *sa = ng_a_cadena(a);
    char *sb = ng_a_cadena(b);
    int ok = strcmp(sa, "-123456789") == 0 && strcmp(sb, "1000") == 0;

    printf("%-6s a y b quedan sin cambios después de dividir (a = %s, b = %s)\n",
           ok ? "OK" : "FALLA", sa, sb);
    registrar(ok);
    free(sa); free(sb);
    ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
}

/* ---------- Identidad a = b*q + r con números grandes aleatorios ---------- */
static void probar_identidad(int casos, int max_a, int max_b) {
    int malos = 0;
    for (int i = 0; i < casos; i++) {
        char *sx = numero_aleatorio(1 + aleatorio() % max_a, 1);
        char *sy = numero_aleatorio(1 + aleatorio() % max_b, 1);
        NumGrande a = leer(sx), b = leer(sy), q, r;

        ng_dividir(a, b, &q, &r);
        if (!division_valida(a, b, q, r)) {
            if (malos < 5) {
                printf("       falla con a = "); mostrar(sx);
                printf(", b = "); mostrar(sy); printf("\n");
            }
            malos++;
        }
        free(sx); free(sy);
        ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
    }
    printf("%-6s a = b*q + r, |r| < |b| y signo de r (%d casos, a hasta %d dígitos, b hasta %d; %d fallas)\n",
           malos ? "FALLA" : "OK", casos, max_a, max_b, malos);
    registrar(malos == 0);
}

/* ---------- (a*b)/b = a, residuo 0 ---------- */
static void probar_inversa(int casos, int max_digitos) {
    int malos = 0;
    for (int i = 0; i < casos; i++) {
        char *sx = numero_aleatorio(1 + aleatorio() % max_digitos, 1);
        char *sy = numero_aleatorio(1 + aleatorio() % max_digitos, 1);
        NumGrande a = leer(sx), b = leer(sy), q, r;

        NumGrande ab = ng_multiplicar(a, b);
        ng_dividir(ab, b, &q, &r);
        if (!iguales(q, a) || !es_cero(r))
            malos++;

        free(sx); free(sy);
        ng_liberar(&a); ng_liberar(&b); ng_liberar(&ab);
        ng_liberar(&q); ng_liberar(&r);
    }
    printf("%-6s (a*b)/b = a con residuo 0 (%d casos, hasta %d dígitos; %d fallas)\n",
           malos ? "FALLA" : "OK", casos, max_digitos, malos);
    registrar(malos == 0);
}

/* ---------- Comparación con / y % de C ---------- */
static void probar_contra_c(int casos) {
    int malos = 0;
    for (int i = 0; i < casos; i++) {
        /* Dividendo de 1 a 18 dígitos y divisor de 1 a 18 dígitos */
        long long lim_x = 1, lim_y = 1;
        int dx = 1 + aleatorio() % 18, dy = 1 + aleatorio() % 18;
        for (int k = 0; k < dx; k++) lim_x *= 10;
        for (int k = 0; k < dy; k++) lim_y *= 10;
        long long x = (long long)(aleatorio() % (unsigned long long)lim_x);
        long long y = (long long)(aleatorio() % (unsigned long long)lim_y);
        if (y == 0)
            y = 1;
        if (aleatorio() % 2) x = -x;
        if (aleatorio() % 2) y = -y;

        char sx[32], sy[32], eq[32], er[32];
        snprintf(sx, sizeof sx, "%lld", x);
        snprintf(sy, sizeof sy, "%lld", y);
        snprintf(eq, sizeof eq, "%lld", x / y);
        snprintf(er, sizeof er, "%lld", x % y);

        NumGrande a = leer(sx), b = leer(sy), q, r;
        ng_dividir(a, b, &q, &r);
        char *sq = ng_a_cadena(q);
        char *sr = ng_a_cadena(r);
        if (strcmp(sq, eq) != 0 || strcmp(sr, er) != 0) {
            if (malos < 5)
                printf("       %s / %s = %s r %s, se esperaba %s r %s\n", sx, sy, sq, sr, eq, er);
            malos++;
        }
        free(sq); free(sr);
        ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
    }
    printf("%-6s %d pares aleatorios comparados contra / y %% de C (%d diferencias)\n",
           malos ? "FALLA" : "OK", casos, malos);
    registrar(malos == 0);
}

/* ---------- Rendimiento ---------- */
static void probar_rendimiento(int la, int lb) {
    char *sx = numero_aleatorio(la, 0);
    char *sy = numero_aleatorio(lb, 0);
    NumGrande a = leer(sx), b = leer(sy), q, r;

    clock_t t0 = clock();
    ng_dividir(a, b, &q, &r);
    double seg = (double)(clock() - t0) / CLOCKS_PER_SEC;

    int ok = division_valida(a, b, q, r);
    printf("%-6s %d dígitos / %d dígitos en %.3f s (cociente de %d dígitos)\n",
           ok ? "OK" : "FALLA", la, lb, seg, Cuenta_nodo(q.digitos));
    registrar(ok);

    free(sx); free(sy);
    ng_liberar(&a); ng_liberar(&b); ng_liberar(&q); ng_liberar(&r);
}

int main(void) {
    printf("=== Casos básicos ===\n");
    probar("6", "3", "2", "0");
    probar("7", "2", "3", "1");
    probar("1234", "5", "246", "4");
    probar("100", "10", "10", "0");
    probar("1000", "7", "142", "6");
    probar("81", "9", "9", "0");
    probar("98765", "123", "802", "119");

    printf("\n=== Casos borde ===\n");
    probar("0", "3", "0", "0");                  /* dividendo 0 */
    probar("0", "-3", "0", "0");                 /* nunca -0 */
    probar("4097", "1", "4097", "0");            /* entre 1 */
    probar("4097", "-1", "-4097", "0");          /* entre -1 */
    probar("999", "999", "1", "0");              /* a = b */
    probar("-999", "999", "-1", "0");
    probar("5", "7", "0", "5");                  /* |a| < |b|: cociente 0 */
    probar("-5", "7", "0", "-5");
    probar("1", "1000000000000000000000", "0", "1");
    probar("0042", "006", "7", "0");             /* ceros a la izquierda en la entrada */

    printf("\n=== Regla de los signos (se trunca hacia el cero, como en C) ===\n");
    probar("7", "2", "3", "1");
    probar("-7", "2", "-3", "-1");
    probar("7", "-2", "-3", "1");
    probar("-7", "-2", "3", "-1");
    probar("-6", "3", "-2", "0");
    probar("6", "-3", "-2", "0");
    probar("-1", "5", "0", "-1");

    printf("\n=== Ceros en el cociente ===\n");
    probar("100005", "5", "20001", "0");
    probar("1000000", "1000", "1000", "0");
    probar("50000001", "5", "10000000", "1");
    probar("9000000009", "9", "1000000001", "0");

    printf("\n=== Cada dígito del cociente de 0 a 9 ===\n");
    probar("987654321", "1", "987654321", "0");
    probar("1111111110", "123456790", "9", "0");
    probar("123456789", "11", "11223344", "5");

    printf("\n=== Números grandes ===\n");
    probar("1219326311370217952237463801111263526900", "98765432109876543210",
           "12345678901234567890", "0");
    probar("1219326311370217952237463801111263526901", "98765432109876543210",
           "12345678901234567890", "1");
    probar("340282366920938463463374607431768211456", "18446744073709551616",  /* 2^128 / 2^64 */
           "18446744073709551616", "0");

    /* 10^1000 / 10^400 = 10^600 */
    char *p1000 = repetir("1", '0', 1000);
    char *p400 = repetir("1", '0', 400);
    char *p600 = repetir("1", '0', 600);
    probar(p1000, p400, p600, "0");

    /* 10^1000 / 9 = 11...1 (1000 unos), residuo 1 */
    char *unos = repetir("", '1', 1000);
    probar(p1000, "9", unos, "1");

    /* (10^1000 + 1) / 10^400 = 10^600, residuo 1 */
    char *p1000mas1 = repetir("1", '0', 1000);
    p1000mas1[1000] = '1';
    probar(p1000mas1, p400, p600, "1");
    free(p1000); free(p400); free(p600); free(unos); free(p1000mas1);

    printf("\n=== División entre cero ===\n");
    probar_entre_cero("5", "0");
    probar_entre_cero("5", "-0");
    probar_entre_cero("0", "0");
    probar_entre_cero("-123", "000");

    printf("\n=== Uso de la función ===\n");
    probar_sin_residuo("1234", "5", "246");
    probar_sin_residuo("-7", "2", "-3");
    probar_no_modifica();

    printf("\n=== Propiedades con números grandes aleatorios ===\n");
    probar_identidad(300, 400, 400);             /* tamaños parecidos */
    probar_identidad(100, 1000, 20);             /* divisor mucho más chico */
    probar_identidad(200, 30, 300);              /* casi siempre |a| < |b| */
    probar_inversa(200, 200);

    printf("\n=== Comparación con la aritmética de C ===\n");
    probar_contra_c(50000);

    printf("\n=== Rendimiento ===\n");
    probar_rendimiento(2000, 1000);
    probar_rendimiento(10000, 5000);
    probar_rendimiento(10000, 3);

    printf("\nPruebas: %d   Fallas: %d\n", pruebas, fallas);
    return fallas != 0;
}
