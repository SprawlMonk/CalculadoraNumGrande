/*
 * Interfaz.c
 * Interfaz gráfica (GTK 3) de la calculadora de números grandes.
 *
 * Requiere GTK 3. En Debian/Ubuntu:  sudo apt install libgtk-3-dev pkg-config
 * Compilar:  make calculadora
 * Ejecutar:  ./calculadora
 *
 * Toda la aritmética está en Calculadora.c; este archivo solo arma la
 * ventana, lee los números escritos y muestra los resultados.
 */

#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include "Calculadora.h"

/* Todos los elementos de la ventana que las funciones necesitan */
typedef struct {
    GtkWidget *ventana;
    GtkWidget *texto_a, *texto_b, *texto_resultado, *texto_residuo;
    GtkWidget *cuenta_a, *cuenta_b, *cuenta_resultado;
    GtkWidget *caja_residuo;
    GtkWidget *estado;
    GtkWidget *botones[5];
    int hay_resultado;
} App;

static const char OPERADORES[5] = { '+', '-', '*', '/', '%' };
static const char *ETIQUETAS[5] = { "+", "−", "×", "÷", "mód" };
static const char *AYUDAS[5] = {
    "Suma: A + B",
    "Resta: A − B",
    "Multiplicación: A × B",
    "División entera: cociente y residuo de A ÷ B",
    "Módulo: residuo de A ÷ B"
};

static const char *CSS =
    "textview { font-family: monospace; font-size: 12pt; }"
    ".operador { font-size: 16pt; font-weight: bold; min-width: 64px; min-height: 40px; }"
    ".titulo { font-weight: bold; }"
    ".cuenta { color: #777777; }";

/* ---------- Funciones de apoyo ---------- */

/* Devuelve el texto de un GtkTextView; hay que liberarlo con g_free */
static char *leer_texto(GtkWidget *vista) {
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(vista));
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_bounds(buf, &inicio, &fin);
    return gtk_text_buffer_get_text(buf, &inicio, &fin, FALSE);
}

static void poner_texto(GtkWidget *vista, const char *texto) {
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(vista));
    gtk_text_buffer_set_text(buf, texto, -1);
}

/* Escribe "N dígitos" en la etiqueta indicada */
static void mostrar_cuenta(GtkWidget *etiqueta, const char *texto) {
    char msg[64];
    int n = calc_contar_digitos(texto);
    snprintf(msg, sizeof msg, "%d %s", n, n == 1 ? "dígito" : "dígitos");
    gtk_label_set_text(GTK_LABEL(etiqueta), msg);
}

/* Muestra un mensaje en la barra de estado; en rojo si es un error */
static void mostrar_estado(App *app, const char *msg, int es_error) {
    char *seguro = g_markup_escape_text(msg, -1);   /* por si trae < o & */
    char *marcado = g_strdup_printf(es_error
        ? "<span foreground=\"#c0392b\" weight=\"bold\">%s</span>"
        : "%s", seguro);
    gtk_label_set_markup(GTK_LABEL(app->estado), marcado);
    g_free(seguro);
    g_free(marcado);
}

static void activar_botones(App *app, gboolean activos) {
    for (int i = 0; i < 5; i++)
        gtk_widget_set_sensitive(app->botones[i], activos);
}

/* Crea un área de texto con barra de desplazamiento.
   *vista recibe el GtkTextView; la función devuelve el contenedor. */
static GtkWidget *crear_area(GtkWidget **vista, int alto, gboolean editable) {
    GtkWidget *desplazable = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(desplazable),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(desplazable, -1, alto);

    *vista = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(*vista), GTK_WRAP_CHAR); /* corta en cualquier dígito */
    gtk_text_view_set_editable(GTK_TEXT_VIEW(*vista), editable);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(*vista), editable);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(*vista), 6);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(*vista), 6);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(*vista), 4);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(*vista), 4);
    gtk_container_add(GTK_CONTAINER(desplazable), *vista);

    GtkWidget *marco = gtk_frame_new(NULL);
    gtk_container_add(GTK_CONTAINER(marco), desplazable);
    return marco;
}

/* Crea la fila "Título ............ N dígitos" */
static GtkWidget *crear_encabezado(const char *titulo, GtkWidget **cuenta) {
    GtkWidget *fila = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *etiqueta = gtk_label_new(titulo);
    gtk_style_context_add_class(gtk_widget_get_style_context(etiqueta), "titulo");
    gtk_box_pack_start(GTK_BOX(fila), etiqueta, FALSE, FALSE, 0);

    *cuenta = gtk_label_new("0 dígitos");
    gtk_style_context_add_class(gtk_widget_get_style_context(*cuenta), "cuenta");
    gtk_box_pack_end(GTK_BOX(fila), *cuenta, FALSE, FALSE, 0);
    return fila;
}

