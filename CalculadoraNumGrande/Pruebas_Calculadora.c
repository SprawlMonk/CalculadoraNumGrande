/*
 * Pruebas_Calculadora.c
 * Pruebas de las funciones de Calculadora.c (no necesitan interfaz gráfica).
 *
 * Compilar:  make pruebas_calc
 * Ejecutar:  ./pruebas_calc
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Calculadora.h"

static int pruebas = 0;
static int fallas = 0;

static void registrar(int ok, const char *descripcion) {
    pruebas++;
    if (!ok)
        fallas++;
    printf("%-6s %s\n", ok ? "OK" : "FALLA", descripcion);
}

/* Operación que debe salir bien */
static void probar(const char *a, char op, const char *b, const char *esperado, const char *residuo) {
    char desc[200];
    CalcResultado r = calc_operar(a, op, b);
    int ok = r.estado == CALC_OK
          && r.resultado != NULL && strcmp(r.resultado, esperado) == 0
          && ((residuo == NULL && r.residuo == NULL)
              || (residuo != NULL && r.residuo != NULL && strcmp(r.residuo, residuo) == 0));
    snprintf(desc, sizeof desc, "\"%s\" %c \"%s\" = %s%s%s", a, op, b,
             r.resultado ? r.resultado : "(nada)",
             r.residuo ? ", residuo " : "", r.residuo ? r.residuo : "");
    registrar(ok, desc);
    calc_liberar(&r);
}

/* Operación que debe dar un error */
static void probar_error(const char *a, char op, const char *b, CalcEstado esperado) {
    char desc[300];
    CalcResultado r = calc_operar(a, op, b);
    int ok = r.estado == esperado && r.resultado == NULL && r.mensaje[0] != '\0';
    snprintf(desc, sizeof desc, "\"%s\" %c \"%s\" -> %s", a, op, b, r.mensaje);
    registrar(ok, desc);
    calc_liberar(&r);
}

/* Revisa el texto exacto del mensaje de error para el número A */
static void probar_mensaje(const char *a, const char *esperado) {
    char desc[300];
    CalcResultado r = calc_operar(a, '+', "1");
    int ok = strcmp(r.mensaje, esperado) == 0;
    snprintf(desc, sizeof desc, "\"%s\" -> %s", a, r.mensaje);
    registrar(ok, desc);
    calc_liberar(&r);
}

int main(void) {
    printf("=== Operaciones ===\n");
    probar("999", '+', "1", "1000", NULL);
    probar("1000", '-', "999", "1", NULL);
    probar("123", '*', "45", "5535", NULL);
    probar("1234", '/', "5", "246", "4");
    probar("1234", '%', "5", "4", NULL);
    probar("-7", '/', "2", "-3", "-1");
    probar("-7", '%', "2", "-1", NULL);
    probar("-25", '-', "-25", "0", NULL);

    printf("\n=== Texto pegado con espacios y saltos de línea ===\n");
    probar("  12 345\n678 ", '+', "\t1", "12345679", NULL);
    probar("- 5", '*', "+ 3", "-15", NULL);
    probar("1\xC2\xA0" "000", '+', "1", "1001", NULL);                 /* espacio duro de páginas web */
    probar("1\xE2\x80\xAF" "000", '+', "1", "1001", NULL);          /* espacio fino */

    printf("\n=== Signo menos de la calculadora (−) ===\n");
    probar("−5", '+', "1", "-4", NULL);
    probar("10", '-', "−3", "13", NULL);
    probar("− 2", '*', "−3", "6", NULL);

    printf("\n=== Errores ===\n");
    probar_error("", '+', "5", CALC_A_VACIO);
    probar_error("   ", '+', "5", CALC_A_VACIO);
    probar_error("-", '+', "5", CALC_A_VACIO);
    probar_error("5", '+', "", CALC_B_VACIO);
    probar_error("12a3", '+', "5", CALC_A_INVALIDO);
    probar_error("5", '*', "1.5", CALC_B_INVALIDO);
    probar_error("5", '*', "3-2", CALC_B_INVALIDO);
    probar_error("5", '/', "0", CALC_DIV_CERO);
    probar_error("5", '%', "-000", CALC_DIV_CERO);
    probar_error("5", '^', "2", CALC_OP_INVALIDA);
    probar_error("5", '\0', "2", CALC_OP_INVALIDA);
    probar_error("5 -", '+', "1", CALC_A_INVALIDO);              /* signo al final */
    probar_error("--5", '+', "1", CALC_A_INVALIDO);              /* dos signos */
    probar_error("−−5", '+', "1", CALC_A_INVALIDO);

    printf("\n=== Mensajes de error con acentos y posición en pantalla ===\n");
    probar_mensaje("12ñ3", "El número A tiene un carácter no válido («ñ») en la posición 3.");
    probar_mensaje("12 a3", "El número A tiene un carácter no válido («a») en la posición 4.");
    probar_mensaje("€5", "El número A tiene un carácter no válido («€») en la posición 1.");
    probar_mensaje("5 + 3", "El número A tiene un carácter no válido («+») en la posición 3.");

    printf("\n=== Funciones de apoyo ===\n");
    char *s = calc_limpiar(" 1 2\n3\t");
    registrar(strcmp(s, "123") == 0, "calc_limpiar(\" 1 2\\n3\\t\") = \"123\"");
    free(s);
    registrar(calc_contar_digitos("-12345") == 5, "calc_contar_digitos(\"-12345\") = 5");
    registrar(calc_contar_digitos("") == 0, "calc_contar_digitos(\"\") = 0");

    int pos = -1;
    registrar(calc_es_numero("+42", NULL) == 1, "calc_es_numero(\"+42\") = 1");
    registrar(calc_es_numero("4x2", &pos) == 0 && pos == 2, "calc_es_numero(\"4x2\") = 0, posición 2");
    registrar(calc_es_numero("4 ñ", &pos) == 0 && pos == 3, "calc_es_numero(\"4 ñ\") = 0, posición 3 (cuenta caracteres, no bytes)");
    registrar(calc_es_numero("−42", NULL) == 1, "calc_es_numero(\"−42\") = 1");
    s = calc_limpiar("−1\xC2\xA0" "234");
    registrar(strcmp(s, "-1234") == 0, "calc_limpiar(\"−1 234\") = \"-1234\"");
    free(s);
    registrar(calc_es_numero("", &pos) == 0 && pos == 0, "calc_es_numero(\"\") = 0, posición 0");

    printf("\nPruebas: %d   Fallas: %d\n", pruebas, fallas);
    return fallas != 0;
}
