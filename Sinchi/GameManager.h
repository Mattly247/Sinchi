#pragma once
#include "Constantes.h"
#include "Recursos.h"
#include "Jugador.h"
#include "Hermana.h"
#include "Chasqui.h"
#include "Camara.h"
#include "MapaNivel1.h"
#include "HUD.h"
#include "Camayoc.h"
#include "Tienda.h"
#include "Moneda.h"
#include "Proyectil.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

public ref class CGameManager {
private:
    CJugador^ jugador;
    CHermana^ hermana;
    MapaNivel1^ mapa;
    CCamara^ camara;
    CHud^ hud;
    CCamayoc^ camayoc;
    CTienda^ tienda;

    // Arreglo fijo de 3 Chasquis (uno por carril). No se necesita
    // una lista que crezca: siempre son exactamente 3.
    static const int CANTIDAD_CHASQUIS = 3;
    array<CChasqui^>^ chasquis;

    // PARA ACTIVAR/DESACTIVAR LOS CHASQUIS: cambia esta linea a true
    // cuando quieras que vuelvan a aparecer, perseguir y hacer dano.
    // Mientras este en false, no se actualizan ni se dibujan (como si
    // no existieran en el Nivel 1).
    static const bool CHASQUIS_ACTIVOS = true;

    // Arreglo fijo de 20 monedas recolectables distribuidas por el mapa.
    // Cada una vale VALOR_MONEDA (25) al recolectarla, dando un total de
    // 500 monedas si se recogen todas (mas que suficiente para comprar
    // todo en la tienda del Camayoc, que cuesta 185 en total).
    static const int CANTIDAD_MONEDAS_MAPA = 20;
    array<CMoneda^>^ monedasMapa;

    // Arreglo fijo de proyectiles (piedras de la huaraca). No hace falta
    // una lista que crezca: solo puede haber unos pocos volando a la vez.
    static const int MAX_PROYECTILES = 5;
    array<CProyectil^>^ proyectiles;
    Image^ spritePiedraKusi; // piedra_kusi.png, imagen estatica (1 frame), proporcional a 64x64

    // Notificacion "PRESIONA L PARA USAR LA HUARACA": aparece al comprarla
    // en la tienda y desaparece sola despues de NOTIF_HUARACA_FRAMES.
    bool mostrarNotifHuaraca;
    int timerNotifHuaraca;
    static const int NOTIF_HUARACA_FRAMES = 240; // 4 segundos a 60 FPS

    array<bool>^ teclas;
    int camaraOffsetX;
    int monedas;
    int hojasCoca;       // Cantidad de hojas de coca disponibles para usar
    int infusionesMuna;  // Cantidad de Infusiones de Muna disponibles para usar (tecla V, +30 vida)
    int danoBase;        // Dano base de la huaraca, antes de mejoras
    int danoComprado;    // Dano extra comprado en la tienda del Camayoc
    bool jugadorVivo;
    bool nivelTerminado;

    // Notificacion de objetivo al empezar el nivel.
    int timerNotificacionObjetivo;
    static const int FRAMES_NOTIFICACION_OBJETIVO = 240; // ~4 segundos a 60 FPS
    bool enPausa;
    bool enZonaSegura;     // true cuando Kusi llega al puesto del Camayoc (los Chasquis se desactivan)
    bool cercaDelCamayoc;  // true cuando Kusi esta dentro del area de interaccion (puede presionar E)
    bool tiendaAbierta;    // true mientras el menu de la tienda esta abierto

    // Radio del area de interaccion alrededor del Camayoc, en pixeles del mundo.
    // PARA TANTEAR: sube o baja este numero para agrandar o achicar el area
    // donde aparece el aviso de "Presiona E para hablar".
    static const int RADIO_INTERACCION_CAMAYOC = 30;

    System::Drawing::Font^ fuenteHUD;

public:
    CGameManager() {
        teclas = gcnew array<bool>(256);
        for (int i = 0; i < 256; i++) teclas[i] = false;

        mapa = gcnew MapaNivel1();
        jugador = gcnew CJugador(300, 420);
        hermana = gcnew CHermana(250, 440);
        camara = gcnew CCamara();
        hud = gcnew CHud();
        tienda = gcnew CTienda();
        chasquis = gcnew array<CChasqui^>(CANTIDAD_CHASQUIS);
        monedasMapa = gcnew array<CMoneda^>(CANTIDAD_MONEDAS_MAPA);
        proyectiles = gcnew array<CProyectil^>(MAX_PROYECTILES); // todos empiezan null (sin disparar)

        // Posicion del Camayoc dentro de la zona del frameExtra.
        // PARA TANTEAR: cambia estos dos numeros (x, y) hasta que quede
        // bien ubicado encima del puesto que se ve en frameExtra.png.
        // x debe ser mayor o igual a mapa->getInicioFrameExtra().
        int camayocX = mapa->getInicioFrameExtra() + 800;
        int camayocY = 420;
        camayoc = gcnew CCamayoc(camayocX, camayocY);
        try {
            camayoc->SpriteQuieto = CRecursos::Imagen("Imagenes\\Sprites\\cuy.png");
        }
        catch (...) {}

        CargarSprites();
        CrearChasquis();
        CrearMonedas();

        camaraOffsetX = 0;
        monedas = 0;
        // Valores de ejemplo mientras no existe la tienda del Camayoc todavia.
        // Cuando programen la tienda, estos numeros se actualizaran desde ahi
        // (sumando monedas/hojasCoca recolectadas, y danoComprado al comprar mejoras).
        hojasCoca = 3;
        infusionesMuna = 1; // arranca con 1 de ejemplo, se compran mas en la tienda
        danoBase = 10;
        danoComprado = 0;
        jugadorVivo = true;
        nivelTerminado = false;
        timerNotificacionObjetivo = FRAMES_NOTIFICACION_OBJETIVO;
        enPausa = false;
        enZonaSegura = false;
        cercaDelCamayoc = false;
        tiendaAbierta = false;
        mostrarNotifHuaraca = false;
        timerNotifHuaraca = 0;

        fuenteHUD = gcnew System::Drawing::Font("Arial", 14, FontStyle::Bold);
    }

    void CargarSprites() {
        try {
            jugador->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\walk_kusi.png");
            jugador->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\run_kusi.png");
            jugador->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\jump_kusi.png");
            jugador->SpriteDisparar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\shoot.png");
            jugador->SpriteGolpe = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\golpe_kusi.png");

            hermana->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\hermana\\walk_hermana.png");
            hermana->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\hermana\\run_hermana.png");
            hermana->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\hermana\\jump_hermana.png");
        }
        catch (...) {
            // Si algun archivo no se encuentra, el juego sigue corriendo sin ese sprite
            // (CJugador/CHermana ya validan sprite == nullptr antes de dibujar).
        }

        try { spritePiedraKusi = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\piedra_kusi.png"); }
        catch (...) { spritePiedraKusi = nullptr; }
    }

    void CrearChasquis() {
        // 3 Chasquis que ahora persiguen libremente en X y Y (no estan
        // fijos a un carril). Para que nunca se junten en el mismo punto,
        // cada uno tiene un offsetY propio: persiguen (Kusi.Y + offsetY)
        // en vez de Kusi.Y directo.
        //
        // PARA TANTEAR: cambia los numeros de posicionesY (posicion
        // INICIAL de cada Chasqui) y/o offsetsY (separacion que mantienen
        // respecto a Kusi mientras persiguen).
        array<int>^ posicionesX = { 10, 10, 10 };
        array<int>^ posicionesY = { 200, 420, 650 }; // posicion inicial de cada uno
        array<int>^ offsetsY = { -120, 0, 120 };  // arriba / igual / abajo de Kusi

        for (int i = 0; i < CANTIDAD_CHASQUIS; i++) {
            chasquis[i] = gcnew CChasqui(posicionesX[i], posicionesY[i], offsetsY[i]);
            try {
                chasquis[i]->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\chasqui\\run_chasqui.png");
                chasquis[i]->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\chasqui\\jump_chasqui.png");
            }
            catch (...) {}
        }
    }

    // Distribuye las 20 monedas a lo largo de todo el recorrido jugable
    // del Nivel 1 (desde x=600 hasta justo antes de la zona segura del
    // Camayoc), alternando entre 5 alturas distintas para que el jugador
    // tenga que moverse verticalmente para recolectarlas todas.
    //
    // PARA TANTEAR: cambia primeraMonedaX o el arreglo alturasCiclo si
    // quieres reacomodar donde aparecen.
    void CrearMonedas() {
        int primeraMonedaX = 600;
        int finZonaJugable = mapa->getInicioFrameExtra();
        float espacio = (float)(finZonaJugable - primeraMonedaX) / CANTIDAD_MONEDAS_MAPA;

        array<int>^ alturasCiclo = { 250, 450, 600, 350, 700 };

        Image^ spriteMoneda = nullptr;
        try { spriteMoneda = CRecursos::Imagen("Imagenes\\Sprites\\moneda.png"); }
        catch (...) {}

        for (int i = 0; i < CANTIDAD_MONEDAS_MAPA; i++) {
            int x = primeraMonedaX + (int)(i * espacio);
            int y = alturasCiclo[i % alturasCiclo->Length];

            monedasMapa[i] = gcnew CMoneda(x, y);
            monedasMapa[i]->Sprite = spriteMoneda;
        }
    }

    // Convierte jugador->IndexFila (convencion de fila del sprite: 0=Arriba,
    // 1=Izquierda, 2=Abajo, 3=Derecha) a la Direccion hacia donde debe
    // volar la piedra. Busca el primer slot libre en "proyectiles" y crea
    // ahi un nuevo CProyectil saliendo desde la posicion actual de Kusi.
    void DispararHuaraca() {
        Direccion direccionDisparo;
        switch (jugador->IndexFila) {
        case 0: direccionDisparo = Direccion::Arriba;    break;
        case 1: direccionDisparo = Direccion::Izquierda; break;
        case 3: direccionDisparo = Direccion::Derecha;   break;
        case 2:
        default: direccionDisparo = Direccion::Abajo;    break;
        }

        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i] == nullptr || !proyectiles[i]->Activo) {
                proyectiles[i] = gcnew CProyectil(jugador->MundoX, jugador->MundoY, direccionDisparo);
                // piedra_kusi.png: imagen estatica (1 columna, 1 fila).
                // Tamano proporcional: Kusi mide 64x64 logico (128x128 en
                // pantalla); 16x16 logico (32x32 en pantalla) es una piedra
                // pequena y realista en comparacion, no del mismo porte
                // que el personaje. PARA TANTEAR: ajusta estos 2 numeros.
                proyectiles[i]->ConfigurarSprite(spritePiedraKusi, 0, 1, 1);
                proyectiles[i]->ConfigurarTamano(16, 16);
                return; // solo un slot libre por disparo
            }
        }
        // Si los MAX_PROYECTILES ya estan ocupados, este disparo simplemente
        // se ignora hasta que alguno de los anteriores se desactive.
    }

    void registrarTeclaAbajo(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = true;

        if (keyCode == (int)Keys::Escape) {
            if (tiendaAbierta) {
                tiendaAbierta = false; // Escape cierra la tienda primero, no abre la pausa encima
            }
            else {
                enPausa = !enPausa;
            }
        }

        if (jugadorVivo && !enPausa && !tiendaAbierta) {
            if (keyCode == (int)Keys::C && hojasCoca > 0) {
                jugador->comerCoca();
                hojasCoca--;
            }
            if (keyCode == (int)Keys::V && infusionesMuna > 0) {
                int vidaNueva = jugador->Vida + 30;
                if (vidaNueva > VIDA_MAX) vidaNueva = VIDA_MAX;
                jugador->Vida = vidaNueva;
                infusionesMuna--;
            }
            if (keyCode == (int)Keys::L && jugador->TieneHuaraca) {
                jugador->IniciarDisparo();
            }
            if (keyCode == (int)Keys::K && jugador->TieneGolpe) {
                jugador->IniciarGolpe();
            }
            if (keyCode == (int)Keys::E) {
                if (cercaDelCamayoc) {
                    tiendaAbierta = true;
                }
                else {
                    jugador->interactuar();
                }
            }
        }
    }

    void registrarTeclaArriba(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = false;
    }

    void actualizarCiclo(int anchoVentana, int altoVentana) {
        if (enPausa || tiendaAbierta || !jugadorVivo || nivelTerminado) return;

        if (timerNotificacionObjetivo > 0) timerNotificacionObjetivo--;

        jugador->mover(teclas, mapa);
        hermana->actualizar(jugador);

        // Avanza la animacion de shoot.png si Kusi esta disparando. Cuando
        // la animacion termina (13 columnas completas), ActualizarDisparo()
        // devuelve true UNA SOLA VEZ, y ahi recien se crea la piedra.
        if (jugador->ActualizarDisparo()) {
            DispararHuaraca();
        }

        // Avanza la animacion de golpe_kusi.png si Kusi esta golpeando.
        // Por ahora no hace nada especial al terminar (no hay enemigos con
        // vida en este nivel todavia), solo se reproduce la animacion.
        jugador->ActualizarGolpe();

        camara->enfocar(jugador->MundoX, anchoVentana);
        camaraOffsetX = camara->getOffsetX();

        // Zona segura: a partir de aqui, los Chasquis dejan de perseguir y de hacer dano.
        enZonaSegura = (jugador->MundoX >= mapa->getInicioFrameExtra());

        // El golpe cuerpo a cuerpo se desbloquea GRATIS apenas Kusi llega
        // a la zona segura (no se compra, a diferencia de la huaraca).
        if (enZonaSegura) {
            jugador->TieneGolpe = true;
        }

        // Area de interaccion con el Camayoc: se agranda su hitbox por
        // RADIO_INTERACCION_CAMAYOC en cada direccion, y se pregunta si
        // el hitbox de Kusi choca con esa zona agrandada.
        cercaDelCamayoc = false;
        if (enZonaSegura) {
            Rectangle areaCamayoc = camayoc->getHitbox();
            areaCamayoc.Inflate(RADIO_INTERACCION_CAMAYOC, RADIO_INTERACCION_CAMAYOC);
            cercaDelCamayoc = areaCamayoc.IntersectsWith(jugador->getHitbox());
        }

        // IA de los Chasquis: cada uno persigue a Kusi en ambos ejes con
        // su propio offsetY, pero solo si todavia NO esta en la zona
        // segura del puesto del Camayoc, y solo si CHASQUIS_ACTIVOS = true.
        if (CHASQUIS_ACTIVOS && !enZonaSegura) {
            for (int i = 0; i < CANTIDAD_CHASQUIS; i++) {
                chasquis[i]->actualizarIA(jugador, mapa);

                // Colision Chasqui <-> Kusi
                if (chasquis[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                    jugador->recibirDano(chasquis[i]->Dano);
                }
            }
        }

        // Recoleccion de monedas: cada moneda activa que choque con Kusi
        // se desactiva y suma VALOR_MONEDA al contador.
        for (int i = 0; i < CANTIDAD_MONEDAS_MAPA; i++) {
            if (monedasMapa[i]->intentarRecolectar(jugador->getHitbox())) {
                monedas += VALOR_MONEDA;
            }
        }

        // Proyectiles de la huaraca: se mueven, y se desactivan al salir
        // del rango visible de la camara (con un margen extra para que no
        // desaparezcan justo en el borde de la pantalla).
        int margenDespawn = 200;
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i] != nullptr && proyectiles[i]->Activo) {
                proyectiles[i]->mover();

                bool fueraDeRangoX = proyectiles[i]->MundoX < camaraOffsetX - margenDespawn ||
                    proyectiles[i]->MundoX > camaraOffsetX + anchoVentana + margenDespawn;
                bool fueraDeRangoY = proyectiles[i]->MundoY < -margenDespawn ||
                    proyectiles[i]->MundoY > altoVentana + margenDespawn;

                if (fueraDeRangoX || fueraDeRangoY) {
                    proyectiles[i]->Activo = false;
                }
            }
        }

        // Cuenta regresiva de la notificacion de la huaraca (si esta activa).
        if (mostrarNotifHuaraca) {
            timerNotifHuaraca--;
            if (timerNotifHuaraca <= 0) mostrarNotifHuaraca = false;
        }

        if (jugador->Vida <= 0) jugadorVivo = false;
        if (jugador->MundoX >= MAPA_ANCHO - 150) nivelTerminado = true;
    }

    void renderizarEscena(Graphics^ g, int anchoVentana, int altoVentana) {
        g->Clear(Color::Black);

        mapa->dibujar(g, camaraOffsetX, anchoVentana, altoVentana);

        // --- MARCADOR DE FIN DE MAPA (flecha que senala "CONTINUAR") ---
        // Se dibuja en coordenadas del MUNDO (como cualquier otro elemento
        // del nivel), asi que solo aparece en pantalla cuando la camara ya
        // esta lo bastante cerca del final del mapa.
        {
            int marcadorMundoX = MAPA_ANCHO - 150; // mismo punto donde nivelTerminado se activa
            int marcadorPantallaX = marcadorMundoX - camaraOffsetX;

            if (marcadorPantallaX > -150 && marcadorPantallaX < anchoVentana + 150) {
                float escalaMarcador = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;

                int centroY = altoVentana / 2;

                // Flecha apuntando a la derecha, dibujada como un poligono
                // (cuerpo rectangular + punta triangular), en vez de un
                // simple rectangulo.
                float tam = 55 * escalaMarcador;
                array<PointF>^ puntas = gcnew array<PointF>{
                    PointF(marcadorPantallaX - tam, centroY - tam * 0.35f),
                        PointF(marcadorPantallaX + tam * 0.2f, centroY - tam * 0.35f),
                        PointF(marcadorPantallaX + tam * 0.2f, centroY - tam * 0.7f),
                        PointF(marcadorPantallaX + tam, centroY),
                        PointF(marcadorPantallaX + tam * 0.2f, centroY + tam * 0.7f),
                        PointF(marcadorPantallaX + tam * 0.2f, centroY + tam * 0.35f),
                        PointF(marcadorPantallaX - tam, centroY + tam * 0.35f)
                };

                // Glow suave detras de la flecha
                for (int capa = 3; capa >= 1; capa--) {
                    SolidBrush^ brGlow = gcnew SolidBrush(Color::FromArgb(20, 255, 210, 90));
                    array<PointF>^ puntasGlow = gcnew array<PointF>(puntas->Length);
                    for (int i = 0; i < puntas->Length; i++) {
                        float dx = puntas[i].X - marcadorPantallaX;
                        float dy = puntas[i].Y - centroY;
                        puntasGlow[i] = PointF(marcadorPantallaX + dx * (1.0f + capa * 0.08f), centroY + dy * (1.0f + capa * 0.08f));
                    }
                    g->FillPolygon(brGlow, puntasGlow);
                    delete brGlow;
                }

                SolidBrush^ brFlecha = gcnew SolidBrush(Color::FromArgb(230, 212, 160, 23));
                g->FillPolygon(brFlecha, puntas);
                delete brFlecha;

                Pen^ penFlecha = gcnew Pen(Color::FromArgb(255, 250, 225, 150), 2.5f * escalaMarcador);
                g->DrawPolygon(penFlecha, puntas);
                delete penFlecha;

                // Texto "CONTINUAR" arriba de la flecha
                System::Drawing::Font^ fContinuar = gcnew System::Drawing::Font("Arial", 15 * escalaMarcador, FontStyle::Bold);
                String^ txtContinuar = "CONTINUAR";
                SizeF tamContinuar = g->MeasureString(txtContinuar, fContinuar);
                float xTexto = marcadorPantallaX - tamContinuar.Width / 2.0f;
                float yTexto = centroY - tam - tamContinuar.Height - 6 * escalaMarcador;

                SolidBrush^ brSombraTxt = gcnew SolidBrush(Color::FromArgb(200, 0, 0, 0));
                g->DrawString(txtContinuar, fContinuar, brSombraTxt, xTexto + 2, yTexto + 2);
                delete brSombraTxt;
                SolidBrush^ brTextoContinuar = gcnew SolidBrush(Color::FromArgb(255, 250, 225, 150));
                g->DrawString(txtContinuar, fContinuar, brTextoContinuar, xTexto, yTexto);
                delete brTextoContinuar;
                delete fContinuar;
            }
        }

        // Monedas recolectables (las ya recogidas no se dibujan, dibujar()
        // internamente revisa "activo" antes de hacer nada).
        for (int i = 0; i < CANTIDAD_MONEDAS_MAPA; i++) {
            monedasMapa[i]->dibujar(g, camaraOffsetX);
        }

        // Los Chasquis no se dibujan dentro de la zona segura (ya no
        // persiguen ni hacen dano ahi), ni cuando CHASQUIS_ACTIVOS = false.
        if (CHASQUIS_ACTIVOS && !enZonaSegura) {
            for (int i = 0; i < CANTIDAD_CHASQUIS; i++) {
                chasquis[i]->dibujar(g, camaraOffsetX);
            }
        }

        // El Camayoc se dibuja exactamente cuando el fondo esta mostrando
        // frameExtra.png (mismo momento, ni un frame antes ni despues).
        if (mapa->seEstaDibujandoFrameExtra(camaraOffsetX)) {
            camayoc->dibujar(g, camaraOffsetX);
        }

        // Hermana se dibuja antes que Kusi para que el siga "delante" visualmente
        hermana->dibujar(g, camaraOffsetX);

        if (jugadorVivo) {
            jugador->dibujar(g, camaraOffsetX);
        }

        // Proyectiles de la huaraca (las piedras ya desactivadas no se dibujan).
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i] != nullptr) {
                proyectiles[i]->dibujar(g, camaraOffsetX);
            }
        }

        // --- HUD: barra de progreso + estadisticas compactas ---
        hud->DibujarBarraProgreso(g, jugador->MundoX, anchoVentana, altoVentana);
        hud->DibujarEstadisticas(g, jugador->Vida, VIDA_MAX, monedas, hojasCoca, infusionesMuna, anchoVentana, altoVentana);

        if (timerNotificacionObjetivo > 0) {
            hud->DibujarNotificacionObjetivo(g, "OBJETIVO: llega al final del mapa para pasar al Nivel 2", anchoVentana, altoVentana);
        }

        float escala = ((float)anchoVentana / PANTALLA_ANCHO + (float)altoVentana / PANTALLA_ALTO) / 2.0f;
        System::Drawing::Font^ fHUD = gcnew System::Drawing::Font(
            fuenteHUD->FontFamily, fuenteHUD->Size * escala, fuenteHUD->Style);

        // --- Aviso de interaccion con el Camayoc ---
        if (cercaDelCamayoc && !tiendaAbierta) {
            hud->DibujarPromptInteraccion(g, "PRESIONA PARA HABLAR", anchoVentana, altoVentana);
        }

        // --- Notificacion "PRESIONA L PARA USAR LA HUARACA" ---
        if (mostrarNotifHuaraca) {
            hud->DibujarNotificacionTecla(g, "L", "USA LA HUARACA", anchoVentana, altoVentana);
        }

        // --- Tienda del Camayoc (se dibuja ENCIMA de todo lo demas) ---
        if (tiendaAbierta) {
            tienda->Dibujar(g, monedas, hojasCoca, danoBase, danoComprado,
                jugador->TieneHuaraca, anchoVentana, altoVentana);
        }

        // --- Menu de pausa (se dibuja ENCIMA de todo lo demas) ---
        if (enPausa) {
            hud->DibujarPausa(g, jugador->Vida, VIDA_MAX, monedas, hojasCoca,
                infusionesMuna, danoBase, danoComprado,
                "Escapa de los Chasquis junto a \nCusi Coyllur y llega al tambo\noculto.",
                anchoVentana, altoVentana);
        }

        // --- Pantalla de derrota (se dibuja ENCIMA de absolutamente todo) ---
        if (!jugadorVivo) {
            hud->DibujarDerrota(g, anchoVentana, altoVentana);
        }
    }

    // Se llama desde MyForm cuando se hace click con el mouse mientras
    // !jugadorVivo (pantalla de derrota activa). Si se hizo click en
    // "Reiniciar Nivel", recrea el GameManager por completo (mismo
    // patron que usa "Salir al menu" desde la pausa).
    bool ProcesarClickDerrota(int clickX, int clickY) {
        if (jugadorVivo) return false;
        return hud->ProcesarClickDerrota(clickX, clickY);
    }

    // Se llama desde MyForm cuando se hace click con el mouse mientras enPausa == true.
    // Devuelve true si el click fue "Salir al menu" (para que MyForm vuelva al MenuPrincipal).
    bool ProcesarClickPausa(int clickX, int clickY) {
        if (!enPausa) return false;

        int resultado = hud->ProcesarClickPausa(clickX, clickY);
        if (resultado == 1) {
            enPausa = false; // Reanudar
        }
        else if (resultado == 2) {
            return true; // Salir al menu (MyForm decide que hacer)
        }
        return false;
    }

    void ActualizarMousePausa(int x, int y) {
        hud->ActualizarMouse(x, y);
        tienda->ActualizarMouse(x, y);
    }

    // Se llama desde MyForm cuando se hace click con el mouse mientras
    // tiendaAbierta == true. La compra (si hubo) se aplica directamente
    // dentro de CTienda::ProcesarClick, que modifica monedas/hojasCoca/
    // infusionesMuna/danoComprado/tieneHuaraca por referencia.
    void ProcesarClickTienda(int clickX, int clickY) {
        if (!tiendaAbierta) return;

        bool tieneHuaracaActual = jugador->TieneHuaraca;

        int resultado = tienda->ProcesarClick(clickX, clickY, monedas, hojasCoca,
            infusionesMuna, danoComprado, tieneHuaracaActual);

        jugador->TieneHuaraca = tieneHuaracaActual;

        if (resultado == -1) {
            tiendaAbierta = false; // Cerrar tienda
        }
        else if (resultado == 0) {
            // Se compro la Huaraca (item indice 0 en la tienda): muestra
            // la notificacion de la tecla L durante unos segundos.
            mostrarNotifHuaraca = true;
            timerNotifHuaraca = NOTIF_HUARACA_FRAMES;
        }
        // resultado >= 1: compra exitosa de otro item, la tienda se queda abierta
        // resultado == -2: no se hizo click en nada util (o no alcanzaban monedas)
    }

    property int CamaraOffsetX { int get() { return camaraOffsetX; } }
    property bool JugadorVivo { bool get() { return jugadorVivo; } }
    property bool NivelTerminado { bool get() { return nivelTerminado; } }
    property bool EnPausa { bool get() { return enPausa; } }
    property bool TiendaAbierta { bool get() { return tiendaAbierta; } }

    // Se usan al pasar del Nivel 1 al Nivel 2 (ver MyForm.h), para que Kusi
    // no pierda lo que ya desbloqueo/compro al entrar al siguiente nivel
    // (donde se crea un CJugador nuevo desde cero).
    property bool TieneHuaracaJugador { bool get() { return jugador->TieneHuaraca; } }
    property bool TieneGolpeJugador { bool get() { return jugador->TieneGolpe; } }
    property int DanoCompradoJugador { int get() { return danoComprado; } }
    property int MonedasJugador { int get() { return monedas; } }
    property int VidaJugador { int get() { return jugador->Vida; } }
    property int HojasCocaJugador { int get() { return hojasCoca; } }
    property int InfusionesMunaJugador { int get() { return infusionesMuna; } }
};