/* ---------- Respuestas a los eventos ---------- */

/* Se llama cada vez que cambia el texto de A o de B */
static void al_cambiar_texto(GtkTextBuffer *buf, gpointer datos) {
    GtkWidget *etiqueta = datos;
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_bounds(buf, &inicio, &fin);
    char *texto = gtk_text_buffer_get_text(buf, &inicio, &fin, FALSE);
    mostrar_cuenta(etiqueta, texto);
    g_free(texto);
}

/* Se llama al presionar cualquiera de los botones de operación */
static void al_operar(GtkWidget *boton, gpointer datos) {
    App *app = datos;
    int i = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(boton), "indice"));
    char op = OPERADORES[i];

    char *a = leer_texto(app->texto_a);
    char *b = leer_texto(app->texto_b);

    /* Las operaciones con miles de dígitos pueden tardar un poco:
       se avisa, se desactivan los botones y se deja que la ventana se redibuje */
    activar_botones(app, FALSE);
    mostrar_estado(app, "Calculando…", 0);
    while (gtk_events_pending())
        gtk_main_iteration();

    CalcResultado r = calc_operar(a, op, b);
    g_free(a);
    g_free(b);

    if (r.estado != CALC_OK) {
        poner_texto(app->texto_resultado, "");
        gtk_label_set_text(GTK_LABEL(app->cuenta_resultado), "");
        gtk_widget_set_visible(app->caja_residuo, FALSE);
        app->hay_resultado = 0;
        mostrar_estado(app, r.mensaje, 1);
    } else {
        poner_texto(app->texto_resultado, r.resultado);
        mostrar_cuenta(app->cuenta_resultado, r.resultado);

        if (r.residuo != NULL) {               /* solo en la división */
            poner_texto(app->texto_residuo, r.residuo);
            gtk_widget_set_visible(app->caja_residuo, TRUE);
        } else {
            gtk_widget_set_visible(app->caja_residuo, FALSE);
        }
        app->hay_resultado = 1;

        char msg[160];
        snprintf(msg, sizeof msg, "A %s B calculado en %.3f s.", ETIQUETAS[i], r.segundos);
        mostrar_estado(app, msg, 0);
    }
    calc_liberar(&r);
    activar_botones(app, TRUE);
}

static void al_intercambiar(GtkWidget *boton, gpointer datos) {
    (void)boton;
    App *app = datos;
    char *a = leer_texto(app->texto_a);
    char *b = leer_texto(app->texto_b);
    poner_texto(app->texto_a, b);
    poner_texto(app->texto_b, a);
    g_free(a);
    g_free(b);
    mostrar_estado(app, "Se intercambiaron A y B.", 0);
}

static void al_usar_resultado(GtkWidget *boton, gpointer datos) {
    (void)boton;
    App *app = datos;
    if (!app->hay_resultado) {
        mostrar_estado(app, "Todavía no hay resultado.", 1);
        return;
    }
    char *res = leer_texto(app->texto_resultado);
    poner_texto(app->texto_a, res);
    poner_texto(app->texto_b, "");
    g_free(res);
    gtk_widget_grab_focus(app->texto_b);
    mostrar_estado(app, "El resultado pasó a A. Escribe B y elige otra operación.", 0);
}

static void al_copiar(GtkWidget *boton, gpointer datos) {
    (void)boton;
    App *app = datos;
    if (!app->hay_resultado) {
        mostrar_estado(app, "Todavía no hay resultado.", 1);
        return;
    }
    char *res = leer_texto(app->texto_resultado);
    GtkClipboard *portapapeles = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    gtk_clipboard_set_text(portapapeles, res, -1);
    g_free(res);
    mostrar_estado(app, "Resultado copiado al portapapeles.", 0);
}

static void al_limpiar(GtkWidget *boton, gpointer datos) {
    (void)boton;
    App *app = datos;
    poner_texto(app->texto_a, "");
    poner_texto(app->texto_b, "");
    poner_texto(app->texto_resultado, "");
    gtk_label_set_text(GTK_LABEL(app->cuenta_resultado), "");
    gtk_widget_set_visible(app->caja_residuo, FALSE);
    app->hay_resultado = 0;
    gtk_widget_grab_focus(app->texto_a);
    mostrar_estado(app, "Escribe o pega dos números enteros (pueden tener signo).", 0);
}

/* ---------- Construcción de la ventana ---------- */

