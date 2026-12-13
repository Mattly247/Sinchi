#pragma once
#include "Constantes.h"

using namespace System::Drawing;

public ref class CMapa abstract {
protected:
    int ancho;          // Ancho absoluto del mapa (ej. 60000px)
    int alto;            // Alto absoluto del mapa (ej. 900px)
    Image^ background;   // Imagen PNG que servira de fondo

public:
    CMapa(int ancho, int alto) {
        this->ancho = ancho;
        this->alto = alto;
        this->background = nullptr;
    }

    // Metodos virtuales puros: obligan a las clases hijas a definir su comportamiento
    virtual void generarEscenario() = 0;
    virtual void dibujar(Graphics^ g, int camaraOffsetX, int anchoVentana, int altoVentana) = 0;

    property int Ancho {
        int get() { return ancho; }
        void set(int value) { ancho = value; }
    }

    property int Alto {
        int get() { return alto; }
        void set(int value) { alto = value; }
    }

    property Image^ Background {
        Image^ get() { return background; }
        void set(Image^ value) { background = value; }
    }
};