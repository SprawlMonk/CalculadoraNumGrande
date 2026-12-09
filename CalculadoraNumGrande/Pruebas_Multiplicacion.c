/*
 * Pruebas_Multiplicacion.c
 * Pruebas de ng_multiplicar (Multiplicacion.c).
 *
 * Compilar:  make pruebas_mult
 * Ejecutar:  ./pruebas_mult
 * El programa termina con código 0 si todas las pruebas pasan.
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

/* Registra el resultado de una prueba */
static void registrar(int ok) {
    pruebas++;
    if (!ok)
        fallas++;
}

/* (10^n - 1)^2 = 99...9 8 00...0 1   (n-1 nueves, un 8, n-1 ceros, un 1)
   Ejemplo con n = 3: 999 * 999 = 998001 */
static char *cuadrado_de_nueves(int n) {
    char *s = malloc(2 * n + 1);
    if (s == NULL) { fprintf(stderr, "Sin memoria\n"); exit(EXIT_FAILURE); }
    memset(s, '9', n - 1);
    s[n - 1] = '8';
    memset(s + n, '0', n - 1);
    s[2 * n - 1] = '1';
    s[2 * n] = '\0';
    return s;
}

/* ---------- Prueba de un caso con resultado conocido ---------- */
static void probar(const char *x, const char *y, const char *esperado) {
    NumGrande a = leer(x);
    NumGrande b = leer(y);
    NumGrande r = ng_multiplicar(a, b);
    char *s = ng_a_cadena(r);
    int ok = strcmp(s, esperado) == 0;

    printf("%-6s ", ok ? "OK" : "FALLA");
    mostrar(x);
    printf(" * ");
    if (y[0] == '-') { printf("("); mostrar(y); printf(")"); } else mostrar(y);
    printf(" = ");
    mostrar(s);
    if (!ok) {
        printf("   [se esperaba ");
        mostrar(esperado);
        printf("]");
    }
    printf("\n");
    registrar(ok);

    free(s);
    ng_liberar(&a);
    ng_liberar(&b);
    ng_liberar(&r);
}

/* ---------- Propiedades algebraicas con números grandes aleatorios ---------- */
static void probar_propiedades(int casos, int max_digitos) {
    int f_conm = 0, f_neutro = 0, f_cero = 0, f_asoc = 0, f_dist = 0, f_signo = 0;
    NumGrande uno = leer("1");
    NumGrande cero = leer("0");

    for (int i = 0; i < casos; i++) {
        char *sx = numero_aleatorio(1 + aleatorio() % max_digitos, 1);
        char *sy = numero_aleatorio(1 + aleatorio() % max_digitos, 1);
        char *sz = numero_aleatorio(1 + aleatorio() % max_digitos, 1);
        NumGrande a = leer(sx), b = leer(sy), c = leer(sz);

        /* Conmutativa: a*b = b*a */
        NumGrande ab = ng_multiplicar(a, b);
        NumGrande ba = ng_multiplicar(b, a);
        if (!iguales(ab, ba)) f_conm++;

        /* Neutro: a*1 = a */
        NumGrande a1 = ng_multiplicar(a, uno);
        if (!iguales(a1, a)) f_neutro++;

        /* Cero: a*0 = 0 (y nunca -0) */
        NumGrande a0 = ng_multiplicar(a, cero);
        if (!iguales(a0, cero) || a0.signo != 1) f_cero++;

        /* Asociativa: (a*b)*c = a*(b*c) */
        NumGrande ab_c = ng_multiplicar(ab, c);
        NumGrande bc = ng_multiplicar(b, c);
        NumGrande a_bc = ng_multiplicar(a, bc);
        if (!iguales(ab_c, a_bc)) f_asoc++;

        /* Distributiva: a*(b+c) = a*b + a*c */
        NumGrande b_mas_c = ng_sumar(b, c);
        NumGrande izq = ng_multiplicar(a, b_mas_c);
        NumGrande ac = ng_multiplicar(a, c);
        NumGrande der = ng_sumar(ab, ac);
        if (!iguales(izq, der)) f_dist++;

        /* Regla de los signos: signo(a*b) = signo(a) * signo(b) */
        if (ab.signo != a.signo * b.signo) f_signo++;

        free(sx); free(sy); free(sz);
        ng_liberar(&a); ng_liberar(&b); ng_liberar(&c);
        ng_liberar(&ab); ng_liberar(&ba); ng_liberar(&a1); ng_liberar(&a0);
        ng_liberar(&ab_c); ng_liberar(&bc); ng_liberar(&a_bc);
        ng_liberar(&b_mas_c); ng_liberar(&izq); ng_liberar(&ac); ng_liberar(&der);
    }

    printf("%-6s conmutativa    a*b = b*a          (%d casos, %d fallas)\n", f_conm ? "FALLA" : "OK", casos, f_conm);
    printf("%-6s neutro         a*1 = a            (%d casos, %d fallas)\n", f_neutro ? "FALLA" : "OK", casos, f_neutro);
    printf("%-6s cero           a*0 = 0            (%d casos, %d fallas)\n", f_cero ? "FALLA" : "OK", casos, f_cero);
    printf("%-6s asociativa     (a*b)*c = a*(b*c)  (%d casos, %d fallas)\n", f_asoc ? "FALLA" : "OK", casos, f_asoc);
    printf("%-6s distributiva   a*(b+c) = a*b+a*c  (%d casos, %d fallas)\n", f_dist ? "FALLA" : "OK", casos, f_dist);
    printf("%-6s signos         signo(a*b)         (%d casos, %d fallas)\n", f_signo ? "FALLA" : "OK", casos, f_signo);
    registrar(!f_conm); registrar(!f_neutro); registrar(!f_cero);
    registrar(!f_asoc); registrar(!f_dist); registrar(!f_signo);

    ng_liberar(&uno);
    ng_liberar(&cero);
}

