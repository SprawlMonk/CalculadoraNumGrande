#include <stdio.h>
#include "Listas.h"

int main(void) {
    struct nodo *L = Crear_Lista();
    Insertar_Principio(&L, 4);
    Insertar_Principio(&L, 0);
    Insertar_Principio(&L, 9);
    Insertar_Principio(&L, 7);
    Imprimir_Lista(L);
    printf("Nodos: %d\n", Cuenta_nodo(L));
    Eliminar_Lista(&L);
    return 0;
}

