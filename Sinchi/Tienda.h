#pragma once
#include "Recursos.h"
#include "Constantes.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

// ============================================================
//  CTienda
//  Menu de compra del Camayoc. Se abre al presionar E estando
//  cerca de el (ver GameManager.h). Todo se selecciona con mouse,
//  igual que el menu de pausa (Menu.h / HUD.h).
//
//  4 items fijos (arreglo de tamano fijo, no List<>):
//    0 = Huaraca         (desbloquea el ataque a distancia)
//    1 = Mejora de dano   (+5 de dano a la huaraca)
//    2 = Hojas de coca    (+1 hoja disponible)
//    3 = Infusion de Muna (se guarda como item, restaura +30 vida al usarla con V)
//
//  ICONOS: si existen icono_huaraca.png, icono_dano.png,
//  icono_coca.png, icono_muna.png (64x64, fondo transparente),
//  se dibujan junto a cada item. Si no existen, simplemente no
//  se dibuja nada ahi (no truena el juego).
// ============================================================
public ref class CTienda {
private:
    static const int CANTIDAD_ITEMS = 4;

    // Limite de compras de "MEJORA DE DANO": antes se podia comprar
    // infinitas veces (+5 cada vez), lo que hacia el juego demasiado
    // facil (mataba al jefe en 3 huaracazos). Ahora sube menos por
    // compra Y tiene un tope de compras totales.
    static const int DANO_POR_MEJORA = 2;
    static const int MAX_COMPRAS_MEJORA_DANO = 3; // max +6 de dano comprado en total

    array<String^>^ nombres;
    array<String^>^ descripciones;
    array<int>^ precios;
    array<Image^>^ iconos;

    // Rectangulos REALES (ya escalados) de cada fila de item, calculados
    // la ultima vez que se dibujo la tienda. Se usan para detectar clicks.
    array<Rectangle>^ rectItems;
    Rectangle rectCerrar;

    int mouseX, mouseY;

    // Icono de moneda (10x12px original, se escala hacia arriba al dibujar).
    Image^ iconoMoneda;

    System::Drawing::Font^ fuenteTitulo;
    System::Drawing::Font^ fuenteNombre;
    System::Drawing::Font^ fuenteDetalle;
    System::Drawing::Font^ fuentePrecio;

public:
    CTienda() {
        nombres = gcnew array<String^>(CANTIDAD_ITEMS) {
            "HUARACA",
                "MEJORA DE DANO",
                "HOJAS DE COCA",
                "INFUSION DE MUNA"
        };
        descripciones = gcnew array<String^>(CANTIDAD_ITEMS) {
            "desbloquea el ataque a distancia",
                "+2 de dano a la huaraca (max 3 compras)",
                "+1 hoja, dan inmunidad temporal",
                "restaura +30 de vida (usar con V)"
        };
        // PARA TANTEAR: cambia estos 4 numeros para ajustar los precios.
        precios = gcnew array<int>(CANTIDAD_ITEMS) { 80, 50, 20, 35 };

        iconos = gcnew array<Image^>(CANTIDAD_ITEMS);
        try { iconos[0] = CRecursos::Imagen("Imagenes\\huaraca.png"); }
        catch (...) {}
        try { iconos[1] = CRecursos::Imagen("Imagenes\\aumento.png"); }
        catch (...) {}
        try { iconos[2] = CRecursos::Imagen("Imagenes\\coca.png"); }
        catch (...) {}
        try { iconos[3] = CRecursos::Imagen("Imagenes\\muna.png"); }
        catch (...) {}

        rectItems = gcnew array<Rectangle>(CANTIDAD_ITEMS);
        rectCerrar = Rectangle(0, 0, 0, 0);

        mouseX = 0;
        mouseY = 0;

        try { iconoMoneda = CRecursos::Imagen("Imagenes\\Sprites\\moneda.png"); }
        catch (...) { iconoMoneda = nullptr; }

        fuenteTitulo = gcnew System::Drawing::Font("Courier New", 20, FontStyle::Bold);
        fuenteNombre = gcnew System::Drawing::Font("Courier New", 13, FontStyle::Bold);
        fuenteDetalle = gcnew System::Drawing::Font("Courier New", 10, FontStyle::Regular);
        fuentePrecio = gcnew System::Drawing::Font("Courier New", 12, FontStyle::Bold);
    }

    void ActualizarMouse(int x, int y) {
        mouseX = x;
        mouseY = y;
    }

    // Devuelve el indice del item (0..3) si se hizo click y se pudo comprar,
    // -1 si se hizo click en "Cerrar tienda", -2 si no se hizo click en nada util.
    // monedas/hojasCoca/infusionesMuna/danoComprado/tieneHuaraca se actualizan
    // por referencia (%) directamente aqui si la compra fue exitosa.
    int ProcesarClick(int clickX, int clickY, int% monedas, int% hojasCoca, int% infusionesMuna,
        int% danoComprado, bool% tieneHuaraca) {

        if (rectCerrar.Contains(clickX, clickY)) return -1;

        for (int i = 0; i < CANTIDAD_ITEMS; i++) {
            if (!rectItems[i].Contains(clickX, clickY)) continue;

            // No alcanzan las monedas: no pasa nada, se queda en la tienda.
            if (monedas < precios[i]) return -2;

            // Compra exitosa: descuenta monedas y aplica el efecto segun el item.
            monedas -= precios[i];

            switch (i) {
            case 0: tieneHuaraca = true;       break; // Huaraca
            case 1:
                // Limite de compras: evita que el dano de Kusi se
                // dispare sin control (antes sin limite, +5 cada vez).
                if (danoComprado < DANO_POR_MEJORA * MAX_COMPRAS_MEJORA_DANO) {
                    danoComprado += DANO_POR_MEJORA;
                }
                else {
                    monedas += precios[i]; // devuelve las monedas, no se pudo comprar
                    return -2;
                }
                break;
            case 2: hojasCoca += 1;             break; // Hojas de coca
            case 3: infusionesMuna += 1;        break; // Infusion de Muna (se guarda, se usa con V)
            }

            return i;
        }

        return -2;
    }

    // ========================================================
    //  DIBUJADO
    // ========================================================
    void Dibujar(Graphics^ g, int monedas, int hojasCoca, int danoBase, int danoComprado,
        bool tieneHuaraca, int anchoVentana, int altoVentana) {

        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

        // Fondo oscuro semitransparente sobre todo el juego
        SolidBrush^ brFondoOscuro = gcnew SolidBrush(Color::FromArgb(190, 0, 0, 0));
        g->FillRectangle(brFondoOscuro, 0, 0, anchoVentana, altoVentana);
        delete brFondoOscuro;

        int panelAncho = (int)(460 * escala);
        int panelAlto = (int)(560 * escala);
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
        System::Drawing::Font^ fNombre = FuenteEscalada(fuenteNombre, escala);
        System::Drawing::Font^ fDetalle = FuenteEscalada(fuenteDetalle, escala);
        System::Drawing::Font^ fPrecio = FuenteEscalada(fuentePrecio, escala);

        int margenPanel = (int)(26 * escala);
        int anchoContenido = panelAncho - margenPanel * 2;
        int cursorY = panelY + margenPanel;

        // --- Titulo ---
        String^ titulo = "TIENDA DEL CAMAYOC";
        SizeF tamTitulo = g->MeasureString(titulo, fTitulo);
        SolidBrush^ brTitulo = gcnew SolidBrush(Color::FromArgb(255, 212, 160, 23));
        g->DrawString(titulo, fTitulo, brTitulo, panelX + (panelAncho - tamTitulo.Width) / 2.0f, (float)cursorY);
        delete brTitulo;
        cursorY += (int)(28 * escala);

        // --- Frase ---
        String^ frase = "\"Toma lo que necesites para el camino que viene.\"";
        SizeF tamFrase = g->MeasureString(frase, fDetalle);
        SolidBrush^ brFrase = gcnew SolidBrush(Color::FromArgb(255, 138, 122, 90));
        g->DrawString(frase, fDetalle, brFrase, panelX + (panelAncho - tamFrase.Width) / 2.0f, (float)cursorY);
        delete brFrase;
        cursorY += (int)(22 * escala);

        Pen^ penLinea = gcnew Pen(Color::FromArgb(110, 212, 160, 23), 1);
        g->DrawLine(penLinea, panelX + margenPanel, cursorY, panel.Right - margenPanel, cursorY);
        delete penLinea;
        cursorY += (int)(14 * escala);

        // --- Caja de monedas actuales ---
        int altoCajaMonedas = (int)(34 * escala);
        Rectangle cajaMonedas(panelX + margenPanel, cursorY, anchoContenido, altoCajaMonedas);
        SolidBrush^ brCM = gcnew SolidBrush(Color::FromArgb(40, 212, 160, 23));
        g->FillRectangle(brCM, cajaMonedas);
        delete brCM;
        Pen^ penCM = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 1);
        g->DrawRectangle(penCM, cajaMonedas);
        delete penCM;

        SolidBrush^ brCMTexto = gcnew SolidBrush(Color::FromArgb(255, 212, 160, 23));
        g->DrawString("TUS MONEDAS", fDetalle, brCMTexto, cajaMonedas.X + 10 * escala, cajaMonedas.Y + 9 * escala);
        delete brCMTexto;

        String^ txtMonedas = monedas.ToString();
        SizeF tamMonedas = g->MeasureString(txtMonedas, fNombre);
        float xNumeroMonedas = cajaMonedas.Right - tamMonedas.Width - 10 * escala;

        // Icono de moneda, justo a la izquierda del numero
        if (iconoMoneda != nullptr) {
            int iconoMonTam = (int)(18 * escala);
            float xIcono = xNumeroMonedas - iconoMonTam - 6 * escala;
            g->DrawImage(iconoMoneda, xIcono, cajaMonedas.Y + (cajaMonedas.Height - iconoMonTam) / 2.0f,
                (float)iconoMonTam, (float)iconoMonTam);
        }

        SolidBrush^ brMonedasNum = gcnew SolidBrush(Color::FromArgb(255, 240, 230, 200));
        g->DrawString(txtMonedas, fNombre, brMonedasNum, xNumeroMonedas, cajaMonedas.Y + 7 * escala);
        delete brMonedasNum;

        cursorY += altoCajaMonedas + (int)(12 * escala);

        // --- Los 4 items ---
        int altoItem = (int)(58 * escala);
        int espacioItem = (int)(8 * escala);

        // Colores distintos por categoria de item, igual que en el HUD/pausa
        array<Color>^ coloresItem = {
            Color::FromArgb(140, 110, 200), // Huaraca - morado (igual que dano en pausa)
            Color::FromArgb(140, 110, 200), // Mejora de dano - morado
            Color::FromArgb(80, 170, 110),  // Coca - verde
            Color::FromArgb(193, 57, 43)    // Muna - rojo (curacion)
        };

        for (int i = 0; i < CANTIDAD_ITEMS; i++) {
            Rectangle r(panelX + margenPanel, cursorY, anchoContenido, altoItem);
            rectItems[i] = r; // guarda la posicion REAL para ProcesarClick()

            bool yaComprado = (i == 0 && tieneHuaraca) ||
                (i == 1 && danoComprado >= DANO_POR_MEJORA * MAX_COMPRAS_MEJORA_DANO);
            bool alcanzaMonedas = monedas >= precios[i];
            bool hover = r.Contains(mouseX, mouseY) && !yaComprado;

            Color colorBase = coloresItem[i];
            int alphaFondo = hover ? 50 : 26;
            SolidBrush^ brFondo = gcnew SolidBrush(Color::FromArgb(alphaFondo, colorBase.R, colorBase.G, colorBase.B));
            g->FillRectangle(brFondo, r);
            delete brFondo;

            Pen^ penBorde = gcnew Pen(Color::FromArgb(yaComprado ? 60 : 200, colorBase.R, colorBase.G, colorBase.B), 1);
            g->DrawRectangle(penBorde, r);
            delete penBorde;

            // --- Icono (si existe el archivo) ---
            int iconoTam = (int)(40 * escala);
            int iconoX = r.X + (int)(8 * escala);
            int iconoY = r.Y + (r.Height - iconoTam) / 2;
            if (iconos[i] != nullptr) {
                g->DrawImage(iconos[i], iconoX, iconoY, iconoTam, iconoTam);
            }
            int textoX = iconoX + iconoTam + (int)(10 * escala);

            // --- Nombre y descripcion ---
            SolidBrush^ brNombre = gcnew SolidBrush(Color::FromArgb(255, colorBase.R + 60 > 255 ? 255 : colorBase.R + 60,
                colorBase.G + 60 > 255 ? 255 : colorBase.G + 60,
                colorBase.B + 60 > 255 ? 255 : colorBase.B + 60));
            g->DrawString(nombres[i], fNombre, brNombre, (float)textoX, r.Y + 8 * escala);
            delete brNombre;

            SolidBrush^ brDetalle = gcnew SolidBrush(Color::FromArgb(200, colorBase.R, colorBase.G, colorBase.B));
            g->DrawString(descripciones[i], fDetalle, brDetalle, (float)textoX, r.Y + 28 * escala);
            delete brDetalle;

            // --- Precio o "COMPRADO" ---
            int anchoEtiquetaPrecio = (int)(80 * escala);
            int altoEtiquetaPrecio = (int)(26 * escala);
            Rectangle rPrecio(r.Right - anchoEtiquetaPrecio - (int)(10 * escala),
                r.Y + (r.Height - altoEtiquetaPrecio) / 2,
                anchoEtiquetaPrecio, altoEtiquetaPrecio);

            if (yaComprado) {
                SolidBrush^ brPrecioFondo = gcnew SolidBrush(Color::FromArgb(30, 150, 150, 150));
                g->FillRectangle(brPrecioFondo, rPrecio);
                delete brPrecioFondo;
                SolidBrush^ brPrecioTexto = gcnew SolidBrush(Color::FromArgb(180, 150, 150, 150));
                String^ txt = "LISTO";
                SizeF tamTxt = g->MeasureString(txt, fDetalle);
                g->DrawString(txt, fDetalle, brPrecioTexto, rPrecio.X + (rPrecio.Width - tamTxt.Width) / 2.0f, rPrecio.Y + (rPrecio.Height - tamTxt.Height) / 2.0f);
                delete brPrecioTexto;
            }
            else {
                Color colorPrecio = alcanzaMonedas ? Color::FromArgb(255, 212, 160, 23) : Color::FromArgb(255, 120, 60, 60);
                SolidBrush^ brPrecioFondo = gcnew SolidBrush(Color::FromArgb(40, colorPrecio.R, colorPrecio.G, colorPrecio.B));
                g->FillRectangle(brPrecioFondo, rPrecio);
                delete brPrecioFondo;
                Pen^ penPrecioBorde = gcnew Pen(colorPrecio, 1);
                g->DrawRectangle(penPrecioBorde, rPrecio);
                delete penPrecioBorde;
                SolidBrush^ brPrecioTexto = gcnew SolidBrush(colorPrecio);
                String^ txt = precios[i].ToString();
                SizeF tamTxt = g->MeasureString(txt, fPrecio);

                int iconoPrecioTam = (int)(14 * escala);
                int anchoTotal = (int)(tamTxt.Width + (iconoMoneda != nullptr ? iconoPrecioTam + 4 * escala : 0));
                float xInicio = rPrecio.X + (rPrecio.Width - anchoTotal) / 2.0f;

                g->DrawString(txt, fPrecio, brPrecioTexto, xInicio, rPrecio.Y + (rPrecio.Height - tamTxt.Height) / 2.0f);

                if (iconoMoneda != nullptr) {
                    float xIconoPrecio = xInicio + tamTxt.Width + 4 * escala;
                    g->DrawImage(iconoMoneda, xIconoPrecio, rPrecio.Y + (rPrecio.Height - iconoPrecioTam) / 2.0f,
                        (float)iconoPrecioTam, (float)iconoPrecioTam);
                }
                delete brPrecioTexto;
            }

            cursorY += altoItem + espacioItem;
        }

        cursorY += (int)(6 * escala);

        Pen^ penLinea2 = gcnew Pen(Color::FromArgb(80, 212, 160, 23), 1);
        g->DrawLine(penLinea2, panelX + margenPanel, cursorY, panel.Right - margenPanel, cursorY);
        delete penLinea2;
        cursorY += (int)(14 * escala);

        // --- Boton Cerrar tienda ---
        int altoBoton = (int)(36 * escala);
        rectCerrar = Rectangle(panelX + margenPanel, cursorY, anchoContenido, altoBoton);
        bool hoverCerrar = rectCerrar.Contains(mouseX, mouseY);

        SolidBrush^ brCerrarFondo = gcnew SolidBrush(hoverCerrar
            ? Color::FromArgb(50, 160, 60, 30)
            : Color::FromArgb(15, 212, 160, 23));
        g->FillRectangle(brCerrarFondo, rectCerrar);
        delete brCerrarFondo;
        Pen^ penCerrarBorde = gcnew Pen(Color::FromArgb(255, 160, 60, 30), 1);
        g->DrawRectangle(penCerrarBorde, rectCerrar);
        delete penCerrarBorde;

        SolidBrush^ brCerrarTexto = gcnew SolidBrush(Color::FromArgb(255, 216, 205, 184));
        String^ txtCerrar = "CERRAR TIENDA";
        SizeF tamCerrar = g->MeasureString(txtCerrar, fNombre);
        g->DrawString(txtCerrar, fNombre, brCerrarTexto,
            rectCerrar.X + (rectCerrar.Width - tamCerrar.Width) / 2.0f,
            rectCerrar.Y + (rectCerrar.Height - tamCerrar.Height) / 2.0f);
        delete brCerrarTexto;
    }

private:
    System::Drawing::Font^ FuenteEscalada(System::Drawing::Font^ base, float escala) {
        return gcnew System::Drawing::Font(base->FontFamily, base->Size * escala, base->Style);
    }
};