/* ---------- Comparación con la multiplicación de C ----------
   Si |x| y |y| son menores que 3 000 000 000, el producto es menor
   que 9 * 10^18 y cabe en un long long, así que C da la respuesta exacta. */
static void probar_contra_c(int casos) {
    int malos = 0;
    for (int i = 0; i < casos; i++) {
        /* Se varía el tamaño para probar números de 1 a 10 dígitos */
        long long lim_x = 1, lim_y = 1;
        int dx = 1 + aleatorio() % 9, dy = 1 + aleatorio() % 9;
        for (int k = 0; k < dx; k++) lim_x *= 10;
        for (int k = 0; k < dy; k++) lim_y *= 10;
        long long x = (long long)(aleatorio() % (unsigned long long)lim_x);
        long long y = (long long)(aleatorio() % (unsigned long long)lim_y);
        if (aleatorio() % 2) x = -x;
        if (aleatorio() % 2) y = -y;

        char sx[32], sy[32], esperado[32];
        snprintf(sx, sizeof sx, "%lld", x);
        snprintf(sy, sizeof sy, "%lld", y);
        snprintf(esperado, sizeof esperado, "%lld", x * y);

        NumGrande a = leer(sx), b = leer(sy);
        NumGrande r = ng_multiplicar(a, b);
        char *s = ng_a_cadena(r);
        if (strcmp(s, esperado) != 0) {
            if (malos < 5)
                printf("       %s * %s = %s, se esperaba %s\n", sx, sy, s, esperado);
            malos++;
        }
        free(s);
        ng_liberar(&a); ng_liberar(&b); ng_liberar(&r);
    }
    printf("%-6s %d pares aleatorios comparados contra * de C (%d diferencias)\n",
           malos ? "FALLA" : "OK", casos, malos);
    registrar(malos == 0);
}

