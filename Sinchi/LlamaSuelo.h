#pragma once
using namespace System;
using namespace System::Drawing;
public ref class CLlamaSuelo {
private:
    int mundoX;
    int mundoY;
    int anchoDibujo;
    int altoDibujo;
    int frameActual;
    int timerAnimacion;
    int tiempoVida;
    bool activo;
    Image^ sprite;
    static const int COLUMNAS_SPRITE = 6;
    static const int FRAMES_POR_IMAGEN = 4;
public:
    CLlamaSuelo(
        int x,
        int y,
        Image^ imagen
    ) {
        mundoX = x;
        mundoY = y;
        sprite = imagen;
        // Tamaño visual de cada llama.
        anchoDibujo = 150;
        altoDibujo = 100;
        frameActual = 0;
        timerAnimacion = 0;
        // 90 frames equivale aproximadamente
        // a 1.5 segundos a 60 FPS.
        tiempoVida = 90;
        activo = true;
    }
    void actualizar() {
        if (!activo) {
            return;
        }
        timerAnimacion++;
        if (timerAnimacion >= FRAMES_POR_IMAGEN) {
            timerAnimacion = 0;
            frameActual++;
            if (frameActual >= COLUMNAS_SPRITE) {
                frameActual = 0;
            }
        }
        tiempoVida--;
        if (tiempoVida <= 0) {
            activo = false;
        }
    }
    void dibujar(
        Graphics^ g,
        int camaraOffsetX
    ) {
        if (!activo || sprite == nullptr) {
            return;
        }
        int anchoFrame =
            sprite->Width / COLUMNAS_SPRITE;
        int altoFrame =
            sprite->Height;
        Rectangle origen(
            frameActual * anchoFrame,
            0,
            anchoFrame,
            altoFrame
        );
        Rectangle destino(
            mundoX - camaraOffsetX,
            mundoY,
            anchoDibujo,
            altoDibujo
        );
        g->DrawImage(
            sprite,
            destino,
            origen,
            GraphicsUnit::Pixel
        );
    }
    Rectangle getHitbox() {
        // La colisión se concentra en la parte
        // inferior de la llama.
        return Rectangle(
            mundoX + anchoDibujo / 6,
            mundoY + altoDibujo / 2,
            anchoDibujo * 2 / 3,
            altoDibujo / 2
        );
    }
    property bool Activo{
        bool get() {
            return activo;
        }
        void set(bool valor) {
            activo = valor;
        }
    }
};