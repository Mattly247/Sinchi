#pragma once
#include "Constantes.h"

using namespace System;
using namespace System::IO;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Windows::Forms;

public ref class MenuPrincipal {
private:
    enum class Pantalla { MENU, CONFIGURACION, CREDITOS, CONTROLES };
    Pantalla pantallaActual;

    array<String^>^ opcionesMenu;
    int opcionSeleccionada; // -1 = ninguna (mouse hover)
    int volumenMusica;
    int volumenEfectos;

    array<String^>^ nombresControles;
    array<Keys>^ teclaControles;
    int controlEditando;

    // Desplazamiento vertical (en pixeles de DISENO) de la lista de
    // controles, para poder ver todos aunque no entren en el panel.
    // 0 = arriba del todo. Crece en negativo al subir el scroll (la
    // lista se mueve hacia arriba para mostrar los controles de abajo).
    int scrollControles;

    // true mientras el usuario mantiene presionado el "thumb" (la parte
    // arrastrable) de la scrollbar de Controles con el mouse.
    bool arrastrandoScrollbar;

    // Posicion REAL (ya escalada) del thumb de la scrollbar, calculada
    // la ultima vez que se dibujo DibujarControles(). Se usa despues
    // para saber si el click/arrastre cayo encima de el.
    Rectangle rectScrollbarThumb;

    int   frameAnimacion;
    float alphaParticulas;
    bool  subiendo;

    // Mouse en coordenadas REALES de pantalla (sin escalar)
    int mouseX, mouseY;

    // Factor de escala actual: se recalcula cada frame con el tamano real de la ventana
    float escalaX, escalaY;
    int   anchoReal, altoReal;

    ref struct Particula {
        float x, y, vel, tam, alpha;
    };
    // Arreglo fijo de particulas decorativas. Siempre son exactamente
    // CANTIDAD_PARTICULAS (no hace falta una lista que crezca).
    static const int CANTIDAD_PARTICULAS = 60;
    array<Particula^>^ particulas;

    // Rectangulos en coordenadas de DISENO (1280x720). Se escalan al dibujar/detectar clic.
    array<Rectangle>^ rectOpcionesDiseno;
    Rectangle rectBotonControlesDiseno;
    Rectangle rectBotonVolverDiseno;
    Rectangle rectBarraMusicaDiseno;
    Rectangle rectBarraEfectosDiseno;

    Color colorFondo = Color::FromArgb(255, 10, 6, 20);
    Color colorDorado = Color::FromArgb(255, 212, 160, 23);
    Color colorTerracota = Color::FromArgb(255, 160, 60, 30);
    Color colorBlanco = Color::FromArgb(255, 240, 230, 200);
    Color colorSeleccion = Color::FromArgb(255, 230, 180, 40);

    System::Drawing::Font^ fuenteTitulo;
    System::Drawing::Font^ fuenteSubtitulo;
    System::Drawing::Font^ fuenteMenu;
    System::Drawing::Font^ fuenteSmall;

    // Imagenes de fondo fijas (1672x941). Todas viven en la misma carpeta
    // del proyecto: Imagenes\backgrounds\. El titulo de cada pantalla YA
    // esta dibujado dentro de la imagen (CONFIGURACION, CREDITOS, etc.),
    // asi que el codigo solo dibuja los elementos interactivos encima.
    Bitmap^ imagenFondoMenu;
    Bitmap^ imagenFondoConfiguracion;
    Bitmap^ imagenFondoCreditos;

public:
    bool quiereJugar;

    MenuPrincipal() {
        fuenteTitulo = gcnew System::Drawing::Font("Courier New", 72, FontStyle::Bold);
        fuenteSubtitulo = gcnew System::Drawing::Font("Courier New", 18, FontStyle::Bold);
        fuenteMenu = gcnew System::Drawing::Font("Courier New", 22, FontStyle::Bold);
        fuenteSmall = gcnew System::Drawing::Font("Courier New", 13, FontStyle::Regular);

        pantallaActual = Pantalla::MENU;
        opcionSeleccionada = -1;
        volumenMusica = 80;
        volumenEfectos = 80;
        controlEditando = -1;
        scrollControles = 0;
        arrastrandoScrollbar = false;
        rectScrollbarThumb = Rectangle(0, 0, 0, 0);
        frameAnimacion = 0;
        alphaParticulas = 0.0f;
        subiendo = true;
        quiereJugar = false;
        mouseX = mouseY = 0;

        escalaX = 1.0f; escalaY = 1.0f;
        anchoReal = PANTALLA_ANCHO; altoReal = PANTALLA_ALTO;

        opcionesMenu = gcnew array<String^>{
            "INICIAR JUEGO",
                "CONFIGURACION",
                "CREDITOS",
                "SALIR"
        };

        // Posiciones de los 4 botones, medidas sobre el mockup de referencia
        // (imagen de referencia original 1600x900) y convertidas a coordenadas de DISENO
        // (1280x720) con el factor 0.8 (1280/1600 = 720/900 = 0.8, la
        // imagen tiene la misma proporcion 16:9 que la resolucion de diseno).
        //
        // PARA RECALIBRAR: si el boton no cae exactamente sobre el dibujo
        // de la imagen, mide de nuevo en menu.jpeg/mockup (en pixeles REALES
        // de la imagen original de referencia) y multiplica X/Y/ancho/alto por 0.8. Nota: el mockup ahora es 1672x941, pero como el fondo siempre se estira para llenar la ventana (ver DibujarFondoImagen), el tamano real del archivo .png no afecta la posicion de los botones.
        int botonAncho = 376, botonAlto = 37;
        int botonX = 452;      // (565 * 0.8)
        int startY = 316;      // (395 * 0.8)
        int esp = 56;          // separacion vertical entre botones (70 * 0.8)
        rectOpcionesDiseno = gcnew array<Rectangle>(4);
        for (int i = 0; i < 4; i++)
            rectOpcionesDiseno[i] = Rectangle(botonX, startY + i * esp, botonAncho, botonAlto);

        CargarFondos();

        rectBotonControlesDiseno = Rectangle(440, 430, 400, 46);
        rectBotonVolverDiseno = Rectangle(440, 500, 400, 46);
        rectBarraMusicaDiseno = Rectangle(440, 258, 400, 24);
        rectBarraEfectosDiseno = Rectangle(440, 358, 400, 24);

        // PARA AGREGAR UN CONTROL NUEVO: agrega su nombre aqui Y su tecla
        // en teclaControles, EN LA MISMA POSICION (ambos arreglos deben
        // tener la misma cantidad de elementos, en el mismo orden).
        nombresControles = gcnew array<String^>{
            "MOVER ARRIBA", "MOVER ABAJO", "MOVER IZQUIERDA", "MOVER DERECHA",
                "CORRER", "USAR HUARACA", "GOLPE CUERPO A CUERPO",
                "COMER COCA", "USAR MUNA", "INTERACTUAR", "PAUSA"
        };
        teclaControles = gcnew array<Keys>{
            Keys::W, Keys::S, Keys::A, Keys::D,
                Keys::ShiftKey, Keys::L, Keys::K,
                Keys::C, Keys::V, Keys::E, Keys::Escape
        };

        particulas = gcnew array<Particula^>(CANTIDAD_PARTICULAS);
        Random^ rng = gcnew Random();
        for (int i = 0; i < CANTIDAD_PARTICULAS; i++) {
            Particula^ p = gcnew Particula();
            p->x = (float)(rng->Next(0, PANTALLA_ANCHO));
            p->y = (float)(rng->Next(0, PANTALLA_ALTO));
            p->vel = (float)(rng->NextDouble() * 0.4 + 0.1);
            p->tam = (float)(rng->NextDouble() * 2.5 + 1.0);
            p->alpha = (float)(rng->NextDouble() * 0.6 + 0.2);
            particulas[i] = p;
        }
    }

    ~MenuPrincipal() {
        if (fuenteTitulo)    delete fuenteTitulo;
        if (fuenteSubtitulo) delete fuenteSubtitulo;
        if (fuenteMenu)      delete fuenteMenu;
        if (fuenteSmall)     delete fuenteSmall;
        if (imagenFondoMenu)          delete imagenFondoMenu;
        if (imagenFondoConfiguracion) delete imagenFondoConfiguracion;
        if (imagenFondoCreditos)      delete imagenFondoCreditos;
    }

    void CargarFondos() {
        imagenFondoMenu = CargarImagenFondo("Imagenes\\backgrounds\\menu.png");
        imagenFondoConfiguracion = CargarImagenFondo("Imagenes\\backgrounds\\configuracion.png");
        imagenFondoCreditos = CargarImagenFondo("Imagenes\\backgrounds\\creditos.png");
    }

    // Carga cualquier imagen de fondo de forma EAGER: se leen todos los
    // bytes a un MemoryStream y se CLONA el Bitmap antes de cerrar el
    // stream. Esto evita el error clasico de GDI+ ("A generic error
    // occurred in GDI+") que pasa cuando el Bitmap queda enganchado a un
    // stream que ya se cerro o al archivo original bloqueado en disco.
    Bitmap^ CargarImagenFondo(String^ ruta) {
        try {
            array<Byte>^ datos = File::ReadAllBytes(ruta);
            MemoryStream^ ms = gcnew MemoryStream(datos);
            Bitmap^ temporal = gcnew Bitmap(ms);
            Bitmap^ clon = gcnew Bitmap(temporal); // clon independiente del stream
            delete temporal;
            delete ms;
            return clon;
        }
        catch (Exception^) {
            // Si el archivo no esta o falla la carga, no se rompe el juego:
            // simplemente no habra imagen de fondo (se ve el degradado de
            // emergencia dibujado en cada pantalla).
            return nullptr;
        }
    }

    // Debe llamarse cada frame ANTES de Dibujar/ProcesarMouse*, con el tamano real del cliente.
    void ActualizarEscala(int anchoVentanaReal, int altoVentanaReal) {
        anchoReal = anchoVentanaReal;
        altoReal = altoVentanaReal;
        escalaX = (float)anchoReal / (float)PANTALLA_ANCHO;
        escalaY = (float)altoReal / (float)PANTALLA_ALTO;
    }

    // Logica (timer)
    void Actualizar() {
        frameAnimacion++;
        if (subiendo) {
            alphaParticulas += 0.015f;
            if (alphaParticulas >= 1.0f) subiendo = false;
        }
        else {
            alphaParticulas -= 0.015f;
            if (alphaParticulas <= 0.3f) subiendo = true;
        }
        for (int i = 0; i < CANTIDAD_PARTICULAS; i++) {
            Particula^ p = particulas[i];
            p->y -= p->vel;
            if (p->y < -5) p->y = (float)PANTALLA_ALTO + 5;
        }

        if (pantallaActual == Pantalla::MENU) {
            opcionSeleccionada = -1;
            for (int i = 0; i < 4; i++) {
                if (EscalarRect(rectOpcionesDiseno[i]).Contains(mouseX, mouseY)) {
                    opcionSeleccionada = i;
                    break;
                }
            }
        }
    }

    // Dibujado
    void Dibujar(Graphics^ g) {
        g->SmoothingMode = SmoothingMode::None;

        switch (pantallaActual) {
        case Pantalla::MENU:
            // Imagen fija (menu.jpeg) + botones dibujados por codigo.
            DibujarMenu(g);
            return;
        case Pantalla::CONFIGURACION:
            // Imagen fija (configuracion.jpeg, ya trae el titulo) + barras/botones.
            DibujarFondoImagen(g, imagenFondoConfiguracion);
            DibujarConfiguracion(g);
            return;
        case Pantalla::CREDITOS:
            // Imagen fija (creditos.jpeg, ya trae el titulo) + lineas de credito/boton.
            DibujarFondoImagen(g, imagenFondoCreditos);
            DibujarCreditos(g);
            return;
        case Pantalla::CONTROLES:
            // Sin imagen propia todavia: sigue con el fondo/panel procedural.
            DibujarFondo(g);
            DibujarParticulas(g);
            DibujarBordeAndino(g);
            DibujarControles(g);
            return;
        }
    }

    // Dibuja una imagen de fondo fija estirada a todo el cliente (mismo
    // patron no-uniforme escalaX/escalaY que usa el resto de la app). Si
    // la imagen no se pudo cargar, cae a un fondo solido de emergencia.
    void DibujarFondoImagen(Graphics^ g, Bitmap^ imagen) {
        if (imagen != nullptr) {
            g->DrawImage(imagen, 0, 0, anchoReal, altoReal);
        }
        else {
            SolidBrush^ br = gcnew SolidBrush(Color::FromArgb(255, 10, 6, 20));
            g->FillRectangle(br, 0, 0, anchoReal, altoReal);
            delete br;
        }
    }

    void ProcesarMouseMove(MouseEventArgs^ e) {
        mouseX = e->X;
        mouseY = e->Y;

        // Si se esta arrastrando el thumb de la scrollbar, se mueve la
        // lista de controles siguiendo el mouse en el eje Y.
        if (arrastrandoScrollbar) {
            ArrastrarScrollbarHacia(mouseY);
        }
    }

    // Se llama al presionar el boton izquierdo del mouse. Si el click cae
    // exactamente sobre el thumb de la scrollbar, empieza el arrastre.
    void ProcesarMouseDown(MouseEventArgs^ e) {
        if (pantallaActual != Pantalla::CONTROLES) return;
        if (e->Button != System::Windows::Forms::MouseButtons::Left) return;

        if (rectScrollbarThumb.Contains(e->X, e->Y)) {
            arrastrandoScrollbar = true;
        }
    }

    // Se llama al soltar el boton del mouse: termina cualquier arrastre.
    void ProcesarMouseUp(MouseEventArgs^ e) {
        arrastrandoScrollbar = false;
    }

    // Calcula cuantos pixeles de DISENO se desbordan de la lista de
    // controles respecto al area visible (justo antes del boton volver).
    // Devuelve 0 si todos los controles entran sin necesidad de scroll.
    int CalcularDesbordamientoControles() {
        int startY = 170, esp = 46;
        int finListaReal = startY + nombresControles->Length * esp;
        int limiteVisible = 640; // un poco antes del boton "< VOLVER" (y=655)
        int desbordamiento = finListaReal - limiteVisible;
        if (desbordamiento < 0) desbordamiento = 0;
        return desbordamiento;
    }

    // Mueve scrollControles para que el thumb de la scrollbar quede
    // centrado en mouseYReal (coordenadas REALES de pantalla, no de
    // diseno). Se usa mientras se arrastra el thumb con el mouse.
    void ArrastrarScrollbarHacia(int mouseYReal) {
        int desbordamiento = CalcularDesbordamientoControles();
        if (desbordamiento <= 0) return;

        // Area vertical REAL donde puede moverse el thumb (mismo rango
        // que se usa al dibujar la pista de la scrollbar).
        Rectangle pistaDiseno = Rectangle(895, 165, 12, 475);
        Rectangle pistaReal = EscalarRect(pistaDiseno);

        float proporcionThumb = (float)pistaReal.Height / (pistaReal.Height + desbordamiento * ((escalaX + escalaY) / 2.0f));
        int altoThumbReal = (int)(pistaReal.Height * proporcionThumb);
        if (altoThumbReal < 20) altoThumbReal = 20; // minimo para que siga siendo facil de agarrar

        int rangoMovimiento = pistaReal.Height - altoThumbReal;
        if (rangoMovimiento <= 0) return;

        float posRelativa = (float)(mouseYReal - pistaReal.Y - altoThumbReal / 2) / rangoMovimiento;
        if (posRelativa < 0.0f) posRelativa = 0.0f;
        if (posRelativa > 1.0f) posRelativa = 1.0f;

        scrollControles = -(int)(posRelativa * desbordamiento);
    }

    // Se llama cada vez que se gira la rueda del mouse. Solo afecta algo
    // si estamos en la pantalla de CONTROLES (en las demas pantallas no
    // hace nada). e->Delta es positivo al girar hacia arriba (acerca la
    // lista al inicio) y negativo al girar hacia abajo.
    void ProcesarMouseWheel(MouseEventArgs^ e) {
        if (pantallaActual != Pantalla::CONTROLES) return;

        int pasoScroll = 20; // pixeles de diseno que se mueve por cada "click" de rueda
        if (e->Delta > 0) scrollControles += pasoScroll;
        else               scrollControles -= pasoScroll;

        int desbordamiento = CalcularDesbordamientoControles();

        if (scrollControles > 0) scrollControles = 0;
        if (scrollControles < -desbordamiento) scrollControles = -desbordamiento;
    }

    void ProcesarMouseClick(MouseEventArgs^ e) {
        if (e->Button != System::Windows::Forms::MouseButtons::Left) return;
        int mx = e->X, my = e->Y;

        switch (pantallaActual) {

        case Pantalla::MENU:
            for (int i = 0; i < 4; i++) {
                if (EscalarRect(rectOpcionesDiseno[i]).Contains(mx, my)) {
                    switch (i) {
                    case 0: quiereJugar = true;                       break;
                    case 1: pantallaActual = Pantalla::CONFIGURACION; break;
                    case 2: pantallaActual = Pantalla::CREDITOS;      break;
                    case 3: Application::Exit();                      break;
                    }
                    break;
                }
            }
            break;

        case Pantalla::CONFIGURACION: {
            Rectangle rBarraM = EscalarRect(rectBarraMusicaDiseno);
            Rectangle rBarraE = EscalarRect(rectBarraEfectosDiseno);
            Rectangle rBtnC = EscalarRect(rectBotonControlesDiseno);
            Rectangle rBtnV = EscalarRect(rectBotonVolverDiseno);

            if (rBarraM.Contains(mx, my)) {
                float pct = (float)(mx - rBarraM.X) / rBarraM.Width;
                volumenMusica = Math::Max(0, Math::Min(100, (int)(pct * 100)));
            }
            if (rBarraE.Contains(mx, my)) {
                float pct = (float)(mx - rBarraE.X) / rBarraE.Width;
                volumenEfectos = Math::Max(0, Math::Min(100, (int)(pct * 100)));
            }
            if (rBtnC.Contains(mx, my)) pantallaActual = Pantalla::CONTROLES;
            if (rBtnV.Contains(mx, my)) pantallaActual = Pantalla::MENU;
            break;
        }

        case Pantalla::CONTROLES: {
            int startY = 170, esp = 46;
            for (int i = 0; i < nombresControles->Length; i++) {
                int cyConScroll = startY + i * esp + scrollControles;
                Rectangle filaDiseno = Rectangle(360, cyConScroll - 2, 520, 28);
                if (EscalarRect(filaDiseno).Contains(mx, my)) {
                    controlEditando = i;
                    break;
                }
            }
            Rectangle btnVolverDiseno = Rectangle(490, 655, 300, 36);
            if (EscalarRect(btnVolverDiseno).Contains(mx, my)) {
                controlEditando = -1;
                pantallaActual = Pantalla::CONFIGURACION;
            }
            break;
        }

        case Pantalla::CREDITOS: {
            Rectangle btnVolverDiseno = Rectangle(440, 500, 400, 46);
            if (EscalarRect(btnVolverDiseno).Contains(mx, my))
                pantallaActual = Pantalla::MENU;
            break;
        }
        }
    }

    void ProcesarTeclado(KeyEventArgs^ e) {
        if (pantallaActual == Pantalla::CONTROLES && controlEditando >= 0) {
            if (e->KeyCode != Keys::Escape)
                teclaControles[controlEditando] = e->KeyCode;
            controlEditando = -1;
        }
        if (e->KeyCode == Keys::Escape) {
            if (pantallaActual == Pantalla::CONFIGURACION ||
                pantallaActual == Pantalla::CREDITOS ||
                pantallaActual == Pantalla::CONTROLES) {
                controlEditando = -1;
                pantallaActual = Pantalla::MENU;
            }
        }
    }

    property int VolumenMusica { int get() { return volumenMusica; } }
    property int VolumenEfectos { int get() { return volumenEfectos; } }

private:
    // Convierte un rectangulo en coordenadas de DISENO (1280x720) a coordenadas REALES de pantalla
    Rectangle EscalarRect(Rectangle r) {
        return Rectangle(
            (int)(r.X * escalaX),
            (int)(r.Y * escalaY),
            (int)(r.Width * escalaX),
            (int)(r.Height * escalaY)
        );
    }

    float EscX(float x) { return x * escalaX; }
    float EscY(float y) { return y * escalaY; }

    // Fuente escalada: usamos el promedio de escalaX/escalaY para mantener proporcion
    System::Drawing::Font^ FuenteEscalada(System::Drawing::Font^ base) {
        float factor = (escalaX + escalaY) / 2.0f;
        return gcnew System::Drawing::Font(base->FontFamily, base->Size * factor, base->Style);
    }

    // Fondo
    void DibujarFondo(Graphics^ g) {
        LinearGradientBrush^ grad = gcnew LinearGradientBrush(
            Point(0, 0), Point(0, altoReal),
            Color::FromArgb(255, 5, 3, 15),
            Color::FromArgb(255, 25, 10, 45));
        g->FillRectangle(grad, 0, 0, anchoReal, altoReal); delete grad;

        SolidBrush^ tierra = gcnew SolidBrush(Color::FromArgb(255, 15, 8, 25));
        g->FillRectangle(tierra, 0, (int)EscY(640), anchoReal, (int)EscY(80)); delete tierra;

        array<Point>^ montDiseno = {
            Point(0,640),   Point(80,580),  Point(160,620),
            Point(260,520), Point(360,580), Point(460,500),
            Point(560,560), Point(660,490), Point(760,545),
            Point(860,500), Point(960,560), Point(1060,510),
            Point(1160,570),Point(1280,540),Point(1280,640)
        };
        array<Point>^ montEsc = gcnew array<Point>(montDiseno->Length);
        for (int i = 0; i < montDiseno->Length; i++)
            montEsc[i] = Point((int)EscX((float)montDiseno[i].X), (int)EscY((float)montDiseno[i].Y));

        SolidBrush^ mb = gcnew SolidBrush(Color::FromArgb(255, 20, 12, 35));
        g->FillPolygon(mb, montEsc); delete mb;
    }

    // Particulas
    void DibujarParticulas(Graphics^ g) {
        for (int i = 0; i < CANTIDAD_PARTICULAS; i++) {
            Particula^ p = particulas[i];
            int a = (int)(p->alpha * 180);
            SolidBrush^ br = gcnew SolidBrush(Color::FromArgb(a, 212, 160, 23));
            float tamEsc = p->tam * ((escalaX + escalaY) / 2.0f);
            g->FillRectangle(br, EscX(p->x), EscY(p->y), tamEsc, tamEsc);
            delete br;
        }
    }

    // Borde andino
    void DibujarBordeAndino(Graphics^ g) {
        Pen^ pd = gcnew Pen(colorDorado, 2 * ((escalaX + escalaY) / 2.0f));
        Pen^ pt = gcnew Pen(colorTerracota, 1 * ((escalaX + escalaY) / 2.0f));
        g->DrawRectangle(pd, (int)EscX(8), (int)EscY(8), (int)EscX(1264), (int)EscY(704));
        g->DrawRectangle(pt, (int)EscX(16), (int)EscY(16), (int)EscX(1248), (int)EscY(688));
        DibujarEsquinaInca(g, 20, 20, false, false);
        DibujarEsquinaInca(g, 1260, 20, true, false);
        DibujarEsquinaInca(g, 20, 700, false, true);
        DibujarEsquinaInca(g, 1260, 700, true, true);
        delete pd; delete pt;
    }

    void DibujarEsquinaInca(Graphics^ g, int x, int y, bool fx, bool fy) {
        SolidBrush^ br = gcnew SolidBrush(colorDorado);
        int sx = fx ? -1 : 1, sy = fy ? -1 : 1;
        array<array<int>^>^ p = {
            gcnew array<int>{1,1,1,1,0,0},
            gcnew array<int>{1,0,0,0,0,0},
            gcnew array<int>{1,0,1,1,0,0},
            gcnew array<int>{1,0,1,0,0,0},
            gcnew array<int>{0,0,0,0,0,0},
            gcnew array<int>{0,0,0,0,0,0}
        };
        float tam = 4 * ((escalaX + escalaY) / 2.0f);
        for (int r = 0; r < 6; r++) for (int c = 0; c < 6; c++)
            if (p[r][c] == 1) g->FillRectangle(br,
                EscX((float)(x + c * 4 * sx - (fx ? 20 : 0))),
                EscY((float)(y + r * 4 * sy - (fy ? 20 : 0))),
                tam, tam);
        delete br;
    }

    // Menu principal: fondo = imagen fija (menu.jpeg), botones = dibujados
    // por codigo encima, con el look "tablilla de piedra + marco dorado"
    // del mockup (madera oscura, borde dorado, gemas en las esquinas).
    void DibujarMenu(Graphics^ g) {
        DibujarFondoImagen(g, imagenFondoMenu);

        System::Drawing::Font^ fMenu = FuenteEscalada(fuenteMenu);
        for (int i = 0; i < opcionesMenu->Length; i++) {
            bool hover = (i == opcionSeleccionada);
            DibujarBotonMenu(g, opcionesMenu[i], rectOpcionesDiseno[i], hover, fMenu);
        }
        delete fMenu;
    }

    // Dibuja un boton estilo "tablilla inca": panel de madera oscura,
    // marco dorado doble, gema en cada esquina y texto dorado centrado.
    // En hover: el panel se aclara, el marco brilla mas fuerte y aparece
    // un resplandor sutil alrededor (glow), sin mover ni redimensionar
    // el rectangulo (para que el hitbox de clic siga siendo exacto).
    void DibujarBotonMenu(Graphics^ g, String^ texto, Rectangle disenoRect, bool hover, System::Drawing::Font^ fMenu) {
        Rectangle r = EscalarRect(disenoRect);
        float escalaProm = (escalaX + escalaY) / 2.0f;

        // Glow exterior sutil en hover (varios rectangulos crecientes y cada vez mas transparentes)
        if (hover) {
            for (int capa = 3; capa >= 1; capa--) {
                int pad = (int)(capa * 4 * escalaProm);
                Rectangle rGlow = Rectangle(r.X - pad, r.Y - pad, r.Width + pad * 2, r.Height + pad * 2);
                SolidBrush^ glow = gcnew SolidBrush(Color::FromArgb(18, 255, 200, 90));
                g->FillRectangle(glow, rGlow);
                delete glow;
            }
        }

        // Panel de fondo (madera oscura), un poco mas claro y calido en hover
        SolidBrush^ pan = gcnew SolidBrush(hover
            ? Color::FromArgb(215, 60, 42, 22)
            : Color::FromArgb(200, 38, 27, 15));
        g->FillRectangle(pan, r); delete pan;

        // Marco doble: uno grueso oscuro-dorado por fuera, uno fino dorado brillante por dentro
        Pen^ marcoExterior = gcnew Pen(hover ? colorSeleccion : colorTerracota, 2.5f * escalaProm);
        g->DrawRectangle(marcoExterior, r); delete marcoExterior;

        Rectangle rInterior = Rectangle(r.X + (int)(3 * escalaProm), r.Y + (int)(3 * escalaProm),
            r.Width - (int)(6 * escalaProm), r.Height - (int)(6 * escalaProm));
        Pen^ marcoInterior = gcnew Pen(colorDorado, 1.2f * escalaProm);
        g->DrawRectangle(marcoInterior, rInterior); delete marcoInterior;

        // Gemas rojas en las 4 esquinas (como en el mockup)
        float tamGema = 6 * escalaProm;
        SolidBrush^ gema = gcnew SolidBrush(hover ? Color::FromArgb(255, 230, 60, 50) : Color::FromArgb(255, 160, 40, 35));
        g->FillEllipse(gema, r.X - tamGema / 2, r.Y - tamGema / 2, tamGema, tamGema);
        g->FillEllipse(gema, r.X + r.Width - tamGema / 2, r.Y - tamGema / 2, tamGema, tamGema);
        g->FillEllipse(gema, r.X - tamGema / 2, r.Y + r.Height - tamGema / 2, tamGema, tamGema);
        g->FillEllipse(gema, r.X + r.Width - tamGema / 2, r.Y + r.Height - tamGema / 2, tamGema, tamGema);
        delete gema;

        // Texto: dorado brillante en hover, dorado apagado en reposo, con sombra sutil
        SizeF tsz = g->MeasureString(texto, fMenu);
        float tx = r.X + (r.Width - tsz.Width) / 2.0f;
        float ty = r.Y + (r.Height - tsz.Height) / 2.0f;

        SolidBrush^ sombra = gcnew SolidBrush(Color::FromArgb(140, 0, 0, 0));
        g->DrawString(texto, fMenu, sombra, tx + 1.5f * escalaProm, ty + 1.5f * escalaProm);
        delete sombra;

        SolidBrush^ brTexto = gcnew SolidBrush(hover ? Color::FromArgb(255, 255, 224, 130) : colorDorado);
        g->DrawString(texto, fMenu, brTexto, tx, ty);
        delete brTexto;
    }

    // Configuracion (el titulo "CONFIGURACION" y el marco ya vienen dibujados
    // dentro de configuracion.jpeg; aqui solo van los controles interactivos)
    void DibujarConfiguracion(Graphics^ g) {
        System::Drawing::Font^ fSub = FuenteEscalada(fuenteSubtitulo);

        DibujarEtiqueta(g, "VOLUMEN MUSICA", 222, fSub);
        DibujarBarra(g, volumenMusica, rectBarraMusicaDiseno);


        bool hoverCtrl = EscalarRect(rectBotonControlesDiseno).Contains(mouseX, mouseY);
        bool hoverVolver = EscalarRect(rectBotonVolverDiseno).Contains(mouseX, mouseY);
        DibujarBotonMenu(g, "CAMBIAR CONTROLES", rectBotonControlesDiseno, hoverCtrl, fSub);
        DibujarBotonMenu(g, "< VOLVER AL MENU", rectBotonVolverDiseno, hoverVolver, fSub);

        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall);
        SolidBrush^ inst = gcnew SolidBrush(Color::FromArgb(120, 230, 200, 140));
        String^ txt = "CLICK EN LA BARRA PARA AJUSTAR VOLUMEN  |  ESC - VOLVER";
        SizeF sz = g->MeasureString(txt, fSmall);
        g->DrawString(txt, fSmall, inst, (anchoReal - sz.Width) / 2.0f, EscY(600.0f));
        delete inst; delete fSmall; delete fSub;
    }

    // Barra de volumen: pista hundida oscura + relleno degradado terracota->dorado
    // + marco dorado, mismo lenguaje visual que los botones de piedra.
    void DibujarBarra(Graphics^ g, int valor, Rectangle disenoRect) {
        Rectangle r = EscalarRect(disenoRect);
        SolidBrush^ fb = gcnew SolidBrush(Color::FromArgb(200, 20, 12, 10));
        g->FillRectangle(fb, r); delete fb;

        int ancho = (int)(valor / 100.0f * r.Width);
        LinearGradientBrush^ rel = gcnew LinearGradientBrush(
            Point(r.X, r.Y), Point(r.X + r.Width, r.Y), colorTerracota, colorDorado);
        g->FillRectangle(rel, r.X, r.Y, ancho, r.Height); delete rel;

        Pen^ bd = gcnew Pen(colorDorado, 1.4f * ((escalaX + escalaY) / 2.0f));
        g->DrawRectangle(bd, r); delete bd;

        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall);
        SolidBrush^ pct = gcnew SolidBrush(Color::FromArgb(255, 240, 225, 190));
        g->DrawString(valor + "%", fSmall, pct, (float)(r.X + r.Width + 10), (float)(r.Y));
        delete pct; delete fSmall;
    }

    void DibujarEtiqueta(Graphics^ g, String^ texto, int yDiseno, System::Drawing::Font^ fSub) {
        SolidBrush^ sombra = gcnew SolidBrush(Color::FromArgb(140, 0, 0, 0));
        g->DrawString(texto, fSub, sombra, EscX(441.0f), EscY((float)yDiseno) + 1);
        delete sombra;
        SolidBrush^ br = gcnew SolidBrush(Color::FromArgb(230, 226, 190, 120));
        g->DrawString(texto, fSub, br, EscX(440.0f), EscY((float)yDiseno));
        delete br;
    }

    void DibujarBoton(Graphics^ g, String^ texto, Rectangle disenoRect, bool hover) {
        Rectangle r = EscalarRect(disenoRect);
        SolidBrush^ pan = gcnew SolidBrush(hover
            ? Color::FromArgb(80, 212, 160, 23)
            : Color::FromArgb(30, 212, 160, 23));
        g->FillRectangle(pan, r); delete pan;
        Pen^ bd = gcnew Pen(hover ? colorDorado : colorTerracota, 1);
        g->DrawRectangle(bd, r); delete bd;
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall);
        SolidBrush^ br = gcnew SolidBrush(hover ? colorSeleccion : colorBlanco);
        g->DrawString(texto, fSmall, br, (float)(r.X + 10), (float)(r.Y + r.Height / 4));
        delete br;
    }

    // Controles
    void DibujarControles(Graphics^ g) {
        DibujarPanelCentral(g, "CONTROLES");
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall);
        int startY = 170, esp = 46;

        // --- Area visible de la lista, en coordenadas REALES (ya escaladas) ---
        // Las filas que caigan fuera de esta region no se dibujan (recorte/clip),
        // para que el scroll no se vea "saliendo" del panel o tapando el boton volver.
        Rectangle areaListaDiseno = Rectangle(355, 165, 530, 480); // hasta justo antes del boton volver (y=655)
        Rectangle areaListaReal = EscalarRect(areaListaDiseno);

        System::Drawing::Region^ regionOriginal = g->Clip;
        g->SetClip(areaListaReal);

        for (int i = 0; i < nombresControles->Length; i++) {
            int cyDiseno = startY + i * esp + scrollControles;

            // No dibujar filas que claramente caen fuera del area visible
            // (optimiza un poco, aunque el clip ya las oculta visualmente).
            if (cyDiseno < startY - esp || cyDiseno > startY + 460) continue;

            bool edit = (i == controlEditando);
            Rectangle filaDiseno = Rectangle(360, cyDiseno - 2, 520, 28);
            bool hover = EscalarRect(filaDiseno).Contains(mouseX, mouseY);

            SolidBrush^ brN = gcnew SolidBrush(
                hover ? colorSeleccion : Color::FromArgb(200, 220, 190, 130));
            g->DrawString(nombresControles[i], fSmall, brN, EscX(360.0f), EscY((float)cyDiseno));
            delete brN;

            String^ teclaStr = edit ? "[ PRESIONA TECLA ]" : teclaControles[i].ToString();
            Rectangle rTecla = EscalarRect(Rectangle(680, cyDiseno - 2, 200, 28));
            SolidBrush^ pan = gcnew SolidBrush(edit
                ? Color::FromArgb(80, 212, 160, 23)
                : Color::FromArgb(40, 40, 30, 55));
            g->FillRectangle(pan, rTecla); delete pan;
            Pen^ bd = gcnew Pen(edit ? colorDorado : colorTerracota, 1);
            g->DrawRectangle(bd, rTecla); delete bd;
            SolidBrush^ brT = gcnew SolidBrush(edit ? colorSeleccion : colorBlanco);
            g->DrawString(teclaStr, fSmall, brT, (float)(rTecla.X + 5), (float)rTecla.Y);
            delete brT;
        }

        // Restaura el recorte original antes de seguir dibujando el resto de la pantalla.
        g->Clip = regionOriginal;

        // --- SCROLLBAR (pista + thumb arrastrable) ---
        int desbordamiento = CalcularDesbordamientoControles();
        if (desbordamiento > 0) {
            Rectangle pistaDiseno = Rectangle(895, 165, 12, 475);
            Rectangle pistaReal = EscalarRect(pistaDiseno);

            // Pista de fondo (el "riel" completo por donde se mueve el thumb)
            SolidBrush^ brPista = gcnew SolidBrush(Color::FromArgb(90, 0, 0, 0));
            g->FillRectangle(brPista, pistaReal);
            delete brPista;
            Pen^ penPista = gcnew Pen(Color::FromArgb(80, 212, 160, 23), 1);
            g->DrawRectangle(penPista, pistaReal);
            delete penPista;

            // Thumb: su alto es proporcional a cuanto contenido es visible
            // respecto al total (mientras mas se desborda, mas chico el thumb).
            float escalaProm = (escalaX + escalaY) / 2.0f;
            float proporcionThumb = (float)pistaReal.Height / (pistaReal.Height + desbordamiento * escalaProm);
            int altoThumbReal = (int)(pistaReal.Height * proporcionThumb);
            if (altoThumbReal < 20) altoThumbReal = 20;

            int rangoMovimiento = pistaReal.Height - altoThumbReal;
            float progresoScroll = (float)(-scrollControles) / (float)desbordamiento; // 0 = arriba, 1 = abajo
            int yThumb = pistaReal.Y + (int)(rangoMovimiento * progresoScroll);

            rectScrollbarThumb = Rectangle(pistaReal.X, yThumb, pistaReal.Width, altoThumbReal);

            bool hoverThumb = rectScrollbarThumb.Contains(mouseX, mouseY) || arrastrandoScrollbar;
            SolidBrush^ brThumb = gcnew SolidBrush(hoverThumb
                ? colorSeleccion
                : Color::FromArgb(200, 212, 160, 23));
            g->FillRectangle(brThumb, rectScrollbarThumb);
            delete brThumb;
            Pen^ penThumb = gcnew Pen(colorDorado, 1);
            g->DrawRectangle(penThumb, rectScrollbarThumb);
            delete penThumb;
        }
        else {
            rectScrollbarThumb = Rectangle(0, 0, 0, 0); // sin scroll, el thumb no existe en ningun lado
        }

        Rectangle btnVDiseno = Rectangle(490, 655, 300, 36);
        bool hoverV = EscalarRect(btnVDiseno).Contains(mouseX, mouseY);
        DibujarBoton(g, "< VOLVER", btnVDiseno, hoverV);
    }

    // Creditos (el titulo "CREDITOS" y el marco ya vienen en creditos.jpeg)
    void DibujarCreditos(Graphics^ g) {
        System::Drawing::Font^ fSmall = FuenteEscalada(fuenteSmall);
        int y = 220, esp = 44;
        DibujarLineaCredito(g, "DESARROLLO", "THE C++NQUERORS", y, fSmall); y += esp;
        DibujarLineaCredito(g, "PROGRAMACION", "JHEYSON SALCEDO \nMATHIAS LAZO \nMARICEL MODESTO", y, fSmall); y += esp;
        y += 35;
        DibujarLineaCredito(g, "CURSO", "ALGORITMOS", y, fSmall); y += esp;

        Rectangle btnVDiseno = Rectangle(440, 500, 400, 46);
        bool hoverV = EscalarRect(btnVDiseno).Contains(mouseX, mouseY);
        System::Drawing::Font^ fBoton = FuenteEscalada(fuenteSubtitulo);
        DibujarBotonMenu(g, "< VOLVER AL MENU", btnVDiseno, hoverV, fBoton);
        delete fBoton;
        delete fSmall;
    }

    void DibujarLineaCredito(Graphics^ g, String^ rol, String^ nombre, int y, System::Drawing::Font^ fSmall) {
        SolidBrush^ sombra = gcnew SolidBrush(Color::FromArgb(150, 0, 0, 0));
        g->DrawString(rol + ":", fSmall, sombra, EscX(351.0f), EscY((float)y) + 1);
        g->DrawString(nombre, fSmall, sombra, EscX(601.0f), EscY((float)y) + 1);
        delete sombra;

        SolidBrush^ brR = gcnew SolidBrush(Color::FromArgb(230, 210, 165, 90));
        SolidBrush^ brN = gcnew SolidBrush(Color::FromArgb(255, 240, 225, 190));
        g->DrawString(rol + ":", fSmall, brR, EscX(350.0f), EscY((float)y));
        g->DrawString(nombre, fSmall, brN, EscX(600.0f), EscY((float)y));
        delete brR; delete brN;
    }

    void DibujarPanelCentral(Graphics^ g, String^ titulo) {
        Rectangle rPanel = EscalarRect(Rectangle(30, 80, 1220, 560));
        SolidBrush^ pan = gcnew SolidBrush(Color::FromArgb(180, 10, 6, 25));
        g->FillRectangle(pan, rPanel); delete pan;
        Pen^ bd = gcnew Pen(colorDorado, 1);
        g->DrawRectangle(bd, rPanel); delete bd;

        System::Drawing::Font^ fSub = FuenteEscalada(fuenteSubtitulo);
        SolidBrush^ brT = gcnew SolidBrush(colorDorado);
        SizeF ts = g->MeasureString(titulo, fSub);
        g->DrawString(titulo, fSub, brT, (anchoReal - ts.Width) / 2.0f, EscY(110.0f));
        delete brT;

        Pen^ lin = gcnew Pen(Color::FromArgb(100, 212, 160, 23), 1);
        g->DrawLine(lin, (int)EscX(350), (int)EscY(155), (int)EscX(930), (int)EscY(155));
        delete lin;
    }
};