#pragma once
#include "Recursos.h"
#include "Constantes.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Windows::Forms;

// ============================================================
//  CHud
//  Se encarga de dibujar todo lo que va ENCIMA del juego durante
//  el gameplay: la barra de progreso del nivel, las estadisticas
//  (vida, monedas, hojas de coca), y el menu de pausa.
//
//  El menu de pausa se selecciona SOLO con mouse (hover + click).
//  Cada vez que se dibuja el menu de pausa, se guardan las
//  posiciones REALES (ya escaladas) de los botones en
//  rectReanudar y rectSalir. ProcesarClickPausa() simplemente
//  pregunta si el click cayo dentro de esos mismos rectangulos
//  ya guardados, sin tener que recalcular nada de nuevo.
// ============================================================
public ref class CHud {
private:
    System::Drawing::Font^ fuenteEtiqueta;
    System::Drawing::Font^ fuenteNumero;
    System::Drawing::Font^ fuenteTitulo;
    System::Drawing::Font^ fuenteSmall;

    // Posicion REAL (ya escalada) de los botones del menu de pausa.
    // Se actualizan cada vez que se llama a DibujarPausa(), y se
    // usan despues en ProcesarClickPausa() para saber si el click
    // cayo encima de alguno de los dos.
    Rectangle rectReanudar;
    Rectangle rectSalir;

    // Posicion REAL del boton "Reiniciar Nivel" en la pantalla de derrota.
    Rectangle rectReiniciarDerrota;

    // Posicion actual del mouse, para dibujar el efecto hover
    int mouseX, mouseY;

    // Contador de frames para el efecto de pulso (brillo que sube y baja)
    // del recuadro "PRESIONA E" cuando estas cerca del Camayoc.
    int framePulso;

    // Icono de moneda (10x12px en el archivo original, se dibuja escalado
    // hacia arriba para que se vea nitido junto al texto). Si moneda.png
    // no existe, simplemente no se dibuja nada (no truena el juego).
    Image^ iconoMoneda;

    // Iconos de las hojas de coca y la infusion de muna (64x64), mismo
    // patron que iconoMoneda: si el archivo no existe, simplemente no se
    // dibuja nada, sin romper el juego.
    Image^ iconoCoca;
    Image^ iconoMuna;

public:
    CHud() {
        fuenteEtiqueta = gcnew System::Drawing::Font("Courier New", 9, FontStyle::Bold);
        fuenteNumero = gcnew System::Drawing::Font("Courier New", 13, FontStyle::Bold);
        fuenteTitulo = gcnew System::Drawing::Font("Courier New", 22, FontStyle::Bold);
        fuenteSmall = gcnew System::Drawing::Font("Courier New", 13, FontStyle::Regular);

        rectReanudar = Rectangle(0, 0, 0, 0);
        rectSalir = Rectangle(0, 0, 0, 0);
        rectReiniciarDerrota = Rectangle(0, 0, 0, 0);

        mouseX = 0;
        mouseY = 0;
        framePulso = 0;

        try { iconoMoneda = CRecursos::Imagen("Imagenes\\Sprites\\moneda.png"); }
        catch (...) { iconoMoneda = nullptr; }

        try { iconoCoca = CRecursos::Imagen("Imagenes\\coca.png"); }
        catch (...) { iconoCoca = nullptr; }
        try { iconoMuna = CRecursos::Imagen("Imagenes\\muna.png"); }
        catch (...) { iconoMuna = nullptr; }
    }

    void ActualizarMouse(int x, int y) {
        mouseX = x;
        mouseY = y;
    }

    // Devuelve: 0 = no se hizo click en nada, 1 = Reanudar, 2 = Salir al menu.
    // Usa los rectangulos REALES que se calcularon la ultima vez que se
    // dibujo el menu de pausa (rectReanudar / rectSalir).
    int ProcesarClickPausa(int clickX, int clickY) {
        if (rectReanudar.Contains(clickX, clickY)) return 1;
        if (rectSalir.Contains(clickX, clickY)) return 2;
        return 0;
    }

    // Devuelve true si se hizo click en el boton "Reiniciar Nivel" de la
    // pantalla de derrota.
    bool ProcesarClickDerrota(int clickX, int clickY) {
        return rectReiniciarDerrota.Contains(clickX, clickY);
    }

    // ========================================================
    //  BARRA DE PROGRESO DEL NIVEL (arriba de la pantalla)
    // ========================================================
    void DibujarBarraProgreso(Graphics^ g, int mundoXJugador, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        int margen = (int)(16 * escala);
        int anchoBarraTotal = anchoVentana - margen * 2;
        int altoBarra = (int)(10 * escala);
        int yEtiquetas = (int)(10 * escala);
        int yBarra = (int)(28 * escala);

        // Porcentaje recorrido del mapa (0 a 100)
        float porcentaje = (float)mundoXJugador / (float)MAPA_ANCHO;
        if (porcentaje > 1.0f) porcentaje = 1.0f;
        if (porcentaje < 0.0f) porcentaje = 0.0f;

        System::Drawing::Font^ fEtiqueta = FuenteEscalada(fuenteEtiqueta, escala);
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall, escala);

        // --- Etiquetas: inicio / nombre del nivel / destino ---
        SolidBrush^ brEtiqueta = gcnew SolidBrush(Color::FromArgb(255, 255, 245, 220));
        g->DrawString("TAMBO INICIAL", fEtiqueta, brEtiqueta, (float)margen, (float)yEtiquetas);

        String^ textoNivel = "NIVEL 1: HUIDA EN LAS SOMBRAS";
        SizeF tamNivel = g->MeasureString(textoNivel, fEtiqueta);
        g->DrawString(textoNivel, fEtiqueta, brEtiqueta, (anchoVentana - tamNivel.Width) / 2.0f, (float)yEtiquetas);

        String^ textoDestino = "EL TAMBO DEL CAMAYOC";
        SizeF tamDestino = g->MeasureString(textoDestino, fEtiqueta);
        g->DrawString(textoDestino, fEtiqueta, brEtiqueta, anchoVentana - margen - tamDestino.Width, (float)yEtiquetas);
        delete brEtiqueta;

        // --- Barra de fondo ---
        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(140, 0, 0, 0));
        g->FillRectangle(brFondo, margen, yBarra, anchoBarraTotal, altoBarra);
        delete brFondo;

        Pen^ penBorde = gcnew Pen(Color::FromArgb(140, 212, 160, 23), 1);
        g->DrawRectangle(penBorde, margen, yBarra, anchoBarraTotal, altoBarra);
        delete penBorde;

        // --- Relleno segun el progreso ---
        int anchoRelleno = (int)(porcentaje * anchoBarraTotal);
        LinearGradientBrush^ brRelleno = gcnew LinearGradientBrush(
            Point(margen, yBarra), Point(margen + anchoBarraTotal, yBarra),
            Color::FromArgb(255, 160, 60, 30), Color::FromArgb(255, 212, 160, 23));
        g->FillRectangle(brRelleno, margen, yBarra, anchoRelleno, altoBarra);
        delete brRelleno;

        // --- Marcador blanco en la posicion actual ---
        SolidBrush^ brMarcador = gcnew SolidBrush(Color::White);
        g->FillRectangle(brMarcador, margen + anchoRelleno - 1, yBarra - 3, 2, altoBarra + 6);
        delete brMarcador;

        // --- Texto de porcentaje + pixeles recorridos ---
        int porcentajeEntero = (int)(porcentaje * 100);
        String^ textoProgreso = porcentajeEntero + "% RECORRIDO  -  " +
            mundoXJugador.ToString("N0") + " / " + MAPA_ANCHO.ToString("N0");
        SizeF tamProgreso = g->MeasureString(textoProgreso, fSmall);
        SolidBrush^ brProgreso = gcnew SolidBrush(Color::FromArgb(255, 255, 245, 220));
        g->DrawString(textoProgreso, fSmall, brProgreso,
            (anchoVentana - tamProgreso.Width) / 2.0f, (float)(yBarra + altoBarra + 4 * escala));
        delete brProgreso;
    }

    // ========================================================
    //  PROMPT DE INTERACCION ("Presiona E para hablar")
    //  Cajita estilizada con un recuadro de tecla "E" pulsante y
    //  el texto al lado, en vez de un simple DrawString plano.
    //  Se llama cada frame mientras cercaDelCamayoc == true.
    // ========================================================
    void DibujarPromptInteraccion(Graphics^ g, String^ texto, int anchoVentana, int altoVentana) {
        framePulso++;

        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        System::Drawing::Font^ fTexto = FuenteEscalada(fuenteNumero, escala);
        System::Drawing::Font^ fTecla = FuenteEscalada(fuenteTitulo, escala * 0.7f);

        // Pulso suave entre 150 y 255 de brillo, usando una onda seno simple.
        double onda = Math::Sin(framePulso * 0.08);
        int brillo = 150 + (int)((onda + 1.0) / 2.0 * 105);

        SizeF tamTexto = g->MeasureString(texto, fTexto);

        int anchoRecuadroTecla = (int)(34 * escala);
        int espacioEntre = (int)(10 * escala);
        int padding = (int)(10 * escala);

        int anchoTotal = anchoRecuadroTecla + espacioEntre + (int)tamTexto.Width + padding * 2;
        int altoTotal = (int)(40 * escala);

        int x = (anchoVentana - anchoTotal) / 2;
        int y = altoVentana - (int)(90 * escala);

        Rectangle cajaCompleta(x, y, anchoTotal, altoTotal);

        // Fondo oscuro semitransparente con borde dorado que pulsa de brillo.
        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(190, 13, 6, 18));
        g->FillRectangle(brFondo, cajaCompleta);
        delete brFondo;

        Pen^ penBorde = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 2);
        g->DrawRectangle(penBorde, cajaCompleta);
        delete penBorde;

        // Recuadro de la tecla "E", con su propio brillo pulsante.
        Rectangle cajaTecla(x + padding, y + (altoTotal - anchoRecuadroTecla) / 2, anchoRecuadroTecla, anchoRecuadroTecla);
        SolidBrush^ brTeclaFondo = gcnew SolidBrush(Color::FromArgb(brillo, 212, 160, 23));
        g->FillRectangle(brTeclaFondo, cajaTecla);
        delete brTeclaFondo;

        Pen^ penTeclaBorde = gcnew Pen(Color::White, 1);
        g->DrawRectangle(penTeclaBorde, cajaTecla);
        delete penTeclaBorde;

        SizeF tamE = g->MeasureString("E", fTecla);
        DibujarTextoConSombra(g, "E", fTecla, Color::FromArgb(255, 13, 6, 18),
            cajaTecla.X + (cajaTecla.Width - tamE.Width) / 2.0f,
            cajaTecla.Y + (cajaTecla.Height - tamE.Height) / 2.0f - 2 * escala);

        // Texto al lado del recuadro de la tecla.
        DibujarTextoConSombra(g, texto, fTexto, Color::FromArgb(255, 240, 230, 200),
            (float)(cajaTecla.Right + espacioEntre), (float)(y + (altoTotal - tamTexto.Height) / 2.0f));
    }

    // ========================================================
    //  NOTIFICACION DE TECLA DESBLOQUEADA
    //  Caja similar al prompt de interaccion, pero arriba de la
    //  pantalla (para no chocar con el prompt del Camayoc que va
    //  abajo). El GameManager la muestra solo mientras dure su
    //  propio timer (ej: 4 segundos tras comprar la huaraca).
    // ========================================================
    void DibujarNotificacionTecla(Graphics^ g, String^ keyLabel, String^ texto, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        System::Drawing::Font^ fTexto = FuenteEscalada(fuenteNumero, escala);
        System::Drawing::Font^ fTecla = FuenteEscalada(fuenteTitulo, escala * 0.7f);

        SizeF tamTexto = g->MeasureString(texto, fTexto);

        int anchoRecuadroTecla = (int)(34 * escala);
        int espacioEntre = (int)(10 * escala);
        int padding = (int)(10 * escala);

        int anchoTotal = anchoRecuadroTecla + espacioEntre + (int)tamTexto.Width + padding * 2;
        int altoTotal = (int)(40 * escala);

        int x = (anchoVentana - anchoTotal) / 2;
        int y = (int)(100 * escala); // debajo de la barra de progreso/estadisticas

        Rectangle cajaCompleta(x, y, anchoTotal, altoTotal);

        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(200, 13, 6, 18));
        g->FillRectangle(brFondo, cajaCompleta);
        delete brFondo;

        Pen^ penBorde = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 2);
        g->DrawRectangle(penBorde, cajaCompleta);
        delete penBorde;

        Rectangle cajaTecla(x + padding, y + (altoTotal - anchoRecuadroTecla) / 2, anchoRecuadroTecla, anchoRecuadroTecla);
        SolidBrush^ brTeclaFondo = gcnew SolidBrush(Color::FromArgb(230, 212, 160, 23));
        g->FillRectangle(brTeclaFondo, cajaTecla);
        delete brTeclaFondo;

        Pen^ penTeclaBorde = gcnew Pen(Color::White, 1);
        g->DrawRectangle(penTeclaBorde, cajaTecla);
        delete penTeclaBorde;

        SizeF tamTecla = g->MeasureString(keyLabel, fTecla);
        DibujarTextoConSombra(g, keyLabel, fTecla, Color::FromArgb(255, 13, 6, 18),
            cajaTecla.X + (cajaTecla.Width - tamTecla.Width) / 2.0f,
            cajaTecla.Y + (cajaTecla.Height - tamTecla.Height) / 2.0f - 2 * escala);

        DibujarTextoConSombra(g, texto, fTexto, Color::FromArgb(255, 240, 230, 200),
            (float)(cajaTecla.Right + espacioEntre), (float)(y + (altoTotal - tamTexto.Height) / 2.0f));
    }

    // ========================================================
    //  NOTIFICACION DE OBJETIVO DEL NIVEL
    //  Caja centrada, similar a DibujarNotificacionTecla pero sin icono
    //  de tecla (solo texto). Se muestra unos segundos al empezar cada
    //  nivel para avisar que hay que hacer.
    // ========================================================
    void DibujarNotificacionObjetivo(Graphics^ g, String^ texto, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        System::Drawing::Font^ fTexto = FuenteEscalada(fuenteNumero, escala);
        SizeF tamTexto = g->MeasureString(texto, fTexto);

        int padding = (int)(16 * escala);
        int anchoTotal = (int)tamTexto.Width + padding * 2;
        int altoTotal = (int)(40 * escala);

        int x = (anchoVentana - anchoTotal) / 2;
        int y = (int)(100 * escala); // debajo de la barra de progreso/estadisticas

        Rectangle cajaCompleta(x, y, anchoTotal, altoTotal);

        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(200, 13, 6, 18));
        g->FillRectangle(brFondo, cajaCompleta);
        delete brFondo;

        Pen^ penBorde = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 2);
        g->DrawRectangle(penBorde, cajaCompleta);
        delete penBorde;

        DibujarTextoConSombra(g, texto, fTexto, Color::FromArgb(255, 250, 215, 110),
            x + padding, y + (altoTotal - tamTexto.Height) / 2.0f);
    }

    // Dibuja un texto dos veces: una sombra negra desplazada 1px, y encima
    // el texto en su color real. Esto da mucho mas contraste sobre fondos
    // semitransparentes oscuros que un solo color plano, sin importar que
    // tan parecido sea el color del texto al fondo de la caja.
    void DibujarTextoConSombra(Graphics^ g, String^ texto, System::Drawing::Font^ fuente, Color color, float x, float y) {
        SolidBrush^ brSombra = gcnew SolidBrush(Color::FromArgb(220, 0, 0, 0));
        g->DrawString(texto, fuente, brSombra, x + 1.0f, y + 1.0f);
        delete brSombra;

        SolidBrush^ brTexto = gcnew SolidBrush(color);
        g->DrawString(texto, fuente, brTexto, x, y);
        delete brTexto;
    }

    // ========================================================
    //  ESTADISTICAS COMPACTAS (vida, monedas, hojas de coca)
    //  Una sola fila debajo de la barra de progreso.
    // ========================================================
    void DibujarEstadisticas(Graphics^ g, int vidaActual, int vidaMax, int monedas, int hojasCoca,
        int infusionesMuna, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        int margen = (int)(16 * escala);
        int y = (int)(56 * escala);

        System::Drawing::Font^ fEtiqueta = FuenteEscalada(fuenteEtiqueta, escala);
        System::Drawing::Font^ fNumero = FuenteEscalada(fuenteNumero, escala);

        // --- Caja VIDA con barra interna ---
        int anchoCajaVida = (int)(110 * escala);
        int altoCaja = (int)(34 * escala);
        Rectangle cajaVida(margen, y, anchoCajaVida, altoCaja);
        DibujarCajaFondo(g, cajaVida, Color::FromArgb(160, 60, 30));

        DibujarTextoConSombra(g, "VIDA", fEtiqueta, Color::FromArgb(255, 240, 190, 170),
            cajaVida.X + 6 * escala, cajaVida.Y + 4 * escala);

        String^ txtVida = vidaActual + "/" + vidaMax;
        SizeF tamVidaTxt = g->MeasureString(txtVida, fEtiqueta);
        DibujarTextoConSombra(g, txtVida, fEtiqueta, Color::White,
            cajaVida.Right - tamVidaTxt.Width - 6 * escala, cajaVida.Y + 4 * escala);

        int barraX = cajaVida.X + (int)(6 * escala);
        int barraY = cajaVida.Y + (int)(18 * escala);
        int barraAncho = anchoCajaVida - (int)(12 * escala);
        int barraAlto = (int)(6 * escala);
        SolidBrush^ brBarraFondo = gcnew SolidBrush(Color::FromArgb(150, 0, 0, 0));
        g->FillRectangle(brBarraFondo, barraX, barraY, barraAncho, barraAlto);
        delete brBarraFondo;

        float pctVida = (float)vidaActual / (float)vidaMax;
        if (pctVida < 0) pctVida = 0;
        SolidBrush^ brBarraVida = gcnew SolidBrush(Color::FromArgb(255, 220, 70, 55));
        g->FillRectangle(brBarraVida, barraX, barraY, (int)(barraAncho * pctVida), barraAlto);
        delete brBarraVida;

        // --- Caja MONEDAS ---
        // Layout: [icono] MONEDA   (fila de arriba)
        //          123            (numero, fila de abajo, alineado con el icono)
        int anchoCajaChica = (int)(95 * escala);
        Rectangle cajaMonedas(cajaVida.Right + (int)(8 * escala), y, anchoCajaChica, altoCaja);
        DibujarCajaFondo(g, cajaMonedas, Color::FromArgb(212, 160, 23));

        int iconoMonTam = (int)(14 * escala);
        float xCursorMon = cajaMonedas.X + 6 * escala;

        if (iconoMoneda != nullptr) {
            g->DrawImage(iconoMoneda, xCursorMon, cajaMonedas.Y + 5 * escala, (float)iconoMonTam, (float)iconoMonTam);
            xCursorMon += iconoMonTam + 4 * escala;
        }

        DibujarTextoConSombra(g, "MONEDA", fEtiqueta, Color::FromArgb(255, 250, 215, 110),
            xCursorMon, cajaMonedas.Y + 5 * escala);

        // Numero debajo, alineado a la izquierda con el icono (no con el texto)
        DibujarTextoConSombra(g, monedas.ToString(), fNumero, Color::White,
            cajaMonedas.X + 6 * escala, cajaMonedas.Y + 16 * escala);

        // --- Caja HOJAS DE COCA ---
        Rectangle cajaCoca(cajaMonedas.Right + (int)(8 * escala), y, anchoCajaChica, altoCaja);
        DibujarCajaFondo(g, cajaCoca, Color::FromArgb(80, 170, 110));

        int iconoCocaTam = (int)(14 * escala);
        float xCursorCoca = cajaCoca.X + 6 * escala;
        if (iconoCoca != nullptr) {
            g->DrawImage(iconoCoca, xCursorCoca, cajaCoca.Y + 5 * escala, (float)iconoCocaTam, (float)iconoCocaTam);
            xCursorCoca += iconoCocaTam + 4 * escala;
        }
        DibujarTextoConSombra(g, "COCA", fEtiqueta, Color::FromArgb(255, 190, 240, 205),
            xCursorCoca, cajaCoca.Y + 5 * escala);
        DibujarTextoConSombra(g, hojasCoca.ToString(), fNumero, Color::White,
            cajaCoca.X + 6 * escala, cajaCoca.Y + 16 * escala);

        // --- Caja INFUSION DE MUNA ---
        Rectangle cajaMuna(cajaCoca.Right + (int)(8 * escala), y, anchoCajaChica, altoCaja);
        DibujarCajaFondo(g, cajaMuna, Color::FromArgb(193, 57, 43));

        int iconoMunaTam = (int)(14 * escala);
        float xCursorMuna = cajaMuna.X + 6 * escala;
        if (iconoMuna != nullptr) {
            g->DrawImage(iconoMuna, xCursorMuna, cajaMuna.Y + 5 * escala, (float)iconoMunaTam, (float)iconoMunaTam);
            xCursorMuna += iconoMunaTam + 4 * escala;
        }
        DibujarTextoConSombra(g, "MUÑA", fEtiqueta, Color::FromArgb(255, 250, 180, 170),
            xCursorMuna, cajaMuna.Y + 5 * escala);
        DibujarTextoConSombra(g, infusionesMuna.ToString(), fNumero, Color::White,
            cajaMuna.X + 6 * escala, cajaMuna.Y + 16 * escala);
    }

    // ========================================================
    //  MENU DE PAUSA (seleccion solo con mouse)
    // ========================================================
    void DibujarPausa(Graphics^ g, int vidaActual, int vidaMax, int monedas, int hojasCoca,
        int infusionesMuna, int danoBase, int danoComprado, String^ objetivoTexto, int anchoVentana, int altoVentana) {

        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        // Fondo oscuro semitransparente sobre todo el juego
        SolidBrush^ brFondoOscuro = gcnew SolidBrush(Color::FromArgb(180, 0, 0, 0));
        g->FillRectangle(brFondoOscuro, 0, 0, anchoVentana, altoVentana);
        delete brFondoOscuro;

        // Panel central (mas alto que antes para que entre la fila de Muna)
        int panelAncho = (int)(420 * escala);
        int panelAlto = (int)(580 * escala);
        int panelX = (anchoVentana - panelAncho) / 2;
        int panelY = (altoVentana - panelAlto) / 2;
        Rectangle panel(panelX, panelY, panelAncho, panelAlto);

        SolidBrush^ brPanel = gcnew SolidBrush(Color::FromArgb(255, 13, 6, 18));
        g->FillRectangle(brPanel, panel);
        delete brPanel;
        Pen^ penPanel = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 2);
        g->DrawRectangle(penPanel, panel);
        delete penPanel;

        System::Drawing::Font^ fTitulo = FuenteEscalada(fuenteTitulo, escala);
        System::Drawing::Font^ fEtiqueta = FuenteEscalada(fuenteEtiqueta, escala);
        System::Drawing::Font^ fNumero = FuenteEscalada(fuenteNumero, escala);
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall, escala);

        int margenPanel = (int)(28 * escala);
        int anchoContenido = panelAncho - margenPanel * 2;
        int cursorY = panelY + margenPanel;

        // --- Titulo ---
        String^ titulo = "JUEGO EN PAUSA";
        SizeF tamTitulo = g->MeasureString(titulo, fTitulo);
        DibujarTextoConSombra(g, titulo, fTitulo, Color::FromArgb(255, 230, 180, 40),
            panelX + (panelAncho - tamTitulo.Width) / 2.0f, (float)cursorY);
        cursorY += (int)(42 * escala);

        Pen^ penLinea = gcnew Pen(Color::FromArgb(110, 212, 160, 23), 1);
        g->DrawLine(penLinea, panelX + margenPanel, cursorY, panel.Right - margenPanel, cursorY);
        delete penLinea;
        cursorY += (int)(18 * escala);

        // --- Caja OBJETIVO ---
        int altoCajaObjetivo = (int)(85 * escala);
        Rectangle cajaObjetivo(panelX + margenPanel, cursorY, anchoContenido, altoCajaObjetivo);
        DibujarCajaFondo(g, cajaObjetivo, Color::FromArgb(212, 160, 23));

        DibujarTextoConSombra(g, "OBJETIVO ACTUAL", fEtiqueta, Color::FromArgb(255, 250, 215, 110),
            cajaObjetivo.X + 8 * escala, cajaObjetivo.Y + 6 * escala);

        DibujarTextoConSombra(g, objetivoTexto, fSmall,
            Color::White, cajaObjetivo.X + 8 * escala, cajaObjetivo.Y + 20 * escala);

        cursorY += altoCajaObjetivo + (int)(10 * escala);

        // --- Fila VIDA + MONEDAS ---
        int anchoMitad = (anchoContenido - (int)(8 * escala)) / 2;
        int altoCajaStat = (int)(48 * escala);

        Rectangle cajaVidaP(panelX + margenPanel, cursorY, anchoMitad, altoCajaStat);
        DibujarStatCentrado(g, cajaVidaP, Color::FromArgb(160, 60, 30), "VIDA", vidaActual + "/" + vidaMax, nullptr, fEtiqueta, fNumero, fSmall);

        Rectangle cajaMonedasP(cajaVidaP.Right + (int)(8 * escala), cursorY, anchoMitad, altoCajaStat);
        DibujarStatCentrado(g, cajaMonedasP, Color::FromArgb(212, 160, 23), "MONEDAS", monedas.ToString(), nullptr, fEtiqueta, fNumero, fSmall);

        // Icono de moneda en la esquina superior derecha de su caja
        if (iconoMoneda != nullptr) {
            int iconoMonTamP = (int)(16 * escala);
            g->DrawImage(iconoMoneda, cajaMonedasP.Right - iconoMonTamP - 6 * escala, cajaMonedasP.Y + 5 * escala,
                (float)iconoMonTamP, (float)iconoMonTamP);
        }

        cursorY += altoCajaStat + (int)(8 * escala);

        // --- Fila DANO HUARACA + HOJAS DE COCA (con detalle extra abajo) ---
        int altoCajaStatGrande = altoCajaStat + (int)(50 * escala);
        int danoTotal = danoBase + danoComprado;

        Rectangle cajaDano(panelX + margenPanel, cursorY, anchoMitad, altoCajaStatGrande);
        DibujarStatCentrado(g, cajaDano, Color::FromArgb(140, 110, 200), "DANO HUARACA", danoTotal.ToString(),
            "\nbase " + danoBase + " + " + danoComprado + "\n comprado", fEtiqueta, fNumero, fSmall);

        Rectangle cajaCocaP(cajaDano.Right + (int)(8 * escala), cursorY, anchoMitad, altoCajaStatGrande);
        DibujarStatCentrado(g, cajaCocaP, Color::FromArgb(80, 170, 110), "HOJAS DE COCA", hojasCoca.ToString(),
            "\ndan inmunidad\n temporal", fEtiqueta, fNumero, fSmall);

        cursorY += altoCajaStatGrande + (int)(8 * escala);

        // --- Fila INFUSION DE MUNA (sola, ancho completo) ---
        int altoCajaMuna = (int)(50 * escala);
        Rectangle cajaMuna(panelX + margenPanel, cursorY, anchoContenido, altoCajaMuna);
        DibujarCajaFondo(g, cajaMuna, Color::FromArgb(193, 57, 43));

        DibujarTextoConSombra(g, "INFUSION DE MUNA", fEtiqueta, Color::FromArgb(255, 250, 180, 170),
            cajaMuna.X + 10 * escala, cajaMuna.Y + 6 * escala);
        DibujarTextoConSombra(g, "restaura +30 vida", fSmall, Color::FromArgb(220, 250, 200, 195),
            cajaMuna.X + 10 * escala, cajaMuna.Y + 26 * escala);

        SizeF tamMunaNum = g->MeasureString(infusionesMuna.ToString(), fNumero);
        DibujarTextoConSombra(g, infusionesMuna.ToString(), fNumero, Color::White,
            cajaMuna.Right - tamMunaNum.Width - 12 * escala, cajaMuna.Y + 13 * escala);

        cursorY += altoCajaMuna + (int)(14 * escala);

        // --- Frase de ambientacion ---
        String^ frase = "\"Protege a los tuyos. \nAunque cueste todo.\"";
        SizeF tamFrase = g->MeasureString(frase, fSmall);
        DibujarTextoConSombra(g, frase, fSmall, Color::FromArgb(255, 200, 185, 150),
            panelX + (panelAncho - tamFrase.Width) / 2.0f, (float)cursorY);

        cursorY += (int)(50 * escala);

        // --- Botones REANUDAR / SALIR AL MENU ---
        // Se calculan UNA SOLA VEZ aqui mismo, en coordenadas ya reales
        // (no hace falta convertir de ida y vuelta a "coordenadas de diseno").
        int altoBoton = (int)(38 * escala);
        rectReanudar = Rectangle(panelX + margenPanel, cursorY, anchoContenido, altoBoton);
        cursorY += altoBoton + (int)(8 * escala);
        rectSalir = Rectangle(panelX + margenPanel, cursorY, anchoContenido, altoBoton);

        bool hoverReanudar = rectReanudar.Contains(mouseX, mouseY);
        bool hoverSalir = rectSalir.Contains(mouseX, mouseY);

        DibujarBotonPausa(g, "REANUDAR", rectReanudar, hoverReanudar, true, fNumero);
        DibujarBotonPausa(g, "SALIR AL MENU", rectSalir, hoverSalir, false, fNumero);
    }

    // ========================================================
    //  CONTADOR DE ENEMIGOS
    //  Reemplaza a la barra de progreso en niveles sin recorrido
    //  lineal (como el Nivel 2, que es una arena de combate, no
    //  un scroll de avance). Va en la misma posicion arriba de
    //  la pantalla.
    // ========================================================
    void DibujarContadorEnemigos(Graphics^ g, int enemigosVivos, int enemigosTotal, int rondaActual, int rondaTotal, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        System::Drawing::Font^ fEtiqueta = FuenteEscalada(fuenteEtiqueta, escala);

        String^ texto = "RONDA " + rondaActual + "/" + rondaTotal + "   -   ENEMIGOS: " + enemigosVivos + "/" + enemigosTotal;
        SizeF tamTexto = g->MeasureString(texto, fEtiqueta);

        int padding = (int)(10 * escala);
        int anchoCaja = (int)tamTexto.Width + padding * 2;
        int altoCaja = (int)(28 * escala);
        int x = (anchoVentana - anchoCaja) / 2;
        int y = (int)(16 * escala);

        Rectangle caja(x, y, anchoCaja, altoCaja);
        DibujarCajaFondo(g, caja, Color::FromArgb(193, 57, 43));

        DibujarTextoConSombra(g, texto, fEtiqueta, Color::FromArgb(255, 240, 190, 170),
            caja.X + padding, caja.Y + (altoCaja - tamTexto.Height) / 2.0f);
    }

    // ========================================================
    //  COOLDOWN DE LA EMBESTIDA (exclusivo del Nivel 3)
    //  Caja con la tecla "K" y una barra vertical que se va llenando
    //  de abajo hacia arriba mientras se recarga. Cuando ya esta lista,
    //  se pone dorada brillante y dice "LISTO" en vez de segundos.
    //  Se dibuja arriba a la derecha, sin chocar con nada mas del HUD.
    // ========================================================
    void DibujarCooldownEmbestida(Graphics^ g, int cooldownActual, int cooldownMax, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        int tam = (int)(56 * escala);
        int margen = (int)(16 * escala);
        int x = anchoVentana - tam - margen;
        int y = margen;

        Rectangle caja(x, y, tam, tam);

        bool listo = (cooldownActual <= 0);
        float pctListo = 1.0f - (float)cooldownActual / (float)cooldownMax; // 0 = recien usada, 1 = lista
        if (pctListo < 0) pctListo = 0;
        if (pctListo > 1) pctListo = 1;

        // Fondo de la caja (mas oscuro mientras esta en cooldown)
        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(160, 20, 12, 10));
        g->FillRectangle(brFondo, caja);
        delete brFondo;

        // Relleno vertical de abajo hacia arriba, indicando cuanto falta
        int altoRelleno = (int)(tam * pctListo);
        Color colorRelleno = listo ? Color::FromArgb(220, 212, 160, 23) : Color::FromArgb(180, 160, 60, 30);
        SolidBrush^ brRelleno = gcnew SolidBrush(colorRelleno);
        g->FillRectangle(brRelleno, caja.X, caja.Bottom - altoRelleno, tam, altoRelleno);
        delete brRelleno;

        Pen^ penBorde = gcnew Pen(listo ? Color::FromArgb(255, 230, 180, 40) : Color::FromArgb(255, 160, 60, 30), 2 * escala);
        g->DrawRectangle(penBorde, caja);
        delete penBorde;

        // Letra "K" centrada arriba de la caja
        System::Drawing::Font^ fTecla = FuenteEscalada(fuenteNumero, escala);
        SizeF tamK = g->MeasureString("K", fTecla);
        DibujarTextoConSombra(g, "K", fTecla, Color::White,
            caja.X + (tam - tamK.Width) / 2.0f, caja.Y + 4 * escala);

        // Texto de estado: "LISTO" en dorado, o los segundos restantes
        System::Drawing::Font^ fEstado = FuenteEscalada(fuenteEtiqueta, escala);
        String^ txtEstado = listo ? "LISTO" : (Math::Ceiling(cooldownActual / 60.0)).ToString("0") + "s";
        SizeF tamEstado = g->MeasureString(txtEstado, fEstado);
        DibujarTextoConSombra(g, txtEstado, fEstado, listo ? Color::FromArgb(255, 250, 215, 110) : Color::FromArgb(255, 230, 210, 190),
            caja.X + (tam - tamEstado.Width) / 2.0f, caja.Bottom - tamEstado.Height - 4 * escala);
    }

    // ========================================================
    //  PANTALLA DE DERROTA
    //  Se dibuja cuando jugadorVivo == false (vida llego a 0).
    //  Tiene un solo boton: "REINICIAR NIVEL", que reinicia el
    //  Nivel 1 desde el principio (mismo patron que "Salir al menu").
    // ========================================================
    void DibujarDerrota(Graphics^ g, int anchoVentana, int altoVentana) {
        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        // Fondo rojo oscuro semitransparente, mas dramatico que el de pausa.
        SolidBrush^ brFondoOscuro = gcnew SolidBrush(Color::FromArgb(210, 25, 5, 8));
        g->FillRectangle(brFondoOscuro, 0, 0, anchoVentana, altoVentana);
        delete brFondoOscuro;

        int panelAncho = (int)(420 * escala);
        int panelAlto = (int)(260 * escala);
        int panelX = (anchoVentana - panelAncho) / 2;
        int panelY = (altoVentana - panelAlto) / 2;
        Rectangle panel(panelX, panelY, panelAncho, panelAlto);

        SolidBrush^ brPanel = gcnew SolidBrush(Color::FromArgb(255, 18, 6, 8));
        g->FillRectangle(brPanel, panel);
        delete brPanel;
        Pen^ penPanel = gcnew Pen(Color::FromArgb(255, 193, 57, 43), 2);
        g->DrawRectangle(penPanel, panel);
        delete penPanel;

        System::Drawing::Font^ fTitulo = FuenteEscalada(fuenteTitulo, escala);
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall, escala);
        System::Drawing::Font^ fNumero = FuenteEscalada(fuenteNumero, escala);

        int margenPanel = (int)(28 * escala);
        int anchoContenido = panelAncho - margenPanel * 2;
        int cursorY = panelY + margenPanel + (int)(10 * escala);

        // --- Titulo ---
        String^ titulo = "HAS CAIDO";
        SizeF tamTitulo = g->MeasureString(titulo, fTitulo);
        DibujarTextoConSombra(g, titulo, fTitulo, Color::FromArgb(255, 220, 70, 55),
            panelX + (panelAncho - tamTitulo.Width) / 2.0f, (float)cursorY);
        cursorY += (int)(48 * escala);

        Pen^ penLinea = gcnew Pen(Color::FromArgb(110, 193, 57, 43), 1);
        g->DrawLine(penLinea, panelX + margenPanel, cursorY, panel.Right - margenPanel, cursorY);
        delete penLinea;
        cursorY += (int)(16 * escala);

        // --- Frase tematica ---
        String^ frase1 = "\"Ella esta a salvo. Y eso me basta.\"";
        String^ frase2 = "El camino termina aqui... por ahora.";
        SizeF tamFrase1 = g->MeasureString(frase1, fSmall);
        SizeF tamFrase2 = g->MeasureString(frase2, fSmall);
        DibujarTextoConSombra(g, frase1, fSmall, Color::FromArgb(255, 232, 220, 192),
            panelX + (panelAncho - tamFrase1.Width) / 2.0f, (float)cursorY);
        cursorY += (int)(20 * escala);
        DibujarTextoConSombra(g, frase2, fSmall, Color::FromArgb(220, 180, 150, 140),
            panelX + (panelAncho - tamFrase2.Width) / 2.0f, (float)cursorY);

        cursorY += (int)(40 * escala);

        // --- Boton REINICIAR NIVEL ---
        int altoBoton = (int)(40 * escala);
        rectReiniciarDerrota = Rectangle(panelX + margenPanel, cursorY, anchoContenido, altoBoton);
        bool hoverReiniciar = rectReiniciarDerrota.Contains(mouseX, mouseY);

        SolidBrush^ brBotonFondo = gcnew SolidBrush(hoverReiniciar
            ? Color::FromArgb(90, 193, 57, 43)
            : Color::FromArgb(46, 193, 57, 43));
        g->FillRectangle(brBotonFondo, rectReiniciarDerrota);
        delete brBotonFondo;
        Pen^ penBotonBorde = gcnew Pen(Color::FromArgb(255, 220, 70, 55), 1);
        g->DrawRectangle(penBotonBorde, rectReiniciarDerrota);
        delete penBotonBorde;

        String^ txtBoton = "REINICIAR NIVEL";
        SizeF tamBoton = g->MeasureString(txtBoton, fNumero);
        DibujarTextoConSombra(g, txtBoton, fNumero, Color::FromArgb(255, 240, 200, 195),
            rectReiniciarDerrota.X + (rectReiniciarDerrota.Width - tamBoton.Width) / 2.0f,
            rectReiniciarDerrota.Y + (rectReiniciarDerrota.Height - tamBoton.Height) / 2.0f);
    }

