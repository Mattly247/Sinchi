#pragma once
#include "Entidad.h"

using namespace System;
using namespace System::Drawing;

public ref class CRayoSacerdote : public CEntidad {
private:
    int columnaSprite;
    int cantidadColumnas;

    int velocidadCaida;
    int sueloY;

    bool impactando;
    int timerImpacto;

    bool danoAplicado;
    int dano;

    static const int DURACION_IMPACTO = 15;

public:
    CRayoSacerdote(
        int x,
        int suelo,
        int variante,
        Image^ imagenRayos,
        int danoAtaque
    )
        : CEntidad(x, -180, 96, 180) {

        sprite = imagenRayos;

        columnaSprite = variante;
        cantidadColumnas = 6;

        velocidadCaida = 18;
        sueloY = suelo;

        impactando = false;
        timerImpacto = 0;

        danoAplicado = false;
        dano = danoAtaque;
    }

    virtual void mover() override {
        if (!activo) return;

        // El rayo baja desde la parte superior
        if (!impactando) {
            mundoY += velocidadCaida;

            // Al llegar al suelo, queda unos frames impactando
            if (mundoY >= sueloY - alto) {
                mundoY = sueloY - alto;
                impactando = true;
                timerImpacto = 0;
            }
        }
        else {
            timerImpacto++;

            if (timerImpacto >= DURACION_IMPACTO) {
                activo = false;
            }
        }
    }

    virtual void dibujar(
        Graphics^ g,
        int camaraOffsetX
    ) override {

        if (!activo || sprite == nullptr) return;

        int anchoFrame =
            sprite->Width / cantidadColumnas;

        int altoFrame =
            sprite->Height;

        Rectangle origen(
            columnaSprite * anchoFrame,
            0,
            anchoFrame,
            altoFrame
        );

        int pantallaX =
            mundoX - camaraOffsetX;

        Rectangle destino(
            pantallaX,
            mundoY,
            ancho,
            alto
        );

        g->DrawImage(
            sprite,
            destino,
            origen,
            GraphicsUnit::Pixel
        );
    }

    Rectangle getHitboxRayo() {
        // Zona de daño concentrada en la parte inferior
        // y central del impacto.
        return Rectangle(
            mundoX + ancho / 4,
            mundoY + alto / 2,
            ancho / 2,
            alto / 2
        );
    }

    void MarcarDanoAplicado() {
        danoAplicado = true;
    }

    property bool Impactando {
        bool get() {
            return impactando;
        }
    }

    property bool DanoAplicado {
        bool get() {
            return danoAplicado;
        }
    }

    property int Dano {
        int get() {
            return dano;
        }
    }
};