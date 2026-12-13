#pragma once
#include "Entidad.h"

public ref class CEnemigo abstract : public CEntidad {
protected:
    int dano;
    int velocidad;

public:
    CEnemigo(int x, int y, int ancho, int alto, int dano, int velocidad)
        : CEntidad(x, y, ancho, alto) {
        this->dano = dano;
        this->velocidad = velocidad;
    }

    // Metodos virtuales puros: cada enemigo define su propia logica.
    virtual void patrullar() = 0;
    virtual void perseguir(int objetivoX, int objetivoY) = 0;

    property int Dano{
        int get() { return dano; }
        void set(int value) { dano = value; }
    }

        property int Velocidad{
            int get() { return velocidad; }
            void set(int value) { velocidad = value; }
    }
};