private:
    // Dibuja una caja de estadistica con titulo + numero centrado, y opcionalmente
    // una linea de detalle pequena debajo (usada para "Dano Huaraca" y "Hojas de Coca").
    void DibujarStatCentrado(Graphics^ g, Rectangle r, Color colorAcento, String^ etiqueta, String^ valor,
        String^ detalle, System::Drawing::Font^ fEtiqueta, System::Drawing::Font^ fNumero, System::Drawing::Font^ fSmall) {
        DibujarCajaFondo(g, r, colorAcento);

        Color colorEtiquetaClaro = Color::FromArgb(255,
            Math::Min(255, colorAcento.R + 70),
            Math::Min(255, colorAcento.G + 70),
            Math::Min(255, colorAcento.B + 70));

        DibujarTextoConSombra(g, etiqueta, fEtiqueta, colorEtiquetaClaro, r.X + 8.0f, r.Y + 5.0f);

        SizeF tamValor = g->MeasureString(valor, fNumero);
        float yValor = detalle == nullptr ? r.Y + r.Height / 2.0f : r.Y + 25.0f;
        DibujarTextoConSombra(g, valor, fNumero, Color::White, r.X + (r.Width - tamValor.Width) / 2.0f, yValor);

        if (detalle != nullptr) {
            SizeF tamDetalle = g->MeasureString(detalle, fSmall);
            DibujarTextoConSombra(g, detalle, fSmall, colorEtiquetaClaro, r.X + (r.Width - tamDetalle.Width) / 2.0f, r.Y + 33.0f);
        }
    }

    void DibujarBotonPausa(Graphics^ g, String^ texto, Rectangle r, bool hover, bool esPrincipal, System::Drawing::Font^ fuente) {
        SolidBrush^ brFondo = gcnew SolidBrush(
            esPrincipal
            ? (hover ? Color::FromArgb(90, 212, 160, 23) : Color::FromArgb(46, 212, 160, 23))
            : (hover ? Color::FromArgb(50, 160, 60, 30) : Color::FromArgb(13, 212, 160, 23)));
        g->FillRectangle(brFondo, r);
        delete brFondo;

        Pen^ penBorde = gcnew Pen(
            esPrincipal ? Color::FromArgb(255, 212, 160, 23) : Color::FromArgb(255, 160, 60, 30), 1);
        g->DrawRectangle(penBorde, r);
        delete penBorde;

        SolidBrush^ brTexto = gcnew SolidBrush(
            esPrincipal ? Color::FromArgb(255, 230, 180, 40) : Color::FromArgb(255, 216, 205, 184));
        SizeF tamTexto = g->MeasureString(texto, fuente);
        g->DrawString(texto, fuente, brTexto, r.X + (r.Width - tamTexto.Width) / 2.0f, r.Y + (r.Height - tamTexto.Height) / 2.0f);
        delete brTexto;
    }

    void DibujarCajaFondo(Graphics^ g, Rectangle r, Color colorAcento) {
        SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(120, 0, 0, 0));
        g->FillRectangle(brFondo, r);
        delete brFondo;
        Pen^ penBorde = gcnew Pen(Color::FromArgb(130, colorAcento.R, colorAcento.G, colorAcento.B), 1);
        g->DrawRectangle(penBorde, r);
        delete penBorde;
    }

    System::Drawing::Font^ FuenteEscalada(System::Drawing::Font^ base, float escala) {
        return gcnew System::Drawing::Font(base->FontFamily, base->Size * escala, base->Style);
    }
};