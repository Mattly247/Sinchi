#pragma once
#include "Constantes.h"
#include "Recursos.h"
#include "Jugador.h"
#include "Camara.h"
#include "HUD.h"
#include "Proyectil.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

// ============================================================
//  CNivelBase
//  Clase base abstracta de los 3 niveles (CGameManager,
//  CGameManager2 y CGameManager3). Reune lo que antes estaba
//  repetido en los tres: el estado de Kusi (vida, monedas, coca,
//  muna, mejoras), el teclado, la pausa, la pantalla de derrota y
//  las propiedades que lee MyForm.
//  Cada nivel solo implementa lo propio: actualizarCiclo,
//  renderizarEscena y registrarTeclaAbajo (polimorfismo).
// ============================================================
public ref class CNivelBase abstract
{
protected:
    CJugador^ jugador;
    CCamara^ camara;
    CHud^ hud;
    Image^ spritePiedraKusi; // piedra de la huaraca

    array<bool>^ teclas;
    int  camaraOffsetX;
    bool enPausa;
    bool jugadorVivo;
    bool nivelTerminado;

    // Notificacion de objetivo al empezar el nivel.
    int timerNotificacionObjetivo;
    static const int FRAMES_NOTIFICACION_OBJETIVO = 240; // ~4 segundos a 60 FPS

    // Inventario y mejoras de Kusi (pasan de un nivel al siguiente)
    int monedas;
    int hojasCoca;       // tecla C
    int infusionesMuna;  // tecla V, +30 de vida
    int danoBase;        // dano base de la huaraca
    int danoComprado;    // dano extra comprado en la tienda

    // Teclas C (hoja de coca) y V (infusion de muna): iguales en los 3 niveles.
    void UsarConsumibles(int keyCode) {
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
    }

    // Sprites de Kusi que usan los 3 niveles y la piedra de la huaraca.
    // Cada uno se carga por separado: si falta un archivo, los demas
    // se cargan igual (CJugador ya valida sprite == nullptr al dibujar).
    void CargarSpritesKusi() {
        try { jugador->SpriteCaminar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\walk_kusi.png"); } catch (...) {}
        try { jugador->SpriteCorrer = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\run_kusi.png"); } catch (...) {}
        try { jugador->SpriteSaltar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\jump_kusi.png"); } catch (...) {}
        try { jugador->SpriteDisparar = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\shoot.png"); } catch (...) {}
        try { spritePiedraKusi = CRecursos::Imagen("Imagenes\\Sprites\\kusi\\piedra_kusi.png"); }
        catch (...) { spritePiedraKusi = nullptr; }
    }

    // Direccion de la piedra segun la fila del sprite de Kusi
    // (0 arriba, 1 izquierda, 2 abajo, 3 derecha).
    static Direccion DireccionSegunFila(int fila) {
        switch (fila) {
        case 0: return Direccion::Arriba;
        case 1: return Direccion::Izquierda;
        case 3: return Direccion::Derecha;
        default: return Direccion::Abajo;
        }
    }

    // Huaraca: lanza una piedra en el primer espacio libre del arreglo.
    // Si todos estan ocupados, el disparo se ignora hasta que se libere uno.
    void LanzarPiedra(array<CProyectil^>^ piedras) {
        Direccion direccion = DireccionSegunFila(jugador->IndexFila);
        for (int i = 0; i < piedras->Length; i++) {
            if (piedras[i] == nullptr || !piedras[i]->Activo) {
                piedras[i] = gcnew CProyectil(jugador->MundoX, jugador->MundoY, direccion);
                // piedra_kusi.png: 1 frame, 16x16 logico (32x32 en pantalla)
                piedras[i]->ConfigurarSprite(spritePiedraKusi, 0, 1, 1);
                piedras[i]->ConfigurarTamano(16, 16);
                return;
            }
        }
    }

public:
    // ---- Lo que cada nivel implementa a su manera ----
    virtual void actualizarCiclo(int anchoVentana, int altoVentana) abstract;
    virtual void renderizarEscena(Graphics^ g, int anchoVentana, int altoVentana) abstract;
    virtual void registrarTeclaAbajo(int keyCode) abstract;

    virtual void ActualizarMousePausa(int x, int y) {
        hud->ActualizarMouse(x, y);
    }

    // ---- Comun a los 3 niveles ----
    void registrarTeclaArriba(int keyCode) {
        if (keyCode >= 0 && keyCode < 256) teclas[keyCode] = false;
    }

    // Click en la pausa. Devuelve true si fue "Salir al menu"
    // (MyForm decide que hacer).
    bool ProcesarClickPausa(int clickX, int clickY) {
        if (!enPausa) return false;
        int resultado = hud->ProcesarClickPausa(clickX, clickY);
        if (resultado == 1) enPausa = false; // Reanudar
        else if (resultado == 2) return true; // Salir al menu
        return false;
    }

    // Click en la pantalla de derrota. Devuelve true si fue "Reiniciar Nivel".
    bool ProcesarClickDerrota(int clickX, int clickY) {
        if (jugadorVivo) return false;
        return hud->ProcesarClickDerrota(clickX, clickY);
    }

    // Recibe lo que Kusi tenia en el nivel anterior, para que no pierda
    // lo que ya desbloqueo o compro al pasar de nivel o al reiniciarlo.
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

    property bool JugadorVivo { bool get() { return jugadorVivo; } }
    property bool NivelTerminado { bool get() { return nivelTerminado; } }
    property bool EnPausa { bool get() { return enPausa; } }
    property bool TieneHuaracaJugador { bool get() { return jugador->TieneHuaraca; } }
    property bool TieneGolpeJugador { bool get() { return jugador->TieneGolpe; } }
    property int DanoCompradoJugador { int get() { return danoComprado; } }
    property int MonedasJugador { int get() { return monedas; } }
    property int VidaJugador { int get() { return jugador->Vida; } }
    property int HojasCocaJugador { int get() { return hojasCoca; } }
    property int InfusionesMunaJugador { int get() { return infusionesMuna; } }
};
