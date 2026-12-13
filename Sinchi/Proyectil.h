#pragma once
#include "Entidad.h"

using namespace System;
using namespace System::Drawing;

// ============================================================
//  CProyectil
//  La piedra que lanza la huaraca. Viaja en linea recta en la
//  direccion en la que Kusi estaba mirando al terminar su
//  animacion de lanzamiento (shoot.png, ver Jugador.h), hasta
//  que sale del rango visible (el GameManager la desactiva con
//  Activo = false).
//
//  Por defecto (sin ConfigurarSprite) se dibuja como una forma
//  simple (circulo oscuro) — asi funcionan las piedras de Kusi en
//  el Nivel 1, 2 y 3. Si se llama a ConfigurarSprite(), en vez del
//  circulo se dibuja un sprite animado (ej: llamas.png del
//  Sacerdote), cicla sus columnas mientras vuela, usando SIEMPRE
//  la fila indicada.
// ============================================================
public ref class CProyectil : public CEntidad {
private:
    int velocidadX;
    int velocidadY;

    Image^ sprite;
    int filaSprite;
    int columnasSprite;
    int filasSprite;
    int indexColumnaSprite;
    int timerAnimacionSprite;

    int dano;

    void InicializarProyectil() {
        sprite = nullptr;

        filaSprite = 0;
        columnasSprite = 1;
        filasSprite = 1;

        indexColumnaSprite = 0;
        timerAnimacionSprite = 0;

        dano = 10;
    }

public:
    // direccion determina hacia donde vuela la piedra.
    CProyectil(int x, int y, Direccion direccion)
        : CEntidad(x, y, 32, 32) {

        InicializarProyectil();

        switch (direccion) {
        case Direccion::Arriba:
            velocidadX = 0;
            velocidadY = -VELOCIDAD_PROYECTIL;
            break;

        case Direccion::Izquierda:
            velocidadX = -VELOCIDAD_PROYECTIL;
            velocidadY = 0;
            break;

        case Direccion::Abajo:
            velocidadX = 0;
            velocidadY = VELOCIDAD_PROYECTIL;
            break;

        case Direccion::Derecha:
        default:
            velocidadX = VELOCIDAD_PROYECTIL;
            velocidadY = 0;
            break;
        }
    }
    CProyectil(
        int x,
        int y,
        int velocidadPersonalizadaX,
        int velocidadPersonalizadaY
    )
        : CEntidad(x, y, 32, 32) {

        InicializarProyectil();

        velocidadX = velocidadPersonalizadaX;
        velocidadY = velocidadPersonalizadaY;
    }
    // Activa el modo "sprite animado" para este proyectil. fila y columnas
    // son las coordenadas dentro del spritesheet (ej: llamas.png, 4
    // columnas x 6 filas: fila=0 para la primera fila, fila=4 para la
    // quinta, etc). Cuando se llama esto, dibujar() deja de dibujar el
    // circulo y usa este sprite en su lugar. Nota: el ANCHO/ALTO logico
    // de la entidad NO cambia (sigue siendo 32x32, ver constructor); el
    // recorte del sprite usa el tamano real de cada frame (sourceAncho x
    // sourceAlto), que puede ser distinto al tamano de dibujo en pantalla.
    void ConfigurarSprite(
        Image^ img,
        int fila,
        int columnas,
        int filas
    ) {
        sprite = img;
        filaSprite = fila;
        columnasSprite = columnas;
        filasSprite = filas;

        indexColumnaSprite = 0;
        timerAnimacionSprite = 0;
    }
    void ConfigurarTamano(int nuevoAncho, int nuevoAlto) {
        ancho = nuevoAncho;
        alto = nuevoAlto;
    }
    virtual void mover() override {
        mundoX += velocidadX;
        mundoY += velocidadY;

        if (sprite != nullptr) {
            timerAnimacionSprite++;
            if (timerAnimacionSprite >= 4) {
                indexColumnaSprite = (indexColumnaSprite + 1) % columnasSprite;
                timerAnimacionSprite = 0;
            }
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (!activo) return;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;
        Rectangle destino(pantallaX, pantallaY, ancho * 2, alto * 2);

        if (sprite != nullptr) {
            int sourceAncho =
                sprite->Width / columnasSprite;

            int sourceAlto =
                sprite->Height / filasSprite;

            Rectangle corteSource(
                indexColumnaSprite * sourceAncho,
                filaSprite * sourceAlto,
                sourceAncho,
                sourceAlto
            );

            g->DrawImage(
                sprite,
                destino,
                corteSource,
                GraphicsUnit::Pixel
            );

            return;
        }

        // Piedra simple: circulo oscuro con borde, mientras no exista sprite propio.
        SolidBrush^ brPiedra = gcnew SolidBrush(Color::FromArgb(255, 120, 100, 80));
        g->FillEllipse(brPiedra, destino);
        delete brPiedra;

        Pen^ penBorde = gcnew Pen(Color::FromArgb(255, 70, 55, 40), 2);
        g->DrawEllipse(penBorde, destino);
        delete penBorde;
    }
    property int Dano {
        int get() {
            return dano;
        }

        void set(int value) {
            dano = value;
        }
    }
};