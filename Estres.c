/*
 * Estres.c
 * Prueba de estrés del TDA NumGrande con potencias de 2.
 *
 * Calcula 2^0, 2^1, 2^2, ... y GUARDA TODAS en memoria, de modo que el uso
 * de RAM crece sin parar hasta saturarse. En cada paso hace las cuatro
 * operaciones y comprueba los resultados:
 *
 *   suma            2^n = 2^(n-1) + 2^(n-1)      (así se calcula cada potencia)
 *   multiplicación  2^(n-1) * 2 = 2^n
 *   resta           2^n - 2^(n-1) = 2^(n-1)
 *   división        2^n / 2 = 2^(n-1), residuo 0
 *
 * Además verifica cada potencia con datos calculados por otro camino:
 *   - número de dígitos = floor(n * log10(2)) + 1
 *   - últimos 9 dígitos = 2^n mod 10^9
 *
 * Cuando n es potencia de 2 (n = 1024, 2048, 4096, ...) hace también
 * operaciones entre números enormes:
 *   2^(n/2) * 2^(n/2) = 2^n,   2^n / 2^(n/2) = 2^(n/2),
 *   (-2^(n/2)) * 2^(n/2) = -2^n,   2^n - 2^n = 0
 *
 * POR QUÉ HAY UN LÍMITE DE MEMORIA
 * En Linux, malloc casi nunca devuelve NULL aunque la RAM se acabe: el
 * sistema empieza a usar swap (y se congela) o el "OOM killer" mata el
 * programa sin dejarle escribir nada. Para que la saturación sea
 * controlada, el programa fija un límite con setrlimit: al alcanzarlo,
 * malloc devuelve NULL, crea_nodo termina el programa y antes de salir
 * se imprime el reporte.
 *
 * La RAM disponible se toma de /proc/meminfo y, si el programa corre dentro
 * de un grupo con límite propio de memoria (cgroup: Docker, sesiones de
 * systemd, contenedores), se usa lo que quede libre en ese grupo cuando es
 * menor; si no, el sistema mataría el programa antes de llegar al límite.
 *
 * Uso:
 *   ./estres            límite = 85% de la RAM disponible
 *   ./estres 60%        límite = 60% de la RAM disponible
 *   ./estres 512        límite = 512 MB
 *   Ctrl+C              detiene la prueba y muestra el reporte
 */

#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <sys/resource.h>
#include "NumGrande.h"

#define MOD_9 1000000000ULL                 /* 10^9 */
#define LOG10_2 0.301029995663981195213738894724493027L

/* ---------- Estado global (lo usa el reporte final) ---------- */
static NumGrande *potencias = NULL;         /* potencias[k] = 2^k */
static long capacidad = 0;
static volatile long n_actual = -1;         /* última potencia completa */
static long long digitos_guardados = 0;     /* suma de dígitos de todas las potencias */
static long long operaciones = 0;
static long long verificaciones = 0;
static long long fallas = 0;
static long limite_mb = 0;
static struct timespec inicio;
static volatile sig_atomic_t detener = 0;
static int terminado_normal = 0;
static void *reserva = NULL;                /* memoria guardada para poder escribir el reporte */

/* ---------- Utilidades ---------- */

static double segundos(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)(t.tv_sec - inicio.tv_sec) + (double)(t.tv_nsec - inicio.tv_nsec) / 1e9;
}

/* Lee un valor en kB de /proc/self/status o /proc/meminfo (Linux) */
static long leer_kb(const char *archivo, const char *campo) {
    FILE *f = fopen(archivo, "r");
    if (f == NULL)
        return -1;
    char linea[256];
    long valor = -1;
    size_t largo = strlen(campo);
    while (fgets(linea, sizeof linea, f) != NULL) {
        if (strncmp(linea, campo, largo) == 0) {
            valor = atol(linea + largo);
            break;
        }
    }
    fclose(f);
    return valor;
}

static long rss_mb(void) {
    long kb = leer_kb("/proc/self/status", "VmRSS:");
    return kb < 0 ? -1 : kb / 1024;
}

/* Indica si a y b tienen el mismo valor (recorre las listas, no crea texto) */
static int iguales(NumGrande a, NumGrande b) {
    return a.signo == b.signo && ng_comparar_magnitud(a, b) == 0;
}

static int es_cero(NumGrande a) {
    return a.digitos->sig == NULL && a.digitos->info == 0;
}

