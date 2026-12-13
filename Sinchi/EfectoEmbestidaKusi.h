#pragma once

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;

public ref class CEfectoEmbestidaKusi {
private:
    Image^ sprite;

    bool activo;
    int frameActual;
    int timerAnimacion;

    static const int COLUMNAS_SPRITE = 5;
    static const int FRAMES_POR_IMAGEN = 2;

    int tamanoVisual;
    int separacionDelante;

public:
    CEfectoEmbestidaKusi() {
        sprite = nullptr;
        activo = false;
        frameActual = 0;
        timerAnimacion = 0;

        // Tamano con el que se dibuja el remolino en pantalla.
        tamanoVisual = 250;

        // Desplaza ligeramente el efecto hacia la parte delantera
        // de Kusi segun la direccion de la embestida.
        separacionDelante = 30;
    }

    void ConfigurarSprite(Image^ imagen) {
        sprite = imagen;
    }

    void Iniciar() {
        activo = true;
        frameActual = 0;
        timerAnimacion = 0;
    }

    void actualizar() {
        if (!activo) return;

        timerAnimacion++;

        if (timerAnimacion >= FRAMES_POR_IMAGEN) {
            timerAnimacion = 0;

            // La secuencia crece desde el remolino pequeno hasta
            // el mas grande. Se conserva el ultimo cuadro mientras
            // la embestida siga activa.
            if (frameActual < COLUMNAS_SPRITE - 1) {
                frameActual++;
            }
        }
    }

    void Detener() {
        activo = false;
        frameActual = 0;
        timerAnimacion = 0;
    }

    void dibujar(
        Graphics^ g,
        int mundoX,
        int mundoY,
        int camaraOffsetX,
        int anchoLogicoJugador,
        int altoLogicoJugador,
        int direccionFila
    ) {
        if (!activo || sprite == nullptr) return;

        int anchoFrame = sprite->Width / COLUMNAS_SPRITE;
        int altoFrame = sprite->Height;

        int frameSeguro = frameActual;
        if (frameSeguro < 0) frameSeguro = 0;
        if (frameSeguro >= COLUMNAS_SPRITE) {
            frameSeguro = COLUMNAS_SPRITE - 1;
        }

        Rectangle origen(
            frameSeguro * anchoFrame,
            0,
            anchoFrame,
            altoFrame
        );

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        // Los personajes se dibujan al doble de su tamano logico.
        int centroX = pantallaX + anchoLogicoJugador;
        int centroY = pantallaY + altoLogicoJugador;

        // 0=Arriba, 1=Izquierda, 2=Abajo, 3=Derecha.
        // El efecto se coloca ligeramente por delante del movimiento.
        switch (direccionFila) {
        case 0: centroY -= separacionDelante; break;
        case 1: centroX -= separacionDelante; break;
        case 2: centroY += separacionDelante; break;
        case 3: centroX += separacionDelante; break;
        default: break;
        }

        Rectangle destino(
            centroX - tamanoVisual / 2,
            centroY - tamanoVisual / 2,
            tamanoVisual,
            tamanoVisual
        );

        InterpolationMode modoAnterior = g->InterpolationMode;
        g->InterpolationMode = InterpolationMode::HighQualityBicubic;

        g->DrawImage(
            sprite,
            destino,
            origen,
            GraphicsUnit::Pixel
        );

        g->InterpolationMode = modoAnterior;
    }

    property bool Activo {
        bool get() { return activo; }
    }

    property int TamanoVisual {
        int get() { return tamanoVisual; }
        void set(int valor) {
            if (valor > 0) tamanoVisual = valor;
        }
    }
};