static void crear_ventana(App *app) {
    app->hay_resultado = 0;

    GtkCssProvider *estilo = gtk_css_provider_new();
    gtk_css_provider_load_from_data(estilo, CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(estilo), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    app->ventana = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app->ventana), "Calculadora de números grandes");
    gtk_window_set_default_size(GTK_WINDOW(app->ventana), 760, 680);
    gtk_container_set_border_width(GTK_CONTAINER(app->ventana), 14);
    g_signal_connect(app->ventana, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *columna = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(app->ventana), columna);

    /* Número A */
    gtk_box_pack_start(GTK_BOX(columna), crear_encabezado("Número A", &app->cuenta_a), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(columna), crear_area(&app->texto_a, 90, TRUE), TRUE, TRUE, 0);

    /* Botones de operación */
    GtkWidget *fila_ops = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_margin_top(fila_ops, 6);
    gtk_widget_set_margin_bottom(fila_ops, 6);
    for (int i = 0; i < 5; i++) {
        app->botones[i] = gtk_button_new_with_label(ETIQUETAS[i]);
        gtk_style_context_add_class(gtk_widget_get_style_context(app->botones[i]), "operador");
        gtk_widget_set_tooltip_text(app->botones[i], AYUDAS[i]);
        g_object_set_data(G_OBJECT(app->botones[i]), "indice", GINT_TO_POINTER(i));
        g_signal_connect(app->botones[i], "clicked", G_CALLBACK(al_operar), app);
        gtk_box_pack_start(GTK_BOX(fila_ops), app->botones[i], FALSE, FALSE, 0);
    }
    GtkWidget *intercambiar = gtk_button_new_with_label("A ⇄ B");
    gtk_widget_set_tooltip_text(intercambiar, "Intercambiar A y B");
    g_signal_connect(intercambiar, "clicked", G_CALLBACK(al_intercambiar), app);
    gtk_box_pack_end(GTK_BOX(fila_ops), intercambiar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(columna), fila_ops, FALSE, FALSE, 0);

    /* Número B */
    gtk_box_pack_start(GTK_BOX(columna), crear_encabezado("Número B", &app->cuenta_b), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(columna), crear_area(&app->texto_b, 90, TRUE), TRUE, TRUE, 0);

    /* Resultado */
    GtkWidget *sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep, 8);
    gtk_widget_set_margin_bottom(sep, 4);
    gtk_box_pack_start(GTK_BOX(columna), sep, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(columna), crear_encabezado("Resultado", &app->cuenta_resultado), FALSE, FALSE, 0);
    gtk_label_set_text(GTK_LABEL(app->cuenta_resultado), "");
    gtk_box_pack_start(GTK_BOX(columna), crear_area(&app->texto_resultado, 120, FALSE), TRUE, TRUE, 0);

    /* Residuo (solo se ve después de una división) */
    app->caja_residuo = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *titulo_residuo = gtk_label_new("Residuo");
    gtk_style_context_add_class(gtk_widget_get_style_context(titulo_residuo), "titulo");
    gtk_widget_set_halign(titulo_residuo, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(app->caja_residuo), titulo_residuo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->caja_residuo), crear_area(&app->texto_residuo, 50, FALSE), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(columna), app->caja_residuo, FALSE, FALSE, 0);

    /* Botones de abajo */
    GtkWidget *fila_abajo = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_margin_top(fila_abajo, 6);
    GtkWidget *copiar = gtk_button_new_with_label("Copiar resultado");
    GtkWidget *usar = gtk_button_new_with_label("Usar resultado como A");
    GtkWidget *limpiar = gtk_button_new_with_label("Limpiar");
    g_signal_connect(copiar, "clicked", G_CALLBACK(al_copiar), app);
    g_signal_connect(usar, "clicked", G_CALLBACK(al_usar_resultado), app);
    g_signal_connect(limpiar, "clicked", G_CALLBACK(al_limpiar), app);
    gtk_box_pack_start(GTK_BOX(fila_abajo), copiar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fila_abajo), usar, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(fila_abajo), limpiar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(columna), fila_abajo, FALSE, FALSE, 0);

    /* Barra de estado */
    app->estado = gtk_label_new(NULL);
    gtk_widget_set_halign(app->estado, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(app->estado), TRUE);
    gtk_widget_set_margin_top(app->estado, 4);
    gtk_box_pack_start(GTK_BOX(columna), app->estado, FALSE, FALSE, 0);

    /* Contadores de dígitos que se actualizan al escribir */
    g_signal_connect(gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->texto_a)), "changed",
                     G_CALLBACK(al_cambiar_texto), app->cuenta_a);
    g_signal_connect(gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->texto_b)), "changed",
                     G_CALLBACK(al_cambiar_texto), app->cuenta_b);

    gtk_widget_show_all(app->ventana);
    gtk_widget_set_visible(app->caja_residuo, FALSE);
    al_limpiar(NULL, app);
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    App app;
    crear_ventana(&app);
    gtk_main();
    return 0;
}
