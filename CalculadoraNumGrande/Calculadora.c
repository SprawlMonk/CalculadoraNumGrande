/*
 * Calculadora.c
 * Funciones de la calculadora de números grandes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "Calculadora.h"
#include "NumGrande.h"

/* ---------- Lectura del texto escrito por el usuario ----------
   El texto llega de la interfaz en UTF-8, así que un carácter puede ocupar
   de 1 a 4 bytes (por ejemplo, la ñ ocupa 2 y el signo − ocupa 3).
   Estas funciones avanzan de carácter en carácter, no de byte en byte. */

/* Cuántos bytes ocupa el carácter UTF-8 que empieza en s */
static int largo_utf8(const char *s) {
    unsigned char c = (unsigned char)s[0];
    int n = 1;
    if (c >= 0xF0)      n = 4;
    else if (c >= 0xE0) n = 3;
    else if (c >= 0xC0) n = 2;
    for (int i = 1; i < n; i++)                 /* texto cortado o mal formado */
        if (((unsigned char)s[i] & 0xC0) != 0x80)
            return i;
    return n;
}

/* Si en s hay un espacio, devuelve cuántos bytes ocupa; si no, 0.
   Además de los espacios normales, acepta los espacios especiales
   que suelen venir al pegar desde una página web o un documento. */
static int largo_espacio(const char *s) {
    const unsigned char *u = (const unsigned char *)s;
    if (isspace(u[0]))
        return 1;
    if (u[0] == 0xC2 && u[1] == 0xA0)           /* espacio duro (U+00A0) */
        return 2;
    if (u[0] == 0xE2 && u[1] == 0x80 &&         /* espacios finos (U+2000 a U+200A) */
        ((u[2] >= 0x80 && u[2] <= 0x8A) || u[2] == 0xAF))   /* y U+202F */
        return 3;
    return 0;
}

/* Si en s hay un signo menos, devuelve cuántos bytes ocupa; si no, 0.
   Acepta el guion normal y el signo − (U+2212) que muestra la calculadora. */
static int largo_menos(const char *s) {
    const unsigned char *u = (const unsigned char *)s;
    if (u[0] == '-')
        return 1;
    if (u[0] == 0xE2 && u[1] == 0x88 && u[2] == 0x92)
        return 3;
    return 0;
}

/* Revisa el texto tal como lo escribió el usuario.
   Devuelve 1 si es un número válido. Si no lo es devuelve 0 y guarda en
   *posicion el lugar (contando caracteres desde 1) del primer carácter
   no válido, o 0 si no hay dígitos. Si malo no es NULL, copia ahí ese
   carácter completo (necesita espacio para 5 bytes). */
static int revisar(const char *texto, int *posicion, char *malo) {
    int car = 0;                    /* número de carácter, contando desde 1 */
    int hay_signo = 0, hay_digito = 0;
    size_t i = 0;

    while (texto[i] != '\0') {
        int n;
        car++;
        if ((n = largo_espacio(texto + i)) > 0) {
            i += (size_t)n;                     /* los espacios se ignoran */
            continue;
        }
        n = largo_menos(texto + i);
        if (n == 0 && texto[i] == '+')
            n = 1;
        if (n > 0 && !hay_signo && !hay_digito) {   /* un solo signo, al inicio */
            hay_signo = 1;
            i += (size_t)n;
            continue;
        }
        if (isdigit((unsigned char)texto[i])) {
            hay_digito = 1;
            i++;
            continue;
        }
        /* carácter no válido */
        if (n == 0)
            n = largo_utf8(texto + i);
        if (posicion != NULL)
            *posicion = car;
        if (malo != NULL) {
            memcpy(malo, texto + i, (size_t)n);
            malo[n] = '\0';
        }
        return 0;
    }
    if (!hay_digito) {
        if (posicion != NULL)
            *posicion = 0;
        if (malo != NULL)
            malo[0] = '\0';
        return 0;
    }
    if (posicion != NULL)
        *posicion = -1;
    return 1;
}