/* Últimos 9 dígitos del número (los primeros 9 nodos de la lista) */
static unsigned long long ultimos_9(NumGrande a) {
    unsigned long long v = 0, peso = 1;
    struct nodo *p = a.digitos;
    for (int i = 0; i < 9 && p != NULL; i++, p = p->sig) {
        v += (unsigned long long)p->info * peso;
        peso *= 10;
    }
    return v;
}

static void verificar(int ok, const char *que, long n) {
    verificaciones++;
    if (!ok) {
        fallas++;
        if (fallas <= 10)
            printf("  FALLA en n = %ld: %s\n", n, que);
    }
}

/* ---------- Reporte final ---------- */

static void reporte(void) {
    free(reserva);                          /* deja espacio para fopen/printf */
    reserva = NULL;

    long n = n_actual;
    double t = segundos();
    long long d = (n >= 0) ? (long long)((long double)n * LOG10_2) + 1 : 0;

    printf("\n================ REPORTE DE LA PRUEBA DE ESTRÉS ================\n");
    if (terminado_normal)
        printf("Motivo de término : detenida por el usuario (Ctrl+C)\n");
    else
        printf("Motivo de término : MEMORIA SATURADA (se alcanzó el límite de %ld MB)\n", limite_mb);
    printf("Mayor potencia    : 2^%ld  (%lld dígitos)\n", n, d);
    printf("Potencias en RAM  : %ld  (de 2^0 a 2^%ld)\n", n + 1, n);
    printf("Dígitos guardados : %lld  (= nodos de las listas)\n", digitos_guardados);
    printf("Memoria por nodo  : %zu bytes del struct + encabezado de malloc\n", sizeof(struct nodo));
    long rss = rss_mb();
    if (rss >= 0)
        printf("Memoria usada     : %ld MB\n", rss);
    printf("Operaciones       : %lld\n", operaciones);
    printf("Verificaciones    : %lld  (fallas: %lld)\n", verificaciones, fallas);
    printf("Tiempo            : %.1f s\n", t);
    printf("Resultado         : %s\n", fallas == 0 ? "CORRECTO, todas las operaciones verificadas"
                                                   : "HUBO FALLAS");
    printf("================================================================\n");
    fflush(stdout);
}

/* Se ejecuta al salir con exit(), también cuando crea_nodo se queda sin memoria.
   Saturar la memoria es el final esperado de la prueba, así que el código de
   salida depende solo de las verificaciones: 0 si todas pasaron, 1 si alguna falló. */
static void al_salir(void) {
    reporte();
    _exit(fallas == 0 ? 0 : 1);
}

static void al_ctrl_c(int sig) {
    (void)sig;
    detener = 1;                            /* el ciclo principal revisa esta bandera */
}

/* ---------- Límite de memoria ---------- */

/* Lee un número de un archivo; devuelve -1 si no existe o dice "max" (sin límite) */
static long long leer_numero(const char *ruta) {
    FILE *f = fopen(ruta, "r");
    if (f == NULL)
        return -1;
    char texto[64] = "";
    if (fgets(texto, sizeof texto, f) == NULL)
        texto[0] = '\0';
    fclose(f);
    if (texto[0] < '0' || texto[0] > '9')
        return -1;
    return atoll(texto);
}

/* Revisa el grupo del proceso y todos los grupos que lo contienen.
   'base' es el directorio montado, 'grupo' la ruta del grupo (/a/b/c).
   Devuelve los MB libres en el nivel más restringido, o -1 si no hay límite. */
static long libre_en_jerarquia(const char *base, const char *grupo,
                               const char *arch_limite, const char *arch_uso) {
    char ruta[640], dir[512];
    long mejor = -1;
    snprintf(dir, sizeof dir, "%s%s", base, grupo);
    for (;;) {
        snprintf(ruta, sizeof ruta, "%s/%s", dir, arch_limite);
        long long limite = leer_numero(ruta);
        snprintf(ruta, sizeof ruta, "%s/%s", dir, arch_uso);
        long long uso = leer_numero(ruta);
        /* valores enormes significan "sin límite" */
        if (limite > 0 && limite < (1LL << 60) && uso >= 0) {
            long libre = (long)((limite - uso) / (1024 * 1024));
            if (mejor < 0 || libre < mejor)
                mejor = libre;
        }
        if (strlen(dir) <= strlen(base))    /* ya se revisó la raíz */
            break;
        char *barra = strrchr(dir, '/');
        if (barra == NULL || barra < dir + strlen(base))
            break;
        *barra = '\0';
        if (strlen(dir) < strlen(base))
            break;
    }
    return mejor;
}

