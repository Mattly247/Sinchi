#pragma once
#include "Personaje.h"
#include "Jugador.h"

using namespace System;
using namespace System::Drawing;

public ref class CHermana : public CPersonaje {
private:
    int timerAnimacion;
    bool corriendo;

    // Sincroniza el salto visual con el de Kusi (mismo desplazamiento Y)
    bool estaSaltando;
    int  desplazamientoSaltoY;

    // walk_hermana.png -> 4 filas x 9 columnas, 64x64
    // run_hermana.png  -> 4 filas x 8 columnas, 64x64
    // jump_hermana.png -> 1 fila  x 5 columnas, 64x64
    Image^ spriteCaminar;
    Image^ spriteCorrer;
    Image^ spriteSaltar;

    static const int COLS_CAMINAR = 9;
    static const int COLS_CORRER = 8;
    static const int COLS_SALTAR = 5;

    // ========================================================
    //  HISTORIAL DE POSICIONES DE KUSI (arreglo circular fijo)
    //  En vez de una List<> que crece y achica, usamos un arreglo
    //  de tamano fijo donde vamos escribiendo en circulo: cuando
    //  llegamos a la ultima posicion, volvemos a la primera.
    //
    //  indiceEscritura = donde se guarda la posicion NUEVA de Kusi
    //  cantidadGuardada = cuantas posiciones ya se llenaron (hasta
    //                     llegar al tamano del arreglo, se queda fijo)
    //
    //  Para leer la posicion "vieja" (la de hace RETRASO_HERMANA
    //  frames), simplemente se calcula que indice del arreglo le
    //  corresponde, usando el operador modulo (%) para dar la
    //  vuelta cuando el indice se pasa del tamano del arreglo.
    // ========================================================
    static const int TAMANO_HISTORIAL = RETRASO_HERMANA + 1;
    array<int>^ historialX;
    array<int>^ historialY;
    int indiceEscritura;
    int cantidadGuardada;

public:
    CHermana(int x, int y)
        : CPersonaje(x, y, SPRITE_ANCHO, SPRITE_ALTO, VIDA_MAX, VELOCIDAD_HERMANA) {

        this->timerAnimacion = 0;
        this->corriendo = false;
        this->estaSaltando = false;
        this->desplazamientoSaltoY = 0;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;
        this->spriteCorrer = nullptr;
        this->spriteSaltar = nullptr;

        this->historialX = gcnew array<int>(TAMANO_HISTORIAL);
        this->historialY = gcnew array<int>(TAMANO_HISTORIAL);
        this->indiceEscritura = 0;
        this->cantidadGuardada = 0;
    }

    // Se llama cada frame desde el GameManager, pasandole el estado actual de Kusi
    void actualizar(CJugador^ jugador) {
        // Guardamos la posicion actual de Kusi en la posicion de escritura del arreglo
        historialX[indiceEscritura] = jugador->MundoX;
        historialY[indiceEscritura] = jugador->MundoY;

        // Avanzamos el indice de escritura en circulo (vuelve a 0 al llegar al final)
        indiceEscritura = (indiceEscritura + 1) % TAMANO_HISTORIAL;
        if (cantidadGuardada < TAMANO_HISTORIAL) cantidadGuardada++;

        // Si aun no se llena todo el historial, la hermana no se mueve todavia
        if (cantidadGuardada < TAMANO_HISTORIAL) return;

        // La posicion "vieja" (de hace RETRASO_HERMANA frames) es la que esta
        // justo en el indice de escritura actual, porque el arreglo es circular:
        // el dato mas antiguo siempre queda donde se va a escribir el siguiente.
        int indiceLectura = indiceEscritura;
        int objetivoX = historialX[indiceLectura];
        int objetivoY = historialY[indiceLectura];

        int dx = objetivoX - mundoX;
        int dy = objetivoY - mundoY;

        corriendo = jugador->Corriendo;
        int velocidadActual = corriendo ? VELOCIDAD_CORRER_HERMANA : VELOCIDAD_HERMANA;

        Direccion direccionActual = Direccion::Ninguna;

        if (Math::Abs(dx) > velocidadActual || Math::Abs(dy) > velocidadActual) {
            if (Math::Abs(dx) > Math::Abs(dy)) {
                direccionActual = (dx > 0) ? Direccion::Derecha : Direccion::Izquierda;
            }
            else {
                direccionActual = (dy > 0) ? Direccion::Abajo : Direccion::Arriba;
            }
        }

        switch (direccionActual) {
        case Direccion::Abajo:     indexFila = 2; break;
        case Direccion::Izquierda: indexFila = 1; break;
        case Direccion::Derecha:   indexFila = 3; break;
        case Direccion::Arriba:    indexFila = 0; break;
        case Direccion::Ninguna:   break;
        }

        // Mover hacia el objetivo respetando los limites del mapa
        if (direccionActual == Direccion::Derecha) {
            if (mundoX + velocidadActual + ancho <= MAPA_ANCHO) mundoX += velocidadActual;
        }
        else if (direccionActual == Direccion::Izquierda) {
            if (mundoX - velocidadActual >= 0) mundoX -= velocidadActual;
        }
        else if (direccionActual == Direccion::Abajo) {
            if (mundoY + velocidadActual + alto <= MAPA_ALTO) mundoY += velocidadActual;
        }
        else if (direccionActual == Direccion::Arriba) {
            if (mundoY - velocidadActual >= 0) mundoY -= velocidadActual;
        }

        // --- SALTO SINCRONIZADO CON KUSI ---
        estaSaltando = jugador->EstaSaltando;
        desplazamientoSaltoY = jugador->DesplazamientoSaltoY;

        if (estaSaltando) {
            maxColumnas = COLS_SALTAR;
        }
        else {
            maxColumnas = corriendo ? COLS_CORRER : COLS_CAMINAR;
        }

        // --- ANIMACION ---
        if (direccionActual != Direccion::Ninguna || estaSaltando) {
            timerAnimacion++;
            int velocidadAnim = estaSaltando ? 5 : 2;
            if (timerAnimacion >= velocidadAnim) {
                indexColumna = (indexColumna + 1) % maxColumnas;
                timerAnimacion = 0;
            }
        }
        else {
            indexColumna = 0;
        }

        if (esInmune) {
            timerInmunidad--;
            if (timerInmunidad <= 0) esInmune = false;
        }
    }

    // Cumple con la firma virtual pura de CEntidad (la logica real va en actualizar())
    virtual void mover() override {}

    virtual void recibirDano(int cantidad) override {
        if (!esInmune) {
            vida -= cantidad;
            if (vida < 0) vida = 0;
            esInmune = true;
            timerInmunidad = FRAMES_INMUNIDAD;
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        Image^ spriteActivo;
        int columnasSprite;

        if (estaSaltando) {
            spriteActivo = spriteSaltar;
            columnasSprite = COLS_SALTAR;
        }
        else if (corriendo) {
            spriteActivo = spriteCorrer;
            columnasSprite = COLS_CORRER;
        }
        else {
            spriteActivo = spriteCaminar;
            columnasSprite = COLS_CAMINAR;
        }

        if (spriteActivo == nullptr) return;
        if (indexColumna >= columnasSprite) indexColumna = 0;
        if (esInmune && (timerInmunidad % 4 < 2)) return;

        int sourceX = indexColumna * ancho;
        int sourceY = indexFila * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY + desplazamientoSaltoY;

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    property Image^ SpriteCaminar{ void set(Image ^ value) { spriteCaminar = value; } }
    property Image^ SpriteCorrer{ void set(Image ^ value) { spriteCorrer = value; } }
    property Image^ SpriteSaltar{ void set(Image ^ value) { spriteSaltar = value; } }
};