char *calc_limpiar(const char *texto) {
    size_t n = strlen(texto);
    char *s = malloc(n + 1);
    if (s == NULL) {
        fprintf(stderr, "Error: no hay memoria suficiente.\n");
        exit(EXIT_FAILURE);
    }
    size_t i = 0, j = 0;
    while (texto[i] != '\0') {
        int largo;
        if ((largo = largo_espacio(texto + i)) > 0) {
            i += (size_t)largo;                 /* se quita */
        } else if ((largo = largo_menos(texto + i)) > 0) {
            s[j++] = '-';                       /* − se cambia por - */
            i += (size_t)largo;
        } else {
            s[j++] = texto[i++];
        }
    }
    s[j] = '\0';
    return s;
}

int calc_contar_digitos(const char *texto) {
    int n = 0;
    for (; *texto != '\0'; texto++)
        if (isdigit((unsigned char)*texto))
            n++;
    return n;
}

int calc_es_numero(const char *texto, int *posicion) {
    int pos;
    int ok = revisar(texto, &pos, NULL);
    if (posicion != NULL)
        *posicion = ok ? -1 : pos;
    return ok;
}

/* Llena el mensaje de error para el número A o B */
static CalcEstado error_numero(CalcResultado *r, const char *texto, char nombre) {
    int pos = 0;
    char malo[5];
    revisar(texto, &pos, malo);
    if (pos == 0) {
        snprintf(r->mensaje, sizeof r->mensaje,
                 "Escribe el número %c.", nombre);
        return (nombre == 'A') ? CALC_A_VACIO : CALC_B_VACIO;
    }
    snprintf(r->mensaje, sizeof r->mensaje,
             "El número %c tiene un carácter no válido («%s») en la posición %d.",
             nombre, malo, pos);
    return (nombre == 'A') ? CALC_A_INVALIDO : CALC_B_INVALIDO;
}

CalcResultado calc_operar(const char *texto_a, char op, const char *texto_b) {
    CalcResultado r;
    r.estado = CALC_OK;
    r.resultado = NULL;
    r.residuo = NULL;
    r.mensaje[0] = '\0';
    r.segundos = 0;

    if (strchr("+-*/%", op) == NULL || op == '\0') {
        r.estado = CALC_OP_INVALIDA;
        if (isprint((unsigned char)op))
            snprintf(r.mensaje, sizeof r.mensaje, "Operación desconocida: '%c'.", op);
        else
            snprintf(r.mensaje, sizeof r.mensaje, "Operación desconocida.");
        return r;
    }

    /* Se revisa el texto original para que la posición del error
       coincida con lo que el usuario ve en pantalla */
    if (!revisar(texto_a, NULL, NULL))
        r.estado = error_numero(&r, texto_a, 'A');
    else if (!revisar(texto_b, NULL, NULL))
        r.estado = error_numero(&r, texto_b, 'B');
    if (r.estado != CALC_OK)
        return r;

    char *sa = calc_limpiar(texto_a);
    char *sb = calc_limpiar(texto_b);
    NumGrande a, b, res, resto;
    ng_desde_cadena(sa, &a);                    /* ya sabemos que son válidos */
    ng_desde_cadena(sb, &b);
    free(sa);
    free(sb);

    clock_t inicio = clock();
    switch (op) {
        case '+':
            res = ng_sumar(a, b);
            r.resultado = ng_a_cadena(res);
            ng_liberar(&res);
            break;
        case '-':
            res = ng_restar(a, b);
            r.resultado = ng_a_cadena(res);
            ng_liberar(&res);
            break;
        case '*':
            res = ng_multiplicar(a, b);
            r.resultado = ng_a_cadena(res);
            ng_liberar(&res);
            break;
        case '/':
        case '%':
            if (!ng_dividir(a, b, &res, &resto)) {
                r.estado = CALC_DIV_CERO;
                snprintf(r.mensaje, sizeof r.mensaje, "No se puede dividir entre cero.");
            } else if (op == '/') {
                r.resultado = ng_a_cadena(res);
                r.residuo = ng_a_cadena(resto);
            } else {
                r.resultado = ng_a_cadena(resto);
            }
            ng_liberar(&res);
            ng_liberar(&resto);
            break;
    }
    r.segundos = (double)(clock() - inicio) / CLOCKS_PER_SEC;

    ng_liberar(&a);
    ng_liberar(&b);
    return r;
}

void calc_liberar(CalcResultado *r) {
    free(r->resultado);
    free(r->residuo);
    r->resultado = NULL;
    r->residuo = NULL;
}