/* MB libres según los cgroups del proceso (versión 1 y versión 2), o -1 */
static long libre_en_cgroup(void) {
    FILE *f = fopen("/proc/self/cgroup", "r");
    if (f == NULL)
        return -1;
    char linea[512];
    long mejor = -1;
    while (fgets(linea, sizeof linea, f) != NULL) {
        linea[strcspn(linea, "\n")] = '\0';
        char *grupo = strrchr(linea, ':');  /* formato  id:controladores:/ruta */
        if (grupo == NULL)
            continue;
        *grupo++ = '\0';
        long libre = -1;
        if (strstr(linea, ":memory") != NULL) {             /* cgroup versión 1 */
            libre = libre_en_jerarquia("/sys/fs/cgroup/memory", grupo,
                                       "memory.limit_in_bytes", "memory.usage_in_bytes");
        } else if (strncmp(linea, "0:", 2) == 0) {          /* cgroup versión 2 */
            libre = libre_en_jerarquia("/sys/fs/cgroup", grupo, "memory.max", "memory.current");
            if (libre < 0)
                libre = libre_en_jerarquia("/sys/fs/cgroup/unified", grupo,
                                           "memory.max", "memory.current");
        }
        if (libre >= 0 && (mejor < 0 || libre < mejor))
            mejor = libre;
    }
    fclose(f);
    return mejor;
}

static void fijar_limite(int argc, char *argv[]) {
    long disponible_mb = leer_kb("/proc/meminfo", "MemAvailable:") / 1024;
    if (disponible_mb <= 0) {
        fprintf(stderr, "No se pudo leer /proc/meminfo; indica el límite en MB: ./estres 512\n");
        exit(EXIT_FAILURE);
    }
    long cgroup_mb = libre_en_cgroup();
    if (cgroup_mb >= 0 && cgroup_mb < disponible_mb) {
        printf("El programa corre en un grupo con límite propio de memoria (cgroup):\n"
               "  RAM libre del sistema: %ld MB, libre en el grupo: %ld MB. Se usa la menor.\n",
               disponible_mb, cgroup_mb);
        disponible_mb = cgroup_mb;
    }

    double porcentaje = 85;
    limite_mb = 0;
    if (argc > 1) {
        char *fin;
        double v = strtod(argv[1], &fin);
        if (fin == argv[1] || v <= 0 || (*fin != '\0' && *fin != '%')) {
            fprintf(stderr, "Uso: %s [MB | porcentaje%%]   ejemplos: %s 512   %s 60%%\n",
                    argv[0], argv[0], argv[0]);
            exit(EXIT_FAILURE);
        }
        if (*fin == '%')
            porcentaje = v;
        else
            limite_mb = (long)v;
    }
    if (limite_mb == 0)
        limite_mb = (long)(disponible_mb * porcentaje / 100.0);

    if (limite_mb > disponible_mb)
        printf("AVISO: el límite (%ld MB) es mayor que la RAM disponible (%ld MB);\n"
               "       el sistema podría usar swap y volverse muy lento.\n\n",
               limite_mb, disponible_mb);

    struct rlimit lim;
    lim.rlim_cur = (rlim_t)limite_mb * 1024 * 1024;
    lim.rlim_max = RLIM_INFINITY;
    if (setrlimit(RLIMIT_AS, &lim) != 0) {
        perror("setrlimit");
        exit(EXIT_FAILURE);
    }
    printf("RAM disponible: %ld MB   Límite de la prueba: %ld MB\n\n", disponible_mb, limite_mb);
}

/* ---------- Operaciones de cada paso ---------- */

/* Pruebas con números enormes, cuando n es potencia de 2 */
static void pruebas_grandes(long n) {
    NumGrande mitad = potencias[n / 2], total = potencias[n];
    double t0 = segundos();

    NumGrande m = ng_multiplicar(mitad, mitad);
    verificar(iguales(m, total), "2^(n/2) * 2^(n/2) = 2^n", n);
    ng_liberar(&m);

    NumGrande q, r;
    ng_dividir(total, mitad, &q, &r);
    verificar(iguales(q, mitad) && es_cero(r), "2^n / 2^(n/2) = 2^(n/2), residuo 0", n);
    ng_liberar(&q);
    ng_liberar(&r);

    NumGrande neg = mitad;                  /* copia que solo cambia el signo */
    neg.signo = -1;
    NumGrande mn = ng_multiplicar(neg, mitad);
    verificar(mn.signo == -1 && ng_comparar_magnitud(mn, total) == 0, "(-2^(n/2)) * 2^(n/2) = -2^n", n);
    ng_liberar(&mn);

    NumGrande cero = ng_restar(total, total);
    verificar(es_cero(cero) && cero.signo == 1, "2^n - 2^n = 0", n);
    ng_liberar(&cero);

    operaciones += 4;
    printf("  n = %-7ld operaciones grandes (%lld x %lld dígitos) en %.2f s\n",
           n, (long long)((long double)(n / 2) * LOG10_2) + 1,
           (long long)((long double)(n / 2) * LOG10_2) + 1, segundos() - t0);
}

