# Calculadora de números grandes

Calculadora en C que suma, resta, multiplica y divide (división entera y módulo)
números enteros de cualquier cantidad de dígitos. Cada número se guarda en una
lista enlazada de dígitos, así que no está limitado por el tamaño de los tipos
de C. La interfaz gráfica está hecha con GTK 3.

Proyecto de la materia de Programación del Tecnológico Nacional de México,
campus San Juan del Río.

## Requisitos

- `gcc` y `make`
- GTK 3 y `pkg-config` (solo para la interfaz gráfica). En Debian/Ubuntu:

  ```sh
  sudo apt install libgtk-3-dev pkg-config
  ```

## Uso

Todo se compila desde la carpeta `CalculadoraNumGrande/`:

```sh
cd CalculadoraNumGrande
make            # crea la calculadora gráfica (./calculadora)
make ejecutar   # la crea y la abre
make test       # compila y ejecuta las pruebas (no necesitan GTK)
make estres     # crea la prueba de estrés (./estres, ./estres 60% o ./estres 512)
make clean      # borra lo generado
```

Las instrucciones de uso de la calculadora están en
[`Manual de usuario.pdf`](Manual%20de%20usuario.pdf).

## Estructura

| Archivo | Contenido |
|---|---|
| `Listas.c/.h` | Lista enlazada de enteros (proporcionada por el profesor) |
| `NumGrande.c/.h` | TDA de número grande: conversión, suma y resta |
| `Multiplicacion.c` | Multiplicación |
| `Division.c` | División entera y residuo |
| `Calculadora.c/.h` | Operaciones sobre texto, independientes de la interfaz |
| `Interfaz.c` | Interfaz gráfica con GTK 3 |
| `Pruebas*.c`, `prueba_tda.c`, `Estres.c` | Pruebas |

## Autores

- Estela Velázquez Hernández
- Gerardo Uribe Alegria
- Mardonio Armando Abreu Torres


Profesor: Dr. Víctor Alberto Gómez Pérez.

## Licencia

Este proyecto se distribuye bajo la licencia MIT; consulta [LICENSE](LICENSE).

Los archivos `Listas.c` y `Listas.h` son obra del Dr. Víctor Alberto Gómez Pérez
y conservan a su autor original.