/* ---------- Rendimiento ---------- */
static void probar_rendimiento(int n) {
    char *nueves = repetir("", '9', n);
    char *esperado = cuadrado_de_nueves(n);
    NumGrande a = leer(nueves);

    clock_t t0 = clock();
    NumGrande r = ng_multiplicar(a, a);
    double seg = (double)(clock() - t0) / CLOCKS_PER_SEC;

    char *s = ng_a_cadena(r);
    int ok = strcmp(s, esperado) == 0;
    printf("%-6s (10^%d - 1)^2 con %d x %d dígitos en %.3f s\n", ok ? "OK" : "FALLA", n, n, n, seg);
    registrar(ok);

    free(s); free(nueves); free(esperado);
    ng_liberar(&a); ng_liberar(&r);
}

int main(void) {
    printf("=== Casos básicos ===\n");
    probar("2", "3", "6");
    probar("123", "45", "5535");
    probar("45", "123", "5535");
    probar("12", "10", "120");
    probar("1", "4097", "4097");
    probar("4097", "1", "4097");
    probar("7", "8", "56");

    printf("\n=== Cero (nunca debe dar -0) ===\n");
    probar("0", "0", "0");
    probar("0", "987654321", "0");
    probar("987654321", "0", "0");
    probar("-5", "0", "0");
    probar("0", "-5", "0");
    probar("-0", "-0", "0");
    probar("0007", "0003", "21");                /* ceros a la izquierda en la entrada */

    printf("\n=== Regla de los signos ===\n");
    probar("12", "12", "144");
    probar("-12", "12", "-144");
    probar("12", "-12", "-144");
    probar("-12", "-12", "144");
    probar("-1", "-1", "1");
    probar("-1", "999", "-999");

    printf("\n=== Acarreos ===\n");
    probar("9", "9", "81");
    probar("99", "99", "9801");
    probar("999", "999", "998001");
    probar("999999", "999999", "999998000001");
    probar("99999", "11111", "1111088889");
    probar("5", "2", "10");                      /* el acarreo crea un dígito nuevo */
    probar("25", "4", "100");
    probar("125", "8", "1000");

    printf("\n=== Ceros en medio de los números ===\n");
    probar("1001", "1001", "1002001");
    probar("10203", "30201", "308140803");
    probar("100000", "100000", "10000000000");

    printf("\n=== Números grandes ===\n");
    probar("12345678901234567890", "98765432109876543210",
           "1219326311370217952237463801111263526900");
    probar("-12345678901234567890", "98765432109876543210",
           "-1219326311370217952237463801111263526900");
    probar("18446744073709551616", "18446744073709551616",    /* 2^64 * 2^64 = 2^128 */
           "340282366920938463463374607431768211456");

    /* 10^500 * 10^700 = 10^1200 */
    char *p500 = repetir("1", '0', 500);
    char *p700 = repetir("1", '0', 700);
    char *p1200 = repetir("1", '0', 1200);
    probar(p500, p700, p1200);
    free(p500); free(p700); free(p1200);

    /* (10^50 - 1)^2 y (10^1000 - 1)^2 */
    char *n50 = repetir("", '9', 50);
    char *c50 = cuadrado_de_nueves(50);
    probar(n50, n50, c50);
    free(n50); free(c50);

    char *n1000 = repetir("", '9', 1000);
    char *c1000 = cuadrado_de_nueves(1000);
    probar(n1000, n1000, c1000);
    free(n1000); free(c1000);

    /* Un número enorme por un dígito: (10^2000 - 1) * 9 = 8 99...9 1
       (un 8, 1999 nueves y un 1; igual que 99 * 9 = 891) */
    char *n2000 = repetir("", '9', 2000);
    char *e2000 = repetir("8", '9', 2000);       /* "8" + 2000 nueves */
    e2000[2000] = '1';                           /* el último nueve se cambia por 1 */
    probar(n2000, "9", e2000);
    free(n2000); free(e2000);

    printf("\n=== Propiedades algebraicas (números de hasta 300 dígitos) ===\n");
    probar_propiedades(200, 300);

    printf("\n=== Comparación con la aritmética de C ===\n");
    probar_contra_c(50000);

    printf("\n=== Rendimiento ===\n");
    probar_rendimiento(5000);

    printf("\nPruebas: %d   Fallas: %d\n", pruebas, fallas);
    return fallas != 0;
}
