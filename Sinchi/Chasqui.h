#pragma once
#include "Enemigo.h"
#include "Jugador.h"
#include "MapaNivel1.h"
using namespace System;
using namespace System::Drawing;

public ref class CChasqui : public CEnemigo {
private:
    int timerAnimacion;
    bool corriendo; // true mientras esta persiguiendo activamente

    // Desplazamiento vertical fijo que este Chasqui mantiene respecto a
    // la posicion de Kusi. Persigue (jugadorY + offsetY) en vez de
    // jugadorY directo, asi cada uno de los 3 Chasquis se mantiene a su
    // propia altura relativa y nunca terminan juntandose en el mismo
    // punto exacto. Se define al crear el Chasqui, ver GameManager.h.
    //
    // PARA TANTEAR: cambia el offsetY al crear cada CChasqui en
    // GameManager.h (CrearChasquis()). Ejemplo: -100 = se mantiene
    // 100px arriba de Kusi; +100 = se mantiene 100px abajo.
    int offsetY;

    // Sincroniza el salto visual con el de Kusi (mismo desplazamiento Y)
    bool estaSaltando;
    int  desplazamientoSaltoY;
    float velocidadSaltoY;
    // run_chasqui.png  -> 4 filas x 9 columnas, 64x64
    // jump_chasqui.png -> 1 fila  x 5 columnas, 64x64
    Image^ spriteCorrer;
    Image^ spriteSaltar;

    static const int COLS_CORRER = 8;
    static const int COLS_SALTAR = 5;

public:
    CChasqui(int x, int y, int offsetY)
        : CEnemigo(x, y, SPRITE_ANCHO, SPRITE_ALTO, DANO_CHASQUI, VELOCIDAD_CHASQUI) {

        this->timerAnimacion = 0;
        this->corriendo = true; // el chasqui siempre usa el sprite de correr (run_chasqui)
        this->offsetY = offsetY;
        this->estaSaltando = false;
        this->velocidadSaltoY = 0.0f;
        this->desplazamientoSaltoY = 0;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CORRER;

        this->spriteCorrer = nullptr;
        this->spriteSaltar = nullptr;
    }

    // El Chasqui ya no patrulla: siempre persigue directamente a Kusi.
    virtual void patrullar() override {
        // Sin uso: se mantiene vacio para cumplir con el metodo virtual puro de CEnemigo.
    }

    // El Chasqui persigue (objetivoX, objetivoY + offsetY) en ambos ejes
    // a la vez, en linea diagonal directa. El offsetY evita que los 3
    // Chasquis converjan en el mismo punto exacto.
    virtual void perseguir(int objetivoX, int objetivoY) override {
        // Método obligatorio por herencia.
        // Sin mapa, solo persigue normal.
        perseguirConMapa(objetivoX, objetivoY, nullptr);
    }

    void perseguirConMapa(int objetivoX, int objetivoY, MapaNivel1^ mapaActual) {
        int objetivoYConOffset = objetivoY + offsetY;

        int dx = objetivoX - mundoX;
        int dy = objetivoYConOffset - mundoY;

        if (Math::Abs(dx) >= Math::Abs(dy)) {
            indexFila = (dx > 0) ? 3 : 1;
        }
        else {
            indexFila = (dy > 0) ? 2 : 0;
        }

        int movX = 0;
        int movY = 0;

        if (Math::Abs(dx) > velocidad) {
            movX = (dx > 0) ? velocidad : -velocidad;
        }

        if (Math::Abs(dy) > velocidad) {
            movY = (dy > 0) ? velocidad : -velocidad;
        }

        // -------------------------
        // EJE X
        // -------------------------
        int nuevoX = mundoX + movX;
        bool dentroMapaX = (nuevoX >= 0 && nuevoX + ancho <= MAPA_ANCHO);
        bool bloqueadoX = false;

        if (dentroMapaX && mapaActual != nullptr && !estaSaltando) {
            Rectangle cajaX(nuevoX, mundoY, ancho, alto);

            if (mapaActual->hayColisionConBloqueoDuro(cajaX)) {
                bloqueadoX = true;
                // NO salta, porque es llama, casa, templo, arco, montaña, etc.
            }
            else if (mapaActual->hayColisionConZonaSalto(cajaX) && !estaSaltando) {
                bloqueadoX = true;
                iniciarSalto(); // Solo salta si es grieta o agujero
            }
        }

        // Si está saltando, puede pasar por encima de la restricción
        if (dentroMapaX && (!bloqueadoX || estaSaltando)) {
            mundoX = nuevoX;
        }

        // -------------------------
        // EJE Y
        // -------------------------
        int nuevoY = mundoY + movY;
        bool dentroMapaY = (nuevoY >= 0 && nuevoY + alto <= MAPA_ALTO);
        bool bloqueadoY = false;

        if (dentroMapaY && mapaActual != nullptr && !estaSaltando) {
            Rectangle cajaY(mundoX, nuevoY, ancho, alto);

            if (mapaActual->hayColisionConBloqueoDuro(cajaY)) {
                bloqueadoY = true;
                // NO salta, porque es llama, casa, templo, arco, montaña, etc.
            }
            else if (mapaActual->hayColisionConZonaSalto(cajaY) && !estaSaltando) {
                bloqueadoY = true;
                iniciarSalto(); // Solo salta si es grieta o agujero
            }
        }

        if (dentroMapaY && (!bloqueadoY || estaSaltando)) {
            mundoY = nuevoY;
        }

        animar();
    }
    void iniciarSalto() {
        if (!estaSaltando) {
            estaSaltando = true;
            velocidadSaltoY = -12.0f;
            desplazamientoSaltoY = 0;
            maxColumnas = COLS_SALTAR;
            indexColumna = 0;
        }
    }

    void actualizarSalto() {
        if (estaSaltando) {
            desplazamientoSaltoY += (int)velocidadSaltoY;
            velocidadSaltoY += 0.8f;

            if (desplazamientoSaltoY >= 0) {
                desplazamientoSaltoY = 0;
                velocidadSaltoY = 0.0f;
                estaSaltando = false;
                maxColumnas = COLS_CORRER;
            }
        }
    }
    // Se llama cada frame desde el GameManager, pasandole el jugador
    // completo (no solo sus coordenadas) para poder sincronizar el salto.
    void actualizarIA(CJugador^ jugador, MapaNivel1^ mapaActual) {
        // Primero actualiza su propio salto
        actualizarSalto();

        // Luego persigue a Kusi respetando las zonas bloqueadas
        perseguirConMapa(jugador->MundoX, jugador->MundoY, mapaActual);

        maxColumnas = estaSaltando ? COLS_SALTAR : COLS_CORRER;
    }

    virtual void mover() override {
        // La logica real esta en actualizarIA(), llamada desde el GameManager
    }

    void animar() {
        int velocidadAnim = estaSaltando ? 5 : 4;
        timerAnimacion++;
        if (timerAnimacion >= velocidadAnim) {
            indexColumna = (indexColumna + 1) % maxColumnas;
            timerAnimacion = 0;
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        Image^ spriteActivo = estaSaltando ? spriteSaltar : spriteCorrer;
        int columnasSprite = estaSaltando ? COLS_SALTAR : COLS_CORRER;

        if (spriteActivo == nullptr) return;
        if (indexColumna >= columnasSprite) indexColumna = 0;

        int sourceX = indexColumna * ancho;
        int sourceY = indexFila * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY + desplazamientoSaltoY;

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    property Image^ SpriteCorrer { void set(Image^ value) { spriteCorrer = value; } }
    property Image^ SpriteSaltar { void set(Image^ value) { spriteSaltar = value; } }
};