int main(int argc, char *argv[]) {
    setvbuf(stdout, NULL, _IOLBF, 0);       /* que cada línea salga de inmediato */
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    printf("=== Prueba de estrés: potencias de 2 hasta saturar la memoria ===\n");
    fijar_limite(argc, argv);

    reserva = malloc(4 * 1024 * 1024);      /* 4 MB para poder escribir el reporte al final */
    atexit(al_salir);
    signal(SIGINT, al_ctrl_c);

    NumGrande dos;
    ng_desde_cadena("2", &dos);

    capacidad = 1024;
    potencias = malloc((size_t)capacidad * sizeof(NumGrande));
    if (potencias == NULL)
        exit(EXIT_FAILURE);
    ng_desde_cadena("1", &potencias[0]);    /* 2^0 = 1 */
    digitos_guardados = 1;
    n_actual = 0;

    unsigned long long mod = 1;             /* 2^n mod 10^9, calculado aparte */
    long siguiente_grande = 1024;
    double siguiente_aviso = 2.0;

    printf("%9s %10s %15s %10s %8s %9s\n", "n", "dígitos", "dígitos en RAM", "RAM (MB)", "límite", "tiempo");

    for (long n = 1; !detener; n++) {
        if (n >= capacidad) {               /* agrandar el arreglo de potencias */
            long nueva = capacidad * 2;
            NumGrande *p = realloc(potencias, (size_t)nueva * sizeof(NumGrande));
            if (p == NULL) {
                fprintf(stderr, "Error: no hay memoria para agrandar el arreglo de potencias.\n");
                exit(EXIT_FAILURE);
            }
            potencias = p;
            capacidad = nueva;
        }
        NumGrande ant = potencias[n - 1];

        /* suma: 2^n = 2^(n-1) + 2^(n-1) */
        NumGrande pot = ng_sumar(ant, ant);

        /* multiplicación: 2^(n-1) * 2 = 2^n */
        NumGrande m = ng_multiplicar(ant, dos);
        verificar(iguales(m, pot), "2^(n-1) * 2 = 2^n", n);
        ng_liberar(&m);

        /* resta: 2^n - 2^(n-1) = 2^(n-1) */
        NumGrande r = ng_restar(pot, ant);
        verificar(iguales(r, ant), "2^n - 2^(n-1) = 2^(n-1)", n);
        ng_liberar(&r);

        /* división: 2^n / 2 = 2^(n-1), residuo 0 */
        NumGrande q, res;
        ng_dividir(pot, dos, &q, &res);
        verificar(iguales(q, ant) && es_cero(res), "2^n / 2 = 2^(n-1), residuo 0", n);
        ng_liberar(&q);
        ng_liberar(&res);
        operaciones += 4;

        /* verificación independiente: número de dígitos y últimos 9 dígitos */
        mod = (mod * 2) % MOD_9;
        long long d = (long long)((long double)n * LOG10_2) + 1;
        int largo = Cuenta_nodo(pot.digitos);
        verificar(largo == d, "número de dígitos = floor(n*log10(2)) + 1", n);
        verificar(ultimos_9(pot) == mod, "últimos 9 dígitos = 2^n mod 10^9", n);

        potencias[n] = pot;                 /* se guarda: la memoria sigue creciendo */
        digitos_guardados += largo;
        n_actual = n;

        if (n == siguiente_grande) {
            pruebas_grandes(n);
            siguiente_grande *= 2;
        }

        double t = segundos();
        if (t >= siguiente_aviso) {
            long rss = rss_mb();
            printf("%9ld %10lld %15lld %10ld %7.1f%% %8.1fs\n",
                   n, d, digitos_guardados, rss, 100.0 * rss / limite_mb, t);
            siguiente_aviso = t + 2.0;
        }
    }

    terminado_normal = 1;                   /* se llegó aquí por Ctrl+C */
    return fallas != 0;                     /* exit llama a al_salir y se imprime el reporte */
}
