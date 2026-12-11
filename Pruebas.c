#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "NumGrande.h"

static int fallas = 0;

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

/* Muestra un texto largo abreviado para que no llene la pantalla */
static void mostrar(const char *s) {
    size_t n = strlen(s);
    if (n <= 30)
        printf("%s", s);
    else
        printf("%.10s...%s (%zu dígitos)", s, s + n - 10, n);
}

/* ---------- Pruebas de conversión ---------- */
static void probar(const char *entrada, const char *esperado) {
    NumGrande n;

    if (!ng_desde_cadena(entrada, &n)) {
        printf("%-6s \"%s\" -> inválida\n", esperado ? "FALLA" : "OK", entrada);
        if (esperado)
            fallas++;
        return;
    }

    char *s = ng_a_cadena(n);
    int ok = (esperado != NULL && strcmp(s, esperado) == 0);
    printf("%-6s \"%s\" -> \"%s\"\n", ok ? "OK" : "FALLA", entrada, s);
    if (!ok)
        fallas++;

    free(s);
    ng_liberar(&n);
}

/* ---------- Pruebas de comparación ---------- */
static void probar_comparar(const char *x, const char *y, int esperado) {
    NumGrande a, b;
    ng_desde_cadena(x, &a);
    ng_desde_cadena(y, &b);

    int r = ng_comparar_magnitud(a, b);
    int ok = (r == esperado);
    printf("%-6s |%s| vs |%s| = %d\n", ok ? "OK" : "FALLA", x, y, r);
    if (!ok)
        fallas++;

    ng_liberar(&a);
    ng_liberar(&b);
}

/* ---------- Pruebas de operaciones ----------
   op puede ser:
   'S' = suma de magnitudes     'R' = resta de magnitudes
   '+' = suma con signo         '-' = resta con signo        */
static void probar_op(const char *x, char op, const char *y, const char *esperado) {
    NumGrande a, b, r;
    ng_desde_cadena(x, &a);
    ng_desde_cadena(y, &b);

    switch (op) {
        case 'S': r = ng_sumar_magnitudes(a, b);  break;
        case 'R': r = ng_restar_magnitudes(a, b); break;
        case '+': r = ng_sumar(a, b);             break;
        default:  r = ng_restar(a, b);            break;
    }

    char *s = ng_a_cadena(r);
    int ok = (strcmp(s, esperado) == 0);
    char simbolo = (op == 'S') ? '+' : (op == 'R') ? '-' : op;

    printf("%-6s ", ok ? "OK" : "FALLA");
    mostrar(x);
    printf(" %c ", simbolo);
    if (y[0] == '-') { printf("("); mostrar(y); printf(")"); } else mostrar(y);
    printf(" = ");
    mostrar(s);
    printf("\n");
    if (!ok)
        fallas++;

    free(s);
    ng_liberar(&a);
    ng_liberar(&b);
    ng_liberar(&r);
}

int main(void) {
    printf("=== Conversión texto <-> lista ===\n");
    probar("4097", "4097");
    probar("0007", "7");
    probar("0000", "0");
    probar("-0", "0");
    probar("-25", "-25");
    probar("+12", "12");
    probar("12a3", NULL);
    probar("-", NULL);

    printf("\n=== Comparación de magnitudes ===\n");
    probar_comparar("100", "99", 1);
    probar_comparar("99", "100", -1);
    probar_comparar("123", "123", 0);
    probar_comparar("123", "124", -1);
    probar_comparar("200", "199", 1);
    probar_comparar("-500", "20", 1);

    printf("\n=== Suma de magnitudes ===\n");
    probar_op("999", 'S', "1", "1000");
    probar_op("0", 'S', "0", "0");
    probar_op("5", 'S', "7", "12");
    probar_op("123", 'S', "9877", "10000");

    char *n20 = repetir("", '9', 20);
    char *e20 = repetir("1", '0', 20);
    probar_op(n20, 'S', "1", e20);                 /* caso 13 del PDF */
    free(n20);
    free(e20);

    char *n10k = repetir("", '9', 10000);
    char *e10k = repetir("1", '0', 10000);
    probar_op(n10k, 'S', "1", e10k);               /* caso 16 del PDF */
    free(n10k);
    free(e10k);

    printf("\n=== Resta de magnitudes (el mayor menos el menor) ===\n");
    probar_op("1000", 'R', "1", "999");            /* préstamo en cadena */
    probar_op("1000", 'R', "999", "1");
    probar_op("5", 'R', "5", "0");
    probar_op("500", 'R', "1", "499");
    probar_op("1234", 'R', "234", "1000");

    char *c50 = repetir("1", '0', 50);
    char *n50 = repetir("", '9', 50);
    probar_op(c50, 'R', "1", n50);                 /* caso 14 del PDF */
    free(c50);
    free(n50);

    printf("\n=== Suma y resta con signo (casos del PDF) ===\n");
    probar_op("999", '+', "1", "1000");            /* caso 1 */
    probar_op("1000", '-', "1", "999");            /* caso 2 */
    probar_op("1000", '-', "999", "1");            /* caso 3 */
    probar_op("5", '-', "5", "0");                 /* caso 4 */
    probar_op("123", '-', "456", "-333");          /* caso 5 */
    probar_op("-25", '+', "10", "-15");            /* caso 6 */
    probar_op("-25", '-', "-25", "0");             /* caso 7: nunca -0 */

    printf("\n=== Otras combinaciones de signos ===\n");
    probar_op("25", '+', "-10", "15");
    probar_op("-5", '+', "-7", "-12");
    probar_op("7", '-', "-3", "10");
    probar_op("-7", '-', "3", "-10");
    probar_op("0", '-', "5", "-5");
    probar_op("-8", '+', "8", "0");

    printf("\nFallas: %d\n", fallas);
    return fallas != 0;
}
