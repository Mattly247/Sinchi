#pragma once
#include "Entidad.h"

public ref class CPersonaje abstract : public CEntidad {
protected:
    int vida;
    int velocidad;
    bool esInmune;
    int timerInmunidad; // Contador para controlar los frames de inmunidad restantes

public:
    // El constructor invoca al constructor de la clase abuelo (CEntidad) mediante la lista de inicializacion
    CPersonaje(int x, int y, int ancho, int alto, int vida, int velocidad)
        : CEntidad(x, y, ancho, alto) {
        this->vida = vida;
        this->velocidad = velocidad;
        this->esInmune = false;
        this->timerInmunidad = 0;
    }

    // Metodo virtual puro: obliga a Jugador y Hermana a definir como reaccionan al dano
    virtual void recibirDano(int cantidad) = 0;

    // Propiedades (Getters y Setters administrados) para interactuar con otras clases
    property int Vida {
        int get() { return vida; }
        void set(int value) { vida = value; }
    }

    property int Velocidad {
        int get() { return velocidad; }
        void set(int value) { velocidad = value; }
    }

    property bool EsInmune {
        bool get() { return esInmune; }
        void set(bool value) { esInmune = value; }
    }

    property int TimerInmunidad {
        int get() { return timerInmunidad; }
        void set(int value) { timerInmunidad = value; }
    }
};