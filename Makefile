# Makefile de la calculadora de números grandes
#
#   make               crea la calculadora gráfica (./calculadora)
#   make ejecutar      crea la calculadora y la abre
#   make instalar-gtk  instala GTK 3 en Debian/Ubuntu (pide contraseña)
#   make test          crea y ejecuta todas las pruebas (no necesitan GTK)
#   make estres        crea la prueba de estrés; se ejecuta con ./estres
#                      (./estres 60% o ./estres 512 para cambiar el límite de memoria)
#   make todo          crea la calculadora y todos los programas de prueba
#   make clean         borra lo generado

CC = gcc
CFLAGS = -g -Wall -Wextra -std=c11

# GTK 3 solo se necesita para la interfaz gráfica (Interfaz.c)
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0 2>/dev/null)
GTK_LIBS   = $(shell pkg-config --libs gtk+-3.0 2>/dev/null)

# Módulos del TDA de números grandes
TDA = NumGrande.o Multiplicacion.o Division.o Listas.o

PRUEBAS = pruebas pruebas_mult pruebas_div pruebas_calc prueba_tda estres

# Reglas explicitas

# Objetivo por omisión: la calculadora
calculadora: Interfaz.o Calculadora.o $(TDA)
	$(CC) $(CFLAGS) -o $@ $^ $(GTK_LIBS)
	@echo ""
	@echo "Listo. Abre la calculadora con:  ./calculadora"

# Interfaz.c es el único archivo que usa GTK; antes de compilarlo se revisa que esté instalado
Interfaz.o: Interfaz.c Calculadora.h
	@command -v pkg-config >/dev/null 2>&1 && pkg-config --exists gtk+-3.0 || { \
		echo ""; \
		echo "No se encontró GTK 3, que necesita la calculadora gráfica."; \
		echo "Instálalo con:  make instalar-gtk"; \
		echo "  (o a mano:    sudo apt install libgtk-3-dev pkg-config)"; \
		echo ""; \
		exit 1; }
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c -o $@ $<

ejecutar: calculadora
	./calculadora

instalar-gtk:
	sudo apt update
	sudo apt install -y libgtk-3-dev pkg-config

todo: calculadora $(PRUEBAS)

# Compila y ejecuta todas las pruebas
test: pruebas pruebas_mult pruebas_div pruebas_calc
	./pruebas && ./pruebas_mult && ./pruebas_div && ./pruebas_calc

pruebas: Pruebas.o NumGrande.o Listas.o
	$(CC) $(CFLAGS) -o $@ $^

pruebas_mult: Pruebas_Multiplicacion.o Multiplicacion.o NumGrande.o Listas.o
	$(CC) $(CFLAGS) -o $@ $^

# La división usa la multiplicación para verificar a = b*q + r
pruebas_div: Pruebas_Division.o Division.o Multiplicacion.o NumGrande.o Listas.o
	$(CC) $(CFLAGS) -o $@ $^

pruebas_calc: Pruebas_Calculadora.o Calculadora.o $(TDA)
	$(CC) $(CFLAGS) -o $@ $^

# Prueba de estrés: llena la memoria con potencias de 2 (no se ejecuta en make test)
estres: Estres.o $(TDA)
	$(CC) $(CFLAGS) -o $@ $^

prueba_tda: prueba_tda.o Listas.o
	$(CC) $(CFLAGS) -o $@ $^

clean:
	$(RM) *.o calculadora $(PRUEBAS)

# Reglas implicitas

Listas.o: Listas.c Listas.h
NumGrande.o: NumGrande.c NumGrande.h Listas.h
Multiplicacion.o: Multiplicacion.c NumGrande.h Listas.h
Division.o: Division.c NumGrande.h Listas.h
Calculadora.o: Calculadora.c Calculadora.h NumGrande.h Listas.h
Pruebas.o: Pruebas.c NumGrande.h Listas.h
Pruebas_Multiplicacion.o: Pruebas_Multiplicacion.c NumGrande.h Listas.h
Pruebas_Division.o: Pruebas_Division.c NumGrande.h Listas.h
Pruebas_Calculadora.o: Pruebas_Calculadora.c Calculadora.h
Estres.o: Estres.c NumGrande.h Listas.h
prueba_tda.o: prueba_tda.c Listas.h

.PHONY: ejecutar instalar-gtk todo test clean
