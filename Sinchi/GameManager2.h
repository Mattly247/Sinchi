#pragma once
#include "Constantes.h"
#include "Recursos.h"
#include "Jugador.h"
#include "Camara.h"
#include "MapaNivel2.h"
#include "Arariwa.h"
#include "ArariwaArquero.h"
#include "HUD.h"
#include "Proyectil.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

// ============================================================
//  CGameManager2
//  Mapa (nivel2.png), camara, Kusi, 3 Arariwas cuerpo a cuerpo +
//  2 Arariwas Arqueros (a distancia) por ronda, todos con vida
//  propia que reciben dano de la huaraca y el golpe, HUD/pausa/
//  derrota con los MISMOS elementos que el Nivel 1 (vida, monedas,
//  coca, muna), y un contador de enemigos en vez de la barra de
//  progreso.
// ============================================================
public ref class CGameManager2 {
private:
    CJugador^ jugador;
    MapaNivel2^ mapa;
    CCamara^ camara;
    CHud^ hud;

    // Arreglo fijo de 3 Arariwas cuerpo a cuerpo. No se necesita una
    // lista que crezca.
    static const int CANTIDAD_ARARIWAS = 3;
    array<CArariwa^>^ arariwas;

    // Arariwas Arqueros (a distancia); la cantidad viene de PARAMETERS.txt.
    array<CArariwaArquero^>^ arqueros;

    // Flechas de los arqueros (sprite estatico flecha.png).
    static const int MAX_FLECHAS = 6;
    array<CProyectil^>^ flechas;
    Image^ spriteFlecha;

    // Arreglo fijo de proyectiles (piedras de la huaraca), igual patron
    // que el Nivel 1 (ver GameManager.h).
    static const int MAX_PROYECTILES = 5;
    array<CProyectil^>^ proyectiles;
    Image^ spritePiedraKusi; // piedra_kusi.png, imagen estatica (1 frame), proporcional a 64x64

    // Radio de golpe cuerpo a cuerpo: se agranda el hitbox de Kusi por
    // este numero de pixeles en cada direccion al terminar la animacion
    // de golpe, y cualquier Arariwa que quede dentro de esa zona recibe
    // dano. PARA TANTEAR: sube o baja este numero.
    static const int RADIO_GOLPE = 40;

    array<bool>^ teclas;
    int camaraOffsetX;
    bool enPausa;
    bool jugadorVivo;
    bool nivelTerminado; // true cuando se completan las RONDAS_TOTALES_NIVEL2

    // Notificacion de objetivo al empezar el nivel.
    int timerNotificacionObjetivo;
    static const int FRAMES_NOTIFICACION_OBJETIVO = 240; // ~4 segundos a 60 FPS
    int rondaActual;     // ronda de enemigos actual (1 a RONDAS_TOTALES_NIVEL2)

    // --- Economia heredada del Nivel 1 (mismos elementos que alla) ---
    int monedas;
    int hojasCoca;
    int infusionesMuna;
    int danoBase;
    int danoComprado;

public:
    CGameManager2() {
        teclas = gcnew array<bool>(256);
        for (int i = 0; i < 256; i++) teclas[i] = false;

        mapa = gcnew MapaNivel2();
        jugador = gcnew CJugador(50, 500);
        camara = gcnew CCamara();
        hud = gcnew CHud();
        camaraOffsetX = 0;
        enPausa = false;
        jugadorVivo = true;
        nivelTerminado = false;
        timerNotificacionObjetivo = FRAMES_NOTIFICACION_OBJETIVO;
        rondaActual = 1;
        arariwas = gcnew array<CArariwa^>(CANTIDAD_ARARIWAS);
        arqueros = gcnew array<CArariwaArquero^>(CANTIDAD_ARQUEROS_POR_RONDA);
        flechas = gcnew array<CProyectil^>(MAX_FLECHAS);
        proyectiles = gcnew array<CProyectil^>(MAX_PROYECTILES);

        // Valores por defecto mientras no se hereden del Nivel 1 (ver
        // HeredarDeNivel1). danoBase siempre arranca en 10, igual que
        // en el Nivel 1, ya que la huaraca base nunca cambia.
        monedas = 0;
        hojasCoca = 0;
        infusionesMuna = 0;
        danoBase = 10;
        danoComprado = 0;

        try {
            jugador->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\walk_kusi.png");
            jugador->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\run_kusi.png");
            jugador->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\jump_kusi.png");
            jugador->SpriteDisparar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\shoot.png");
            jugador->SpriteGolpe = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\golpe_kusi.png");
        }
        catch (...) {
            // Si algun sprite no se encuentra, el juego sigue corriendo sin el
            // (CJugador ya valida sprite == nullptr antes de dibujar).
        }

        try { spritePiedraKusi = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\piedra_kusi.png"); }
        catch (...) { spritePiedraKusi = nullptr; }

        try { spriteFlecha = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\flecha_arariwa.png"); }
        catch (...) { spriteFlecha = nullptr; }

        CrearArariwas();
        CrearArqueros();
    }

    // Los 3 Arariwas hacen spawn con X repartido segun la RONDA actual:
    // cada ronda avanza mas a lo largo del mapa (proporcional a
    // MAPA2_ANCHO), para que Kusi tenga que seguir avanzando por el
    // puente en vez de pelear todas las oleadas en el mismo lugar.
    //
    // Formula: centroX = MAPA2_ANCHO * (rondaActual / (RONDAS_TOTALES+1))
    // Con RONDAS_TOTALES_NIVEL2=4 y MAPA2_ANCHO=4601, da aproximadamente:
    //   Ronda 1 -> ~20% del mapa (X=920)
    //   Ronda 2 -> ~40% del mapa (X=1840)
    //   Ronda 3 -> ~60% del mapa (X=2760)
    //   Ronda 4 -> ~80% del mapa (X=3680)
    // Alrededor de ese centro, cada Arariwa aparece con una pequena
    // variacion aleatoria (VENTANA_SPAWN_ARARIWA) para que no sea
    // siempre el mismo punto exacto.
    //
    // Con Y se mantiene el mismo patron de 3 alturas repartidas, y el
    // angulo de rodeo igual que antes.
    static const int VENTANA_SPAWN_ARARIWA = 150; // +/- pixeles alrededor del centro de la ronda

    void CrearArariwas() {
        Random^ rng = gcnew Random();
        array<int>^ alturasArariwa = { 300, 500, 700 };

        Image^ spriteCaminarArariwa = nullptr;
        Image^ spriteGolpeArariwa = nullptr;
        try { spriteCaminarArariwa = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\walk_arariwa.png"); }
        catch (...) {}
        try { spriteGolpeArariwa = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\golpe_arariwa.png"); }
        catch (...) {}

        double anguloBase = 2.0 * Math::PI / CANTIDAD_ARARIWAS; // 120 grados entre cada uno

        // Centro de spawn de ESTA ronda, proporcional al ancho real del mapa.
        double progresoRonda = (double)rondaActual / (double)(RONDAS_TOTALES_NIVEL2 + 1);
        int centroXRonda = (int)(MAPA2_ANCHO * progresoRonda);

        // Limites de la ventana de spawn, recortados para no salirse del mapa.
        int minX = centroXRonda - VENTANA_SPAWN_ARARIWA;
        int maxX = centroXRonda + VENTANA_SPAWN_ARARIWA;
        if (minX < 0) minX = 0;
        if (maxX > MAPA2_ANCHO - SPRITE_ANCHO) maxX = MAPA2_ANCHO - SPRITE_ANCHO;
        if (maxX < minX) maxX = minX; // por si el mapa es muy chico, evita rango invertido

        for (int i = 0; i < CANTIDAD_ARARIWAS; i++) {
            int x = rng->Next(minX, maxX + 1);
            int y = alturasArariwa[i % alturasArariwa->Length];

            arariwas[i] = gcnew CArariwa(x, y);
            arariwas[i]->SpriteCaminar = spriteCaminarArariwa;
            arariwas[i]->SpriteGolpe = spriteGolpeArariwa;

            // Angulo evenly-spaced (0, 120, 240 grados) + un poco de
            // variacion aleatoria (+/- ~15 grados) para que no se vea
            // siempre exactamente igual de ronda a ronda.
            double jitter = (rng->NextDouble() - 0.5) * (Math::PI / 6.0);
            arariwas[i]->ConfigurarAngulo(i * anguloBase + jitter);
        }
    }

    // Los 2 Arariwas Arqueros hacen spawn cerca del mismo centro de la
    // ronda que los 3 cuerpo a cuerpo, pero un poco mas atras en X
    // (ANTES del centro, tanteable) para que se sientan como apoyo a
    // distancia detras de los melee, no mezclados en el mismo punto.
    static const int OFFSET_X_ARQUEROS = 200;

    void CrearArqueros() {
        Random^ rng = gcnew Random();
        array<int>^ alturasArqueros = { 400, 600 }; // distintas de las de los Arariwas melee
        array<int>^ offsetsDistanciaArqueros = { -150, 150 }; // uno se queda mas cerca, el otro mas lejos

        Image^ spriteCaminarArquero = nullptr;
        Image^ spriteDispararArquero = nullptr;
        try { spriteCaminarArquero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\walk_arariwaArquero.png"); }
        catch (...) {}
        try { spriteDispararArquero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\shoot_arariwa.png"); }
        catch (...) {}

        double progresoRonda = (double)rondaActual / (double)(RONDAS_TOTALES_NIVEL2 + 1);
        int centroXRonda = (int)(MAPA2_ANCHO * progresoRonda) - OFFSET_X_ARQUEROS;
        if (centroXRonda < 0) centroXRonda = 0;

        int minX = centroXRonda - VENTANA_SPAWN_ARARIWA;
        int maxX = centroXRonda + VENTANA_SPAWN_ARARIWA;
        if (minX < 0) minX = 0;
        if (maxX > MAPA2_ANCHO - SPRITE_ANCHO) maxX = MAPA2_ANCHO - SPRITE_ANCHO;
        if (maxX < minX) maxX = minX;

        for (int i = 0; i < CANTIDAD_ARQUEROS_POR_RONDA; i++) {
            int x = rng->Next(minX, maxX + 1);
            int y = alturasArqueros[i % alturasArqueros->Length];
            int offsetDistancia = offsetsDistanciaArqueros[i % offsetsDistanciaArqueros->Length];

            arqueros[i] = gcnew CArariwaArquero(x, y, offsetDistancia);
            arqueros[i]->SpriteCaminar = spriteCaminarArquero;
            arqueros[i]->SpriteDisparar = spriteDispararArquero;
        }
    }

    // Se llama UNA VEZ desde MyForm.h justo despues de crear este
    // CGameManager2 (al entrar al Nivel 2, o al reiniciarlo tras morir),
    // para que Kusi no pierda lo que ya desbloqueo/compro en el Nivel 1.
    void HeredarDeNivel1(bool tieneHuaraca, bool tieneGolpe, int monedasHeredadas,
        int hojasCocaHeredadas, int infusionesMunaHeredadas, int danoCompradoHeredado, int vidaHeredada) {
        jugador->TieneHuaraca = tieneHuaraca;
        jugador->TieneGolpe = tieneGolpe;
        monedas = monedasHeredadas;
        hojasCoca = hojasCocaHeredadas;
        infusionesMuna = infusionesMunaHeredadas;
        danoComprado = danoCompradoHeredado;
        jugador->Vida = vidaHeredada; // Kusi no debe regenerarse al 100% al cambiar de nivel
    }

    void registrarTeclaAbajo(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = true;

        if (keyCode == (int)Keys::Escape) {
            enPausa = !enPausa;
        }

        if (jugadorVivo && !enPausa) {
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
        }
    }

    void registrarTeclaArriba(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = false;
    }

    // Convierte jugador->IndexFila a la Direccion hacia donde debe volar
    // la piedra. Busca el primer slot libre en "proyectiles" y crea ahi
    // un nuevo CProyectil. Mismo patron que GameManager.h (Nivel 1).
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
                proyectiles[i]->ConfigurarSprite(spritePiedraKusi, 0, 1, 1);
                proyectiles[i]->ConfigurarTamano(16, 16);
                return;
            }
        }
    }

    void actualizarCiclo(int anchoVentana, int altoVentana) {
        if (enPausa || !jugadorVivo || nivelTerminado) return;

        if (timerNotificacionObjetivo > 0) timerNotificacionObjetivo--;

        // Se llama sin mapa de colisiones (nullptr): el Nivel 2 todavia no
        // tiene zonas bloqueadas/grietas propias mas alla de las que ya
        // tanteaste en MapaNivel2::generarZonas(). CJugador::mover() ya
        // esta preparado para funcionar sin validar colisiones cuando
        // mapaActual es nullptr.
        int posAnteriorX = jugador->MundoX;
        int posAnteriorY = jugador->MundoY;

        jugador->mover(teclas, nullptr);

        // --- LIMITE MANUAL DEL NIVEL 2 ---
        if (jugador->MundoX < 0) jugador->MundoX = 0;
        if (jugador->MundoX + jugador->Ancho > MAPA2_ANCHO) jugador->MundoX = MAPA2_ANCHO - jugador->Ancho;
        if (jugador->MundoY < NIVEL2_LIMITE_Y_ARRIBA) jugador->MundoY = NIVEL2_LIMITE_Y_ARRIBA;
        if (jugador->MundoY + jugador->Alto > NIVEL2_LIMITE_Y_ABAJO) jugador->MundoY = NIVEL2_LIMITE_Y_ABAJO - jugador->Alto;

        // --- ZONAS BLOQUEADAS DEL NIVEL 2 (ver MapaNivel2::generarZonas) ---
        if (mapa->hayColisionConLimite(jugador->getHitbox())) {
            jugador->MundoX = posAnteriorX;
            jugador->MundoY = posAnteriorY;
        }

        // Avanza la animacion de disparo. Cuando termina (13 columnas
        // completas), ActualizarDisparo() devuelve true UNA SOLA VEZ,
        // y ahi recien se crea la piedra.
        if (jugador->ActualizarDisparo()) {
            DispararHuaraca();
        }

        // Avanza la animacion de golpe. Cuando termina, ActualizarGolpe()
        // devuelve true UNA SOLA VEZ: en ese instante se revisa que
        // Arariwas/Arqueros quedaron dentro del radio de golpe y se les aplica dano.
        if (jugador->ActualizarGolpe()) {
            Rectangle areaGolpe = jugador->getHitbox();
            areaGolpe.Inflate(RADIO_GOLPE, RADIO_GOLPE);

            for (int i = 0; i < CANTIDAD_ARARIWAS; i++) {
                if (arariwas[i]->Activo && areaGolpe.IntersectsWith(arariwas[i]->getHitbox())) {
                    arariwas[i]->recibirDano(danoBase + danoComprado);
                }
            }
            for (int i = 0; i < CANTIDAD_ARQUEROS_POR_RONDA; i++) {
                if (arqueros[i]->Activo && areaGolpe.IntersectsWith(arqueros[i]->getHitbox())) {
                    arqueros[i]->recibirDano(danoBase + danoComprado);
                }
            }
        }

        // --- PROYECTILES: mover, despawnear fuera de rango, y chocar con Arariwas/Arqueros ---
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
                    continue;
                }

                bool yaChoco = false;

                // Colision con cada Arariwa vivo: aplica dano y desactiva la piedra.
                for (int j = 0; j < CANTIDAD_ARARIWAS; j++) {
                    if (arariwas[j]->Activo && proyectiles[i]->getHitbox().IntersectsWith(arariwas[j]->getHitbox())) {
                        arariwas[j]->recibirDano(danoBase + danoComprado);
                        proyectiles[i]->Activo = false;
                        yaChoco = true;
                        break;
                    }
                }

                // Colision con cada Arquero vivo (si no choco ya con un Arariwa).
                if (!yaChoco) {
                    for (int j = 0; j < CANTIDAD_ARQUEROS_POR_RONDA; j++) {
                        if (arqueros[j]->Activo && proyectiles[i]->getHitbox().IntersectsWith(arqueros[j]->getHitbox())) {
                            arqueros[j]->recibirDano(danoBase + danoComprado);
                            proyectiles[i]->Activo = false;
                            break;
                        }
                    }
                }
            }
        }

        // --- FLECHAS DE LOS ARQUEROS: mover, despawnear fuera de rango, chocar con Kusi ---
        for (int i = 0; i < MAX_FLECHAS; i++) {
            if (flechas[i] != nullptr && flechas[i]->Activo) {
                flechas[i]->mover();

                bool fueraDeRangoX = flechas[i]->MundoX < camaraOffsetX - margenDespawn ||
                    flechas[i]->MundoX > camaraOffsetX + anchoVentana + margenDespawn;
                bool fueraDeRangoY = flechas[i]->MundoY < -margenDespawn ||
                    flechas[i]->MundoY > altoVentana + margenDespawn;

                if (fueraDeRangoX || fueraDeRangoY) {
                    flechas[i]->Activo = false;
                    continue;
                }

                if (jugadorVivo && flechas[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                    jugador->recibirDano(flechas[i]->Dano);
                    flechas[i]->Activo = false;
                }
            }
        }

        // --- IA DE LOS ARQUEROS ---
        int arquerosVivos = 0;
        for (int i = 0; i < CANTIDAD_ARQUEROS_POR_RONDA; i++) {
            if (!arqueros[i]->Activo) continue;
            arquerosVivos++;

            arqueros[i]->perseguir(jugador->MundoX, jugador->MundoY);
            arqueros[i]->ActualizarTimerDisparo(jugador->MundoX, jugador->MundoY);

            if (arqueros[i]->ActualizarDisparo()) {
                Direccion dirFlecha;
                switch (arqueros[i]->IndexFila) {
                case 0: dirFlecha = Direccion::Arriba;    break;
                case 1: dirFlecha = Direccion::Izquierda; break;
                case 3: dirFlecha = Direccion::Derecha;   break;
                default: dirFlecha = Direccion::Abajo;    break;
                }

                for (int f = 0; f < MAX_FLECHAS; f++) {
                    if (flechas[f] == nullptr || !flechas[f]->Activo) {
                        flechas[f] = gcnew CProyectil(arqueros[i]->MundoX, arqueros[i]->MundoY, dirFlecha);
                        flechas[f]->ConfigurarSprite(spriteFlecha, 0, 4, 1);
                        flechas[f]->ConfigurarTamano(16, 16);
                        flechas[f]->Dano = DANO_FLECHA_ARARIWA;
                        break;
                    }
                }
            }
        }

        // --- IA DE LOS ARARIWAS ---
        int arariwasVivos = 0;
        for (int i = 0; i < CANTIDAD_ARARIWAS; i++) {
            if (!arariwas[i]->Activo) continue; // muerto: no persigue, no golpea, no cuenta
            arariwasVivos++;

            arariwas[i]->perseguir(jugador->MundoX, jugador->MundoY);

            if (!arariwas[i]->EstaGolpeando &&
                arariwas[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                arariwas[i]->IniciarGolpe();
            }

            if (arariwas[i]->ActualizarGolpe()) {
                jugador->recibirDano(arariwas[i]->Dano);
            }
        }

        if (arariwasVivos == 0 && arquerosVivos == 0) {
            if (rondaActual < RONDAS_TOTALES_NIVEL2) {
                // Todavia quedan rondas: aparece la siguiente oleada.
                rondaActual++;
                CrearArariwas();
                CrearArqueros();
            }
            else {
                // Ya se completaron todas las rondas.
                nivelTerminado = true;
            }
        }

        // Camara siguiendo a Kusi en X, usando la sobrecarga de enfocar()
        // que recibe el ancho del mapa como parametro (ver Camara.h).
        camara->enfocar(jugador->MundoX, anchoVentana, MAPA2_ANCHO);
        camaraOffsetX = camara->getOffsetX();

        if (jugador->Vida <= 0) jugadorVivo = false;
    }

    void renderizarEscena(Graphics^ g, int anchoVentana, int altoVentana) {
        g->Clear(Color::Black);

        mapa->dibujar(g, camaraOffsetX, anchoVentana, altoVentana);

        for (int i = 0; i < CANTIDAD_ARARIWAS; i++) {
            arariwas[i]->dibujar(g, camaraOffsetX);
        }

        for (int i = 0; i < CANTIDAD_ARQUEROS_POR_RONDA; i++) {
            arqueros[i]->dibujar(g, camaraOffsetX);
        }

        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i] != nullptr) {
                proyectiles[i]->dibujar(g, camaraOffsetX);
            }
        }

        for (int i = 0; i < MAX_FLECHAS; i++) {
            if (flechas[i] != nullptr) {
                flechas[i]->dibujar(g, camaraOffsetX);
            }
        }

        if (jugadorVivo) {
            jugador->dibujar(g, camaraOffsetX);
        }

        // --- HUD: mismos elementos que el Nivel 1 (vida, monedas, coca, muna) ---
        hud->DibujarEstadisticas(g, jugador->Vida, VIDA_MAX, monedas, hojasCoca, infusionesMuna, anchoVentana, altoVentana);

        if (timerNotificacionObjetivo > 0) {
            hud->DibujarNotificacionObjetivo(g, "OBJETIVO: derrota a las 4 rondas de Arariwas y Arqueros", anchoVentana, altoVentana);
        }

        // --- Contador de enemigos (Arariwas + Arqueros juntos), en el lugar de la barra de progreso ---
        int enemigosVivosParaHUD = 0;
        for (int i = 0; i < CANTIDAD_ARARIWAS; i++) {
            if (arariwas[i]->Activo) enemigosVivosParaHUD++;
        }
        for (int i = 0; i < CANTIDAD_ARQUEROS_POR_RONDA; i++) {
            if (arqueros[i]->Activo) enemigosVivosParaHUD++;
        }
        int enemigosTotalParaHUD = CANTIDAD_ARARIWAS + CANTIDAD_ARQUEROS_POR_RONDA;
        hud->DibujarContadorEnemigos(g, enemigosVivosParaHUD, enemigosTotalParaHUD, rondaActual, RONDAS_TOTALES_NIVEL2, anchoVentana, altoVentana);

        //  Menu de pausa (encima de todo lo demas), mismos elementos que el Nivel 1 ---
        if (enPausa) {
            hud->DibujarPausa(g, jugador->Vida, VIDA_MAX, monedas, hojasCoca,
                infusionesMuna, danoBase, danoComprado,
                "Sobrevive a los Arariwas y\navanza por el Gran Puente.",
                anchoVentana, altoVentana);
        }

        //  Pantalla de derrota (encima de absolutamente todo) 
        if (!jugadorVivo) {
            hud->DibujarDerrota(g, anchoVentana, altoVentana);
        }
    }

    void ActualizarMousePausa(int x, int y) {
        hud->ActualizarMouse(x, y);
    }

    // Se llama desde MyForm cuando se hace click con el mouse mientras
    // enPausa == true. Devuelve true si el click fue "Salir al menu"
    // (MyForm decide que hacer, igual que en el Nivel 1).
    bool ProcesarClickPausa(int clickX, int clickY) {
        if (!enPausa) return false;

        int resultado = hud->ProcesarClickPausa(clickX, clickY);
        if (resultado == 1) {
            enPausa = false; // Reanudar
        }
        else if (resultado == 2) {
            return true; // Salir al menu
        }
        return false;
    }

    // Se llama desde MyForm cuando se hace click con el mouse mientras
    // !jugadorVivo (pantalla de derrota). Si se hizo click en "Reiniciar
    // Nivel", MyForm.h decide recrear este CGameManager2 desde cero.
    bool ProcesarClickDerrota(int clickX, int clickY) {
        if (jugadorVivo) return false;
        return hud->ProcesarClickDerrota(clickX, clickY);
    }

    property bool JugadorVivo { bool get() { return jugadorVivo; } }
    property bool EnPausa { bool get() { return enPausa; } }

    // Se usan al pasar del Nivel 2 al Nivel 3 (ver MyForm.h), para que
    // Kusi conserve lo que tenia/uso en el Nivel 2 (no lo del Nivel 1,
    // que puede estar desactualizado si compro o uso items aca).
    property bool TieneHuaracaJugador { bool get() { return jugador->TieneHuaraca; } }
    property bool TieneGolpeJugador { bool get() { return jugador->TieneGolpe; } }
    property int MonedasJugador { int get() { return monedas; } }
    property int VidaJugador { int get() { return jugador->Vida; } }
    property int HojasCocaJugador { int get() { return hojasCoca; } }
    property int InfusionesMunaJugador { int get() { return infusionesMuna; } }
    property int DanoCompradoJugador { int get() { return danoComprado; } }
    property bool NivelTerminado { bool get() { return nivelTerminado; } }
};