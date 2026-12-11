/*
 * Calculadora.h
 * Funciones de la calculadora de números grandes.
 * No dependen de la interfaz gráfica: reciben y devuelven texto,
 * y por dentro usan el TDA NumGrande.
 */

#ifndef CALCULADORA_H
#define CALCULADORA_H

/* Resultado de revisar o de operar */
typedef enum {
    CALC_OK = 0,
    CALC_A_VACIO,          /* el número A no tiene dígitos            */
    CALC_B_VACIO,          /* el número B no tiene dígitos            */
    CALC_A_INVALIDO,       /* el número A tiene un carácter no válido */
    CALC_B_INVALIDO,       /* el número B tiene un carácter no válido */
    CALC_DIV_CERO,         /* división o módulo entre cero            */
    CALC_OP_INVALIDA       /* operador que la calculadora no conoce   */
} CalcEstado;

/* Lo que devuelve calc_operar.
   Si estado es CALC_OK, resultado tiene el número calculado.
   En la división, residuo tiene además el residuo (en las demás es NULL).
   Si hay error, mensaje explica qué pasó y resultado es NULL. */
typedef struct {
    CalcEstado estado;
    char *resultado;
    char *residuo;
    char mensaje[160];
    double segundos;       /* tiempo que tomó la operación */
} CalcResultado;

/* Operadores disponibles:
   '+' suma, '-' resta, '*' multiplicación,
   '/' división entera (cociente y residuo), '%' módulo (solo el residuo) */
CalcResultado calc_operar(const char *a, char op, const char *b);

/* Libera el texto guardado en un CalcResultado */
void calc_liberar(CalcResultado *r);

/* Deja el texto listo para ng_desde_cadena: quita espacios, tabuladores,
   saltos de línea y espacios especiales (como los que vienen al pegar
   desde una página web), y cambia el signo − por -.
   Hay que hacer free() al texto devuelto. */
char *calc_limpiar(const char *texto);

/* Cuenta los dígitos de un texto (sin contar el signo) */
int calc_contar_digitos(const char *texto);

/* Revisa un texto tal como lo escribió el usuario (puede tener espacios
   y el signo −). Devuelve 1 si es un número válido. Si no lo es, devuelve 0
   y, si posicion no es NULL, guarda en *posicion el lugar del primer carácter
   no válido (contando caracteres desde 1, no bytes), o 0 si no hay dígitos. */
int calc_es_numero(const char *texto, int *posicion);

#endif
