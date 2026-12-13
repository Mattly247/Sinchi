#pragma once
#include "Constantes.h"
#include "Recursos.h"
#include "Jugador.h"
#include "EfectoEmbestidaKusi.h"
#include "Camara.h"
#include "MapaNivel3.h"
#include "HUD.h"
#include "Sacerdote.h"
#include "Proyectil.h"
#include "RayoSacerdote.h"
#include "LlamaSuelo.h"
#include "Arariwa.h"
#include "ArariwaArquero.h"
#include <cstdlib>

using namespace std;
using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

public ref class CGameManager3 {
private:
    CJugador^ jugador;
    MapaNivel3^ mapa;
    CCamara^ camara;
    CHud^ hud;
    CSacerdote^ sacerdote;

    // --- Proyectiles del Sacerdote ---
    static const int MAX_PROYECTILES_SACERDOTE = 12;
    array<CProyectil^>^ proyectilesSacerdote;
    Image^ spritePoderMorado;
    Image^ spritePoderVerde;
    int contadorDisparosMorados;

    // --- Rayos del Sacerdote ---
    static const int MAX_RAYOS_SACERDOTE = 6;
    static const int FRAMES_ENTRE_RAYOS = 10;
    array<CRayoSacerdote^>^ rayosSacerdote;
    array<int>^ ordenVariantesRayos;
    Image^ spriteRayos;
    int contadorPoderesVerdes;
    int rayosGenerados;
    int timerEntreRayos;
    int ultimoXRayoX;
    bool tormentaRayosActiva;

    // --- Proyectiles de Kusi ---
    static const int MAX_PROYECTILES_KUSI = 5;
    array<CProyectil^>^ proyectilesKusi;
    Image^ spritePiedraKusi;

    // --- Llamas de la embestida ---
    static const int MAX_LLAMAS_EMBESTIDA = 20;
    static const int FRAMES_ENTRE_LLAMAS_EMBESTIDA = 5;
    static const int DANO_LLAMA_EMBESTIDA = 10;
    static const int COOLDOWN_DANO_LLAMA = 30;

    array<CLlamaSuelo^>^ llamasEmbestida;
    Image^ spriteLlamaEmbestida;
    int  timerLlamasEmbestida;
    int  cooldownDanoLlama;
    bool embestidaActivaAnterior;

    // --- Guardianes invocados por el Sacerdote ---
    static const int CANTIDAD_LANCEROS_INVOCADOS = 2;
    static const int CANTIDAD_ARQUEROS_INVOCADOS = 2;
    static const int MAX_FLECHAS_INVOCADAS = 8;

    array<CArariwa^>^ lancerosInvocados;
    array<CArariwaArquero^>^ arquerosInvocados;
    array<CProyectil^>^ flechasInvocadas;

    Image^ spriteCaminarLancero;
    Image^ spriteGolpeLancero;
    Image^ spriteCaminarArquero;
    Image^ spriteDispararArquero;
    Image^ spriteFlechaInvocada;

    bool invocacionRealizada;
    bool invocadosActivos;

    // >>> ATAQUE DEFINITIVO DEL SACERDOTE (definitiva.png) <<<
    // Se activa UNA SOLA VEZ cuando la vida del sacerdote cae por debajo
    // de UMBRAL_ATAQUE_DEFINITIVO_PORCENTAJE. Congela al sacerdote (no
    // hace nada mas mientras dura), muestra el rayo enorme centrado en
    // Kusi, y le aplica el "guaranteed hit" dejandolo a 1 de vida.
    bool ataqueDefinitivoRealizado;
    bool ataqueDefinitivoActivo;
    int timerAtaqueDefinitivo;
    Image^ spriteDefinitiva;
    // >>> FIN ATAQUE DEFINITIVO <<<

    // Controla que cada objetivo reciba dano una sola vez por embestida.
    bool embestidaKusiGolpeoSacerdote;
    array<bool>^ embestidaKusiGolpeoLanceros;
    array<bool>^ embestidaKusiGolpeoArqueros;

    // Notificacion mostrada al ENTRAR al Nivel 3, avisando que el golpe
    // de Kusi evoluciono a una embestida con fuego. Se muestra por unos
    // segundos y luego desaparece sola.
    // Notificacion de objetivo al empezar el nivel (se muestra PRIMERO,
    // antes que la de "tu golpe evoluciono", para que no se encimen).
    int timerNotificacionObjetivo;
    static const int FRAMES_NOTIFICACION_OBJETIVO = 240; // ~4 segundos a 60 FPS

    int timerNotificacionEmbestida;
    static const int FRAMES_NOTIFICACION_EMBESTIDA = 240; // ~4 segundos a 60 FPS

    array<bool>^ teclas;
    int  camaraOffsetX;
    bool enPausa;
    bool jugadorVivo;
    bool nivelTerminado;

    // --- Economia heredada ---
    int monedas;
    int hojasCoca;
    int infusionesMuna;
    int danoBase;
    int danoComprado;

public:
    CGameManager3() {
        teclas = gcnew array<bool>(256);
        for (int i = 0; i < 256; i++) teclas[i] = false;

        mapa = gcnew MapaNivel3();
        jugador = gcnew CJugador(50, NIVEL3_LIMITE_Y_ARRIBA + 50);
        camara = gcnew CCamara();
        camaraOffsetX = 0;
        hud = gcnew CHud();

        enPausa = false;
        jugadorVivo = true;
        nivelTerminado = false;

        contadorDisparosMorados = 0;
        contadorPoderesVerdes = 0;
        rayosGenerados = 0;
        timerEntreRayos = 0;
        ultimoXRayoX = -10000;
        tormentaRayosActiva = false;

        // Llamas embestida
        timerLlamasEmbestida = 0;
        cooldownDanoLlama = 0;
        embestidaActivaAnterior = false;
        llamasEmbestida = gcnew array<CLlamaSuelo^>(MAX_LLAMAS_EMBESTIDA);

        // Guardianes invocados
        invocacionRealizada = false;
        invocadosActivos = false;
        lancerosInvocados = gcnew array<CArariwa^>(CANTIDAD_LANCEROS_INVOCADOS);
        arquerosInvocados = gcnew array<CArariwaArquero^>(CANTIDAD_ARQUEROS_INVOCADOS);
        flechasInvocadas = gcnew array<CProyectil^>(MAX_FLECHAS_INVOCADAS);

        // >>> ATAQUE DEFINITIVO DEL SACERDOTE <<<
        ataqueDefinitivoRealizado = false;
        ataqueDefinitivoActivo = false;
        timerAtaqueDefinitivo = 0;
        try { spriteDefinitiva = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\definitiva.png"); }
        catch (...) { spriteDefinitiva = nullptr; }
        // >>> FIN ATAQUE DEFINITIVO <<<

        // Se activa desde el primer frame del Nivel 3.
        timerNotificacionObjetivo = FRAMES_NOTIFICACION_OBJETIVO;
        timerNotificacionEmbestida = 0; // arranca recien cuando termine la de objetivo (ver actualizarCiclo)

        embestidaKusiGolpeoSacerdote = false;
        embestidaKusiGolpeoLanceros =
            gcnew array<bool>(CANTIDAD_LANCEROS_INVOCADOS);
        embestidaKusiGolpeoArqueros =
            gcnew array<bool>(CANTIDAD_ARQUEROS_INVOCADOS);

        for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++)
            embestidaKusiGolpeoLanceros[i] = false;

        for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++)
            embestidaKusiGolpeoArqueros[i] = false;

        // Rayos
        rayosSacerdote = gcnew array<CRayoSacerdote^>(MAX_RAYOS_SACERDOTE);
        ordenVariantesRayos = gcnew array<int>(MAX_RAYOS_SACERDOTE);
        for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++)
            ordenVariantesRayos[i] = i;

        // Economia por defecto
        monedas = 0;
        hojasCoca = 0;
        infusionesMuna = 0;
        danoBase = 10;
        danoComprado = 0;

        // Sprites de Kusi
        try {
            jugador->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\walk_kusi.png");
            jugador->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\run_kusi.png");
            jugador->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\jump_kusi.png");
            jugador->SpriteDisparar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\shoot.png");
            jugador->SpriteEmbestida = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\embestida_kusi.png");
            jugador->SpriteEfectoEmbestida = CRecursos::Imagen(
                "Imagenes\\Sprites\\kusi\\efecto_embestida_kusi.png"
            );
        }
        catch (...) {}

        try { spritePiedraKusi = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\piedra_kusi.png"); }
        catch (...) { spritePiedraKusi = nullptr; }

        // Sacerdote
        int sacerdoteX = MAPA3_ANCHO - 250;
        int sacerdoteY = NIVEL3_LIMITE_Y_ARRIBA + 50;
        sacerdote = gcnew CSacerdote(sacerdoteX, sacerdoteY);
        try {
            sacerdote->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\walk_sacerdote.png");
            sacerdote->SpriteDisparar = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\shoot_sacerdote.png");
            sacerdote->SpriteEmbestida = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\embestida_sacerdote.png");
        }
        catch (...) {}

        try { spritePoderMorado = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\poder_morado.png"); }
        catch (...) { spritePoderMorado = nullptr; }

        try { spritePoderVerde = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\poder_verde.png"); }
        catch (...) { spritePoderVerde = nullptr; }

        try { spriteRayos = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\rayos.png"); }
        catch (...) { spriteRayos = nullptr; }

        // Sprite llama embestida
        try {
            spriteLlamaEmbestida = CRecursos::Imagen("Imagenes\\Sprites\\sacerdote\\llama_sacerdote.png");
        }
        catch (...) { spriteLlamaEmbestida = nullptr; }

        // Sprites de los cuatro guardianes invocados
        try { spriteCaminarLancero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\walk_arariwa.png"); }
        catch (...) { spriteCaminarLancero = nullptr; }

        try { spriteGolpeLancero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\golpe_arariwa.png"); }
        catch (...) { spriteGolpeLancero = nullptr; }

        // Se usa walk_arariwa.png porque esta clase recorta cuadros de 64x64.
        try { spriteCaminarArquero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\walk_arariwaArquero.png"); }
        catch (...) { spriteCaminarArquero = nullptr; }

        try { spriteDispararArquero = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\shoot_arariwa.png"); }
        catch (...) { spriteDispararArquero = nullptr; }

        try { spriteFlechaInvocada = CRecursos::Imagen("Imagenes\\Sprites\\arariwa\\flecha_arariwa.png"); }
        catch (...) { spriteFlechaInvocada = nullptr; }

        proyectilesSacerdote = gcnew array<CProyectil^>(MAX_PROYECTILES_SACERDOTE);
        proyectilesKusi = gcnew array<CProyectil^>(MAX_PROYECTILES_KUSI);
    }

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
        if (keyCode == (int)Keys::Escape) enPausa = !enPausa;
        if (!jugadorVivo || enPausa) return;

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
        if (keyCode == (int)Keys::L && jugador->TieneHuaraca)
            jugador->IniciarDisparo();
        if (keyCode == (int)Keys::K && jugador->TieneGolpe) {
            if (jugador->IniciarEmbestida()) {
                ReiniciarImpactosEmbestidaKusi();
            }
        }
    }

    void registrarTeclaArriba(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = false;
    }

    void DispararHuaraca() {
        Direccion dir;
        switch (jugador->IndexFila) {
        case 0: dir = Direccion::Arriba;    break;
        case 1: dir = Direccion::Izquierda; break;
        case 3: dir = Direccion::Derecha;   break;
        default: dir = Direccion::Abajo;    break;
        }
        for (int i = 0; i < MAX_PROYECTILES_KUSI; i++) {
            if (proyectilesKusi[i] == nullptr || !proyectilesKusi[i]->Activo) {
                proyectilesKusi[i] = gcnew CProyectil(jugador->MundoX, jugador->MundoY, dir);
                proyectilesKusi[i]->ConfigurarSprite(spritePiedraKusi, 0, 1, 1);
                proyectilesKusi[i]->ConfigurarTamano(16, 16);
                return;
            }
        }
    }

    int BuscarEspacioProyectilSacerdote() {
        for (int i = 0; i < MAX_PROYECTILES_SACERDOTE; i++)
            if (proyectilesSacerdote[i] == nullptr || !proyectilesSacerdote[i]->Activo)
                return i;
        return -1;
    }

    int BuscarEspacioLlamaEmbestida() {
        for (int i = 0; i < MAX_LLAMAS_EMBESTIDA; i++)
            if (llamasEmbestida[i] == nullptr || !llamasEmbestida[i]->Activo)
                return i;
        return -1;
    }

    void CrearLlamaEmbestida() {
        if (spriteLlamaEmbestida == nullptr) return;

        int espacio = BuscarEspacioLlamaEmbestida();
        if (espacio == -1) return;

        int anchoLlama = 150;
        int altoLlama = 100;

        int centroSacerdoteX = sacerdote->MundoX + sacerdote->Ancho;
        int piesSacerdoteY = sacerdote->MundoY + sacerdote->Alto * 2;

        int posicionLlamaX = centroSacerdoteX - anchoLlama / 2;
        int posicionLlamaY = piesSacerdoteY - altoLlama;

        llamasEmbestida[espacio] = gcnew CLlamaSuelo(
            posicionLlamaX, posicionLlamaY, spriteLlamaEmbestida);
    }

    void ActualizarLlamasEmbestida() {
        if (cooldownDanoLlama > 0) cooldownDanoLlama--;

        bool embistiendoAhora = sacerdote->Activo && sacerdote->EstaEmbistiendo;

        if (embistiendoAhora) {
            if (!embestidaActivaAnterior) {
                // Primera llama al inicio de la embestida
                CrearLlamaEmbestida();
                timerLlamasEmbestida = 0;
            }
            else {
                timerLlamasEmbestida++;
                if (timerLlamasEmbestida >= FRAMES_ENTRE_LLAMAS_EMBESTIDA) {
                    CrearLlamaEmbestida();
                    timerLlamasEmbestida = 0;
                }
            }
        }
        else {
            timerLlamasEmbestida = 0;
        }

        embestidaActivaAnterior = embistiendoAhora;

        // Actualizar y aplicar da?o de cada llama
        for (int i = 0; i < MAX_LLAMAS_EMBESTIDA; i++) {
            if (llamasEmbestida[i] == nullptr || !llamasEmbestida[i]->Activo) continue;

            llamasEmbestida[i]->actualizar();

            if (jugadorVivo && cooldownDanoLlama == 0 &&
                llamasEmbestida[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                jugador->recibirDano(DANO_LLAMA_EMBESTIDA);
                cooldownDanoLlama = COOLDOWN_DANO_LLAMA;
            }
        }
    }

    void IniciarTormentaRayos() {
        tormentaRayosActiva = true;
        rayosGenerados = 0;
        timerEntreRayos = 0;
        ultimoXRayoX = -10000;

        for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++)
            ordenVariantesRayos[i] = i;

        Random^ rng = gcnew Random();
        for (int i = MAX_RAYOS_SACERDOTE - 1; i > 0; i--) {
            int j = rng->Next(0, i + 1);
            int t = ordenVariantesRayos[i];
            ordenVariantesRayos[i] = ordenVariantesRayos[j];
            ordenVariantesRayos[j] = t;
        }
    }

    void CrearRayoAleatorio(int anchoVentana, int sueloPantalla) {
        if (rayosGenerados >= MAX_RAYOS_SACERDOTE) return;

        int anchoRayo = 96;
        int margen = 30;
        int limiteIzq = camaraOffsetX + margen;
        int limiteDer = camaraOffsetX + anchoVentana - anchoRayo - margen;
        if (limiteDer <= limiteIzq) return;

        int centroJugadorX = jugador->MundoX + jugador->Ancho;
        int radioCaida = 450;
        int minimoZona = centroJugadorX - radioCaida - anchoRayo / 2;
        int maximoZona = centroJugadorX + radioCaida - anchoRayo / 2;

        if (minimoZona < limiteIzq) minimoZona = limiteIzq;
        if (maximoZona > limiteDer) maximoZona = limiteDer;
        if (maximoZona <= minimoZona) { minimoZona = limiteIzq; maximoZona = limiteDer; }

        Random^ rng = gcnew Random();
        int posicionX = minimoZona + rng->Next(0, maximoZona - minimoZona + 1);

        for (int intentos = 0;
            Math::Abs(posicionX - ultimoXRayoX) < 80 && intentos < 10;
            intentos++)
            posicionX = minimoZona + rng->Next(0, maximoZona - minimoZona + 1);

        ultimoXRayoX = posicionX;

        rayosSacerdote[rayosGenerados] = gcnew CRayoSacerdote(
            posicionX, sueloPantalla,
            ordenVariantesRayos[rayosGenerados],
            spriteRayos, sacerdote->Dano);
        rayosGenerados++;
    }

    void ActualizarTormentaRayos(int anchoVentana, int sueloPantalla) {
        if (!tormentaRayosActiva) return;

        if (rayosGenerados < MAX_RAYOS_SACERDOTE) {
            timerEntreRayos++;
            if (rayosGenerados == 0 || timerEntreRayos >= FRAMES_ENTRE_RAYOS) {
                CrearRayoAleatorio(anchoVentana, sueloPantalla);
                timerEntreRayos = 0;
            }
        }

        bool hayRayosActivos = false;
        for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++) {
            if (rayosSacerdote[i] == nullptr || !rayosSacerdote[i]->Activo) continue;
            rayosSacerdote[i]->mover();
            if (rayosSacerdote[i]->Activo) hayRayosActivos = true;

            if (rayosSacerdote[i]->Impactando &&
                !rayosSacerdote[i]->DanoAplicado &&
                rayosSacerdote[i]->getHitboxRayo().IntersectsWith(jugador->getHitbox())) {
                jugador->recibirDano(rayosSacerdote[i]->Dano);
                rayosSacerdote[i]->MarcarDanoAplicado();
            }
        }

        if (rayosGenerados >= MAX_RAYOS_SACERDOTE && !hayRayosActivos)
            tormentaRayosActiva = false;
    }

    int LimitarValor(int valor, int minimo, int maximo) {
        if (valor < minimo) return minimo;
        if (valor > maximo) return maximo;
        return valor;
    }

    // Toda fuente de dano al sacerdote (huaraca, embestida) pasa por aqui
    // en vez de llamar a sacerdote->recibirDano() directo. Si el golpe lo
    // matara de un solo tiro ANTES de haber mostrado su ataque definitivo
    // (el rayo, ver UMBRAL_ATAQUE_DEFINITIVO_PORCENTAJE), se recorta el
    // dano para dejarlo con 1 de vida en vez de matarlo — asi el ataque
    // definitivo siempre alcanza a activarse, sin importar que tan fuerte
    // sea el golpe que lo tumbo por debajo del umbral.
    void AplicarDanoASacerdote(int cantidad) {
        if (!sacerdote->Activo) return;

        if (!ataqueDefinitivoRealizado && sacerdote->Vida - cantidad <= 0) {
            cantidad = sacerdote->Vida - 1;
            if (cantidad < 0) cantidad = 0;
        }

        sacerdote->recibirDano(cantidad);
    }

    void LimpiarAtaquesParaInvocacion() {
        tormentaRayosActiva = false;
        rayosGenerados = 0;
        timerEntreRayos = 0;
        contadorDisparosMorados = 0;
        contadorPoderesVerdes = 0;
        timerLlamasEmbestida = 0;
        embestidaActivaAnterior = false;

        for (int i = 0; i < MAX_PROYECTILES_SACERDOTE; i++) {
            if (proyectilesSacerdote[i] != nullptr)
                proyectilesSacerdote[i]->Activo = false;
        }

        for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++) {
            if (rayosSacerdote[i] != nullptr)
                rayosSacerdote[i]->Activo = false;
        }

        for (int i = 0; i < MAX_LLAMAS_EMBESTIDA; i++) {
            if (llamasEmbestida[i] != nullptr)
                llamasEmbestida[i]->Activo = false;
        }
    }

    void InvocarArariwas(int anchoVentana, int posicionMinimaY, int posicionMaximaY) {
        LimpiarAtaquesParaInvocacion();

        int anchoVisual = SPRITE_ANCHO * 2;
        int minimoX = camaraOffsetX + 60;
        int maximoX = camaraOffsetX + anchoVentana - anchoVisual - 60;
        int maximoMapaX = MAPA3_ANCHO - anchoVisual;

        minimoX = LimitarValor(minimoX, 0, maximoMapaX);
        maximoX = LimitarValor(maximoX, 0, maximoMapaX);

        if (maximoX < minimoX) maximoX = minimoX;

        int espacioVisible = maximoX - minimoX;

        int arqueroIzquierdoX = minimoX;
        int lanceroIzquierdoX = minimoX + espacioVisible / 3;
        int lanceroDerechoX = minimoX + (espacioVisible * 2) / 3;
        int arqueroDerechoX = maximoX;

        int filaSuperior = posicionMinimaY + 15;
        int filaInferior = posicionMaximaY - 15;
        if (filaInferior < filaSuperior) filaInferior = filaSuperior;

        lancerosInvocados[0] = gcnew CArariwa(lanceroIzquierdoX, filaSuperior);
        lancerosInvocados[0]->SpriteCaminar = spriteCaminarLancero;
        lancerosInvocados[0]->SpriteGolpe = spriteGolpeLancero;
        lancerosInvocados[0]->ConfigurarAngulo(0.0);

        lancerosInvocados[1] = gcnew CArariwa(lanceroDerechoX, filaInferior);
        lancerosInvocados[1]->SpriteCaminar = spriteCaminarLancero;
        lancerosInvocados[1]->SpriteGolpe = spriteGolpeLancero;
        lancerosInvocados[1]->ConfigurarAngulo(Math::PI);

        arquerosInvocados[0] = gcnew CArariwaArquero(arqueroIzquierdoX, filaInferior);
        arquerosInvocados[0]->SpriteCaminar = spriteCaminarArquero;
        arquerosInvocados[0]->SpriteDisparar = spriteDispararArquero;

        arquerosInvocados[1] = gcnew CArariwaArquero(arqueroDerechoX, filaSuperior);
        arquerosInvocados[1]->SpriteCaminar = spriteCaminarArquero;
        arquerosInvocados[1]->SpriteDisparar = spriteDispararArquero;

        for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++) {
            if (flechasInvocadas[i] != nullptr)
                flechasInvocadas[i]->Activo = false;
        }

        invocacionRealizada = true;
        invocadosActivos = true;
    }

    void CrearFlechaInvocada(CArariwaArquero^ arquero) {
        int velocidadX = 0;
        int velocidadY = 0;

        switch (arquero->IndexFila) {
        case 0:
            velocidadY = -VELOCIDAD_FLECHA;
            break;
        case 1:
            velocidadX = -VELOCIDAD_FLECHA;
            break;
        case 3:
            velocidadX = VELOCIDAD_FLECHA;
            break;
        case 2:
        default:
            velocidadY = VELOCIDAD_FLECHA;
            break;
        }

        for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++) {
            if (flechasInvocadas[i] == nullptr || !flechasInvocadas[i]->Activo) {
                int salidaX = arquero->MundoX + arquero->Ancho;
                int salidaY = arquero->MundoY + arquero->Alto;

                flechasInvocadas[i] = gcnew CProyectil(
                    salidaX, salidaY, velocidadX, velocidadY);
                flechasInvocadas[i]->ConfigurarSprite(spriteFlechaInvocada, 0, 4, 1);
                flechasInvocadas[i]->ConfigurarTamano(16, 16);
                flechasInvocadas[i]->Dano = DANO_FLECHA_ARARIWA;
                return;
            }
        }
    }

    void ActualizarArariwasInvocados(
        int anchoVentana,
        int altoVentana,
        int posicionMinimaY,
        int posicionMaximaY
    ) {
        if (!invocadosActivos) return;

        int enemigosVivos = 0;
        int anchoVisual = SPRITE_ANCHO * 2;

        // Lanceros cuerpo a cuerpo
        for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++) {
            if (lancerosInvocados[i] == nullptr || !lancerosInvocados[i]->Activo)
                continue;

            enemigosVivos++;
            lancerosInvocados[i]->perseguir(jugador->MundoX, jugador->MundoY);

            lancerosInvocados[i]->MundoX = LimitarValor(
                lancerosInvocados[i]->MundoX, 0, MAPA3_ANCHO - anchoVisual);
            lancerosInvocados[i]->MundoY = LimitarValor(
                lancerosInvocados[i]->MundoY, posicionMinimaY, posicionMaximaY);

            if (!lancerosInvocados[i]->EstaGolpeando &&
                lancerosInvocados[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                lancerosInvocados[i]->IniciarGolpe();
            }

            if (lancerosInvocados[i]->ActualizarGolpe() &&
                lancerosInvocados[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                jugador->recibirDano(lancerosInvocados[i]->Dano);
            }
        }

        // Arqueros
        for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++) {
            if (arquerosInvocados[i] == nullptr || !arquerosInvocados[i]->Activo)
                continue;

            enemigosVivos++;
            arquerosInvocados[i]->perseguir(jugador->MundoX, jugador->MundoY);

            arquerosInvocados[i]->MundoX = LimitarValor(
                arquerosInvocados[i]->MundoX, 0, MAPA3_ANCHO - anchoVisual);
            arquerosInvocados[i]->MundoY = LimitarValor(
                arquerosInvocados[i]->MundoY, posicionMinimaY, posicionMaximaY);

            arquerosInvocados[i]->ActualizarTimerDisparo(
                jugador->MundoX, jugador->MundoY);

            if (arquerosInvocados[i]->ActualizarDisparo())
                CrearFlechaInvocada(arquerosInvocados[i]);
        }

        // Flechas de los arqueros
        int margenDespawn = 100;
        for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++) {
            if (flechasInvocadas[i] == nullptr || !flechasInvocadas[i]->Activo)
                continue;

            flechasInvocadas[i]->mover();

            bool fueraX =
                flechasInvocadas[i]->MundoX < camaraOffsetX - margenDespawn ||
                flechasInvocadas[i]->MundoX > camaraOffsetX + anchoVentana + margenDespawn;

            bool fueraY =
                flechasInvocadas[i]->MundoY < -margenDespawn ||
                flechasInvocadas[i]->MundoY > altoVentana + margenDespawn;

            if (fueraX || fueraY) {
                flechasInvocadas[i]->Activo = false;
                continue;
            }

            if (jugadorVivo &&
                flechasInvocadas[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                jugador->recibirDano(flechasInvocadas[i]->Dano);
                flechasInvocadas[i]->Activo = false;
            }
        }

        if (enemigosVivos == 0) {
            invocadosActivos = false;

            for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++) {
                if (flechasInvocadas[i] != nullptr)
                    flechasInvocadas[i]->Activo = false;
            }
        }
    }

    void ReiniciarImpactosEmbestidaKusi() {
        embestidaKusiGolpeoSacerdote = false;

        for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++)
            embestidaKusiGolpeoLanceros[i] = false;

        for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++)
            embestidaKusiGolpeoArqueros[i] = false;
    }

    void ActualizarDanoEmbestidaKusi() {
        if (!jugador->EstaEmbistiendo) return;

        Rectangle areaEmbestida = jugador->getHitbox();
        areaEmbestida.Inflate(18, 8);

        int danoEmbestida =
            danoBase +
            danoComprado +
            DANO_EXTRA_EMBESTIDA_KUSI;

        // Los guardianes reciben dano incluso mientras protegen al jefe.
        for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++) {
            if (embestidaKusiGolpeoLanceros[i]) continue;

            if (lancerosInvocados[i] != nullptr &&
                lancerosInvocados[i]->Activo &&
                areaEmbestida.IntersectsWith(
                    lancerosInvocados[i]->getHitbox())) {

                lancerosInvocados[i]->recibirDano(danoEmbestida);
                embestidaKusiGolpeoLanceros[i] = true;
            }
        }

        for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++) {
            if (embestidaKusiGolpeoArqueros[i]) continue;

            if (arquerosInvocados[i] != nullptr &&
                arquerosInvocados[i]->Activo &&
                areaEmbestida.IntersectsWith(
                    arquerosInvocados[i]->getHitbox())) {

                arquerosInvocados[i]->recibirDano(danoEmbestida);
                embestidaKusiGolpeoArqueros[i] = true;
            }
        }

        // El Sacerdote se mantiene protegido mientras vivan los guardianes.
        if (!invocadosActivos &&
            !embestidaKusiGolpeoSacerdote &&
            sacerdote->Activo &&
            areaEmbestida.IntersectsWith(sacerdote->getHitbox())) {

            AplicarDanoASacerdote(danoEmbestida);
            embestidaKusiGolpeoSacerdote = true;
        }
    }

    void actualizarCiclo(int anchoVentana, int altoVentana) {
        if (enPausa || !jugadorVivo || nivelTerminado) return;

        if (timerNotificacionObjetivo > 0) {
            timerNotificacionObjetivo--;
            if (timerNotificacionObjetivo == 0) timerNotificacionEmbestida = FRAMES_NOTIFICACION_EMBESTIDA;
        }
        else if (timerNotificacionEmbestida > 0) {
            timerNotificacionEmbestida--;
        }

        jugador->mover(teclas, nullptr);

        // ?? L?mites del jugador ??????????????????????????????????????
        int limiteArribaP = (NIVEL3_LIMITE_Y_ARRIBA * altoVentana) / MAPA3_ALTO;
        int limiteAbajoP = (NIVEL3_LIMITE_Y_ABAJO * altoVentana) / MAPA3_ALTO;

        int anchoVisJ = jugador->Ancho * 2;
        int altoVisJ = jugador->Alto * 2;

        if (jugador->MundoX < 0) jugador->MundoX = 0;
        if (jugador->MundoX + anchoVisJ > MAPA3_ANCHO)
            jugador->MundoX = MAPA3_ANCHO - anchoVisJ;

        int yMinJ = limiteArribaP - altoVisJ;
        int yMaxJ = limiteAbajoP - altoVisJ;
        if (jugador->MundoY < yMinJ) jugador->MundoY = yMinJ;
        if (jugador->MundoY > yMaxJ) jugador->MundoY = yMaxJ;

        // Acciones de Kusi
        if (jugador->ActualizarDisparo()) {
            DispararHuaraca();
        }

        // En el Nivel 3, la tecla K ya no reproduce el punetazo.
        // Ahora actualiza una embestida en la direccion actual de Kusi.
        jugador->ActualizarEmbestida(
            0,
            MAPA3_ANCHO - anchoVisJ,
            yMinJ,
            yMaxJ
        );

        ActualizarDanoEmbestidaKusi();

        camara->enfocar(jugador->MundoX, anchoVentana, MAPA3_ANCHO);
        camaraOffsetX = camara->getOffsetX();

        // >>> ATAQUE DEFINITIVO DEL SACERDOTE <<<
        if (ataqueDefinitivoActivo) {
            timerAtaqueDefinitivo++;
            if (timerAtaqueDefinitivo >= FRAMES_ATAQUE_DEFINITIVO) {
                ataqueDefinitivoActivo = false;
            }
        }
        else if (sacerdote->Activo && !ataqueDefinitivoRealizado &&
            sacerdote->Vida * 100 <= sacerdote->VidaMax * UMBRAL_ATAQUE_DEFINITIVO_PORCENTAJE) {
            // Se activa UNA SOLA VEZ, cuando el sacerdote esta a punto de
            // morir: el rayo (definitiva.png) cae sobre Kusi si o si,
            // dejandolo a 1 de vida (nunca lo mata, sin importar cuanta
            // vida tenga en ese momento).
            ataqueDefinitivoRealizado = true;
            ataqueDefinitivoActivo = true;
            timerAtaqueDefinitivo = 0;
            if (jugadorVivo) jugador->Vida = 1;
        }
        // >>> FIN ATAQUE DEFINITIVO <<<

        // Sacerdote e invocacion de guardianes
        if (sacerdote->Activo && !ataqueDefinitivoActivo) {
            bool puedeInvocar =
                !invocacionRealizada &&
                sacerdote->Vida * 2 <= sacerdote->VidaMax &&
                !sacerdote->EstaDisparando &&
                !sacerdote->EstaEmbistiendo &&
                !tormentaRayosActiva;

            if (puedeInvocar) {
                InvocarArariwas(anchoVentana, yMinJ, yMaxJ);
            }

            // El jefe descansa y queda protegido mientras sus guardianes viven.
            if (!invocadosActivos) {
                sacerdote->perseguir(jugador->MundoX, jugador->MundoY);
                sacerdote->ActualizarTimerEmbestida(jugador->MundoX);

                if (sacerdote->ConsumirEmbestidaTerminada())
                    sacerdote->IniciarDisparo(jugador->MundoX);

                int altoVisS = sacerdote->Alto * 2;
                int yMinS = limiteArribaP - altoVisS;
                int yMaxS = limiteAbajoP - altoVisS;
                if (sacerdote->MundoY < yMinS) sacerdote->MundoY = yMinS;
                if (sacerdote->MundoY > yMaxS) sacerdote->MundoY = yMaxS;

                if (!tormentaRayosActiva && !sacerdote->EstaEmbistiendo) {
                    sacerdote->ActualizarTimerDisparo(jugador->MundoX);

                    if (sacerdote->ActualizarDisparo()) {
                        if (contadorDisparosMorados < 2) {
                            LanzarPoderMorado();
                            contadorDisparosMorados++;
                        }
                        else {
                            LanzarPoderVerdeDisperso();
                            contadorDisparosMorados = 0;
                            contadorPoderesVerdes++;

                            if (contadorPoderesVerdes >= 2) {
                                contadorPoderesVerdes = 0;
                                IniciarTormentaRayos();
                            }
                        }
                    }
                }

                ActualizarTormentaRayos(anchoVentana, limiteAbajoP);
            }
        }

        ActualizarArariwasInvocados(anchoVentana, altoVentana, yMinJ, yMaxJ);

        // Las llamas se actualizan FUERA del if(sacerdote->Activo)
        // para que sigan anim?ndose despu?s de terminar la embestida
        ActualizarLlamasEmbestida();

        // ?? Proyectiles del Sacerdote ?????????????????????????????????
        int margenDespawn = 100;
        for (int i = 0; i < MAX_PROYECTILES_SACERDOTE; i++) {
            if (proyectilesSacerdote[i] == nullptr || !proyectilesSacerdote[i]->Activo) continue;
            proyectilesSacerdote[i]->mover();

            bool fX = proyectilesSacerdote[i]->MundoX < camaraOffsetX - margenDespawn ||
                proyectilesSacerdote[i]->MundoX > camaraOffsetX + anchoVentana + margenDespawn;
            bool fY = proyectilesSacerdote[i]->MundoY < -margenDespawn ||
                proyectilesSacerdote[i]->MundoY > MAPA3_ALTO + margenDespawn;

            if (fX || fY) { proyectilesSacerdote[i]->Activo = false; continue; }

            if (jugadorVivo && proyectilesSacerdote[i]->getHitbox().IntersectsWith(jugador->getHitbox())) {
                jugador->recibirDano(proyectilesSacerdote[i]->Dano);
                proyectilesSacerdote[i]->Activo = false;
            }
        }

        // ?? Proyectiles de Kusi ???????????????????????????????????????
        for (int i = 0; i < MAX_PROYECTILES_KUSI; i++) {
            if (proyectilesKusi[i] == nullptr || !proyectilesKusi[i]->Activo) continue;
            proyectilesKusi[i]->mover();

            bool fX = proyectilesKusi[i]->MundoX < camaraOffsetX - margenDespawn ||
                proyectilesKusi[i]->MundoX > camaraOffsetX + anchoVentana + margenDespawn;
            bool fY = proyectilesKusi[i]->MundoY < -margenDespawn ||
                proyectilesKusi[i]->MundoY > MAPA3_ALTO + margenDespawn;

            if (fX || fY) { proyectilesKusi[i]->Activo = false; continue; }

            bool proyectilChoco = false;

            for (int j = 0; j < CANTIDAD_LANCEROS_INVOCADOS; j++) {
                if (lancerosInvocados[j] != nullptr &&
                    lancerosInvocados[j]->Activo &&
                    proyectilesKusi[i]->getHitbox().IntersectsWith(
                        lancerosInvocados[j]->getHitbox())) {
                    lancerosInvocados[j]->recibirDano(danoBase + danoComprado);
                    proyectilesKusi[i]->Activo = false;
                    proyectilChoco = true;
                    break;
                }
            }

            if (!proyectilChoco) {
                for (int j = 0; j < CANTIDAD_ARQUEROS_INVOCADOS; j++) {
                    if (arquerosInvocados[j] != nullptr &&
                        arquerosInvocados[j]->Activo &&
                        proyectilesKusi[i]->getHitbox().IntersectsWith(
                            arquerosInvocados[j]->getHitbox())) {
                        arquerosInvocados[j]->recibirDano(danoBase + danoComprado);
                        proyectilesKusi[i]->Activo = false;
                        proyectilChoco = true;
                        break;
                    }
                }
            }

            if (!proyectilChoco && !invocadosActivos && sacerdote->Activo &&
                proyectilesKusi[i]->getHitbox().IntersectsWith(sacerdote->getHitbox())) {
                AplicarDanoASacerdote(danoBase + danoComprado);
                proyectilesKusi[i]->Activo = false;
            }
        }

        // ?? Victoria ?????????????????????????????????????????????????
        if (!sacerdote->Activo) {
            nivelTerminado = true;
            for (int i = 0; i < MAX_PROYECTILES_SACERDOTE; i++)
                if (proyectilesSacerdote[i] != nullptr)
                    proyectilesSacerdote[i]->Activo = false;
            for (int i = 0; i < MAX_PROYECTILES_KUSI; i++)
                if (proyectilesKusi[i] != nullptr)
                    proyectilesKusi[i]->Activo = false;
            for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++)
                if (rayosSacerdote[i] != nullptr)
                    rayosSacerdote[i]->Activo = false;
            // Apagar llamas al derrotar al Sacerdote
            for (int i = 0; i < MAX_LLAMAS_EMBESTIDA; i++)
                if (llamasEmbestida[i] != nullptr)
                    llamasEmbestida[i]->Activo = false;

            invocadosActivos = false;

            for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++)
                if (lancerosInvocados[i] != nullptr)
                    lancerosInvocados[i]->Activo = false;

            for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++)
                if (arquerosInvocados[i] != nullptr)
                    arquerosInvocados[i]->Activo = false;

            for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++)
                if (flechasInvocadas[i] != nullptr)
                    flechasInvocadas[i]->Activo = false;
        }

        if (jugador->Vida <= 0) jugadorVivo = false;
    }

    void CrearProyectilSacerdote(int x, int y, int velX, int velY,
        Image^ spr, int dano, int tamano) {
        int espacio = BuscarEspacioProyectilSacerdote();
        if (espacio == -1) return;
        proyectilesSacerdote[espacio] = gcnew CProyectil(x, y, velX, velY);
        proyectilesSacerdote[espacio]->ConfigurarSprite(spr, 0, 4, 1);
        proyectilesSacerdote[espacio]->ConfigurarTamano(tamano, tamano);
        proyectilesSacerdote[espacio]->Dano = dano;
    }

    void LanzarPoderMorado() {
        int dirX = (jugador->MundoX < sacerdote->MundoX) ? -1 : 1;
        int salidaX = sacerdote->MundoX + sacerdote->Ancho / 2;
        int salidaY = sacerdote->MundoY + sacerdote->Alto / 2;
        CrearProyectilSacerdote(salidaX, salidaY,
            dirX * VELOCIDAD_PROYECTIL, 0,
            spritePoderMorado, sacerdote->Dano, 48);
    }

    void LanzarPoderVerdeDisperso() {
        int dirX = (jugador->MundoX < sacerdote->MundoX) ? -1 : 1;
        int salidaX = sacerdote->MundoX + sacerdote->Ancho / 2;
        int centroY = sacerdote->MundoY + sacerdote->Alto / 2;
        int velH = dirX * VELOCIDAD_PROYECTIL;
        int velD = 3;
        int danoE = sacerdote->Dano + 10;

        CrearProyectilSacerdote(salidaX, centroY - 45, velH, -velD, spritePoderVerde, danoE, 64);
        CrearProyectilSacerdote(salidaX, centroY, velH, 0, spritePoderVerde, danoE, 64);
        CrearProyectilSacerdote(salidaX, centroY + 45, velH, velD, spritePoderVerde, danoE, 64);
    }

    void renderizarEscena(Graphics^ g, int anchoVentana, int altoVentana) {
        g->Clear(Color::Black);

        // 1. Mapa
        mapa->dibujar(g, camaraOffsetX, anchoVentana, altoVentana);

        // 2. Llamas primero (quedan en el suelo, debajo de personajes)
        for (int i = 0; i < MAX_LLAMAS_EMBESTIDA; i++)
            if (llamasEmbestida[i] != nullptr && llamasEmbestida[i]->Activo)
                llamasEmbestida[i]->dibujar(g, camaraOffsetX);

        // 3. Sacerdote encima de las llamas
        sacerdote->dibujar(g, camaraOffsetX);

        // 4. Guardianes invocados
        for (int i = 0; i < CANTIDAD_LANCEROS_INVOCADOS; i++)
            if (lancerosInvocados[i] != nullptr && lancerosInvocados[i]->Activo)
                lancerosInvocados[i]->dibujar(g, camaraOffsetX);

        for (int i = 0; i < CANTIDAD_ARQUEROS_INVOCADOS; i++)
            if (arquerosInvocados[i] != nullptr && arquerosInvocados[i]->Activo)
                arquerosInvocados[i]->dibujar(g, camaraOffsetX);

        for (int i = 0; i < MAX_FLECHAS_INVOCADAS; i++)
            if (flechasInvocadas[i] != nullptr && flechasInvocadas[i]->Activo)
                flechasInvocadas[i]->dibujar(g, camaraOffsetX);

        // 5. Proyectiles del Sacerdote
        for (int i = 0; i < MAX_PROYECTILES_SACERDOTE; i++)
            if (proyectilesSacerdote[i] != nullptr)
                proyectilesSacerdote[i]->dibujar(g, camaraOffsetX);

        // 5. Proyectiles de Kusi
        for (int i = 0; i < MAX_PROYECTILES_KUSI; i++)
            if (proyectilesKusi[i] != nullptr)
                proyectilesKusi[i]->dibujar(g, camaraOffsetX);

        // 6. Kusi encima de todo
        if (jugadorVivo) jugador->dibujar(g, camaraOffsetX);

        // >>> ATAQUE DEFINITIVO DEL SACERDOTE (rayo enorme, encima de todo) <<<
        if (ataqueDefinitivoActivo && spriteDefinitiva != nullptr) {
            // Tamano imposiblemente grande a proposito (mas grande que
            // Kusi): definitiva.png es 624x832 (proporcion 3:4). Se
            // dibuja centrado horizontalmente en Kusi, cayendo desde
            // arriba hasta un poco mas abajo de sus pies.
            int anchoRayo = 700;
            int altoRayo = (int)(anchoRayo * (832.0 / 624.0)); // mantiene la proporcion real de la imagen

            int centroKusiPantallaX = (jugador->MundoX - camaraOffsetX) + jugador->Ancho;
            int piesKusiPantallaY = jugador->MundoY + jugador->Alto * 2;

            int rayoX = centroKusiPantallaX - anchoRayo / 2;
            int rayoY = piesKusiPantallaY - altoRayo + 80; // un poco de overlap con el suelo, como si impactara ahi

            g->DrawImage(spriteDefinitiva, rayoX, rayoY, anchoRayo, altoRayo);
        }
        // >>> FIN ATAQUE DEFINITIVO <<<

        // 7. Rayos encima de todos
        for (int i = 0; i < MAX_RAYOS_SACERDOTE; i++)
            if (rayosSacerdote[i] != nullptr && rayosSacerdote[i]->Activo)
                rayosSacerdote[i]->dibujar(g, camaraOffsetX);

        // 8. HUD
        hud->DibujarEstadisticas(g, jugador->Vida, VIDA_MAX, monedas,
            hojasCoca, infusionesMuna, anchoVentana, altoVentana);

        // Cooldown de la embestida: exclusivo del Nivel 3 (por eso se
        // dibuja aqui y no en CJugador ni en los otros GameManager).
        hud->DibujarCooldownEmbestida(g, jugador->CooldownEmbestida, FRAMES_COOLDOWN_EMBESTIDA_KUSI, anchoVentana, altoVentana);

        // Notificacion de objetivo del nivel: se muestra PRIMERO.
        if (timerNotificacionObjetivo > 0) {
            hud->DibujarNotificacionObjetivo(g, "OBJETIVO: derrota al Willaq Umu, el jefe final", anchoVentana, altoVentana);
        }

        // Notificacion de mejora al entrar al nivel: "tu golpe evoluciono".
        if (timerNotificacionEmbestida > 0) {
            hud->DibujarNotificacionTecla(g, "K", "TU GOLPE EVOLUCIONO: AHORA EMBISTES CON FUEGO", anchoVentana, altoVentana);
        }

        // 9. Victoria
        if (nivelTerminado) {
            float escala = ((float)anchoVentana / PANTALLA_ANCHO +
                (float)altoVentana / PANTALLA_ALTO) / 2.0f;

            SolidBrush^ fondo = gcnew SolidBrush(Color::FromArgb(190, 0, 0, 0));
            g->FillRectangle(fondo, 0, 0, anchoVentana, altoVentana);
            delete fondo;

            Font^ fT = gcnew Font("Arial", 28 * escala, FontStyle::Bold);
            Font^ fM = gcnew Font("Arial", 15 * escala, FontStyle::Regular);

            String^ titulo = "?VICTORIA!";
            String^ mensaje = "Has derrotado al Willaq Umu";
            String^ continuar = "Presiona ENTER para volver al men?";

            float cx = anchoVentana / 2.0f;
            float cy = altoVentana / 2.0f;

            SizeF sT = g->MeasureString(titulo, fT);
            SizeF sM = g->MeasureString(mensaje, fM);
            SizeF sC = g->MeasureString(continuar, fM);

            g->DrawString(titulo, fT, Brushes::Gold, cx - sT.Width / 2, cy - 90 * escala);
            g->DrawString(mensaje, fM, Brushes::White, cx - sM.Width / 2, cy);
            g->DrawString(continuar, fM, Brushes::LightGray, cx - sC.Width / 2, cy + 55 * escala);

            delete fT; delete fM;
        }

        // 10. Pausa
        if (enPausa)
            hud->DibujarPausa(g, jugador->Vida, VIDA_MAX, monedas, hojasCoca,
                infusionesMuna, danoBase, danoComprado,
                "Infiltrate en la Huaca sin ser\nvisto y enfrenta al Willaq Umu.",
                anchoVentana, altoVentana);

        // 11. Derrota
        if (!jugadorVivo)
            hud->DibujarDerrota(g, anchoVentana, altoVentana);
    }

    void ActualizarMousePausa(int x, int y) { hud->ActualizarMouse(x, y); }

    bool ProcesarClickPausa(int clickX, int clickY) {
        if (!enPausa) return false;
        int r = hud->ProcesarClickPausa(clickX, clickY);
        if (r == 1) enPausa = false;
        else if (r == 2) return true;
        return false;
    }

    bool ProcesarClickDerrota(int clickX, int clickY) {
        if (jugadorVivo) return false;
        return hud->ProcesarClickDerrota(clickX, clickY);
    }

    property bool JugadorVivo { bool get() { return jugadorVivo; } }
    property bool EnPausa { bool get() { return enPausa; } }
    property bool NivelTerminado { bool get() { return nivelTerminado; } }
    property int MonedasJugador { int get() { return monedas; } }
    property int VidaJugador { int get() { return jugador->Vida; } }
};