#pragma once
#include "Constantes.h"

public ref class CCamara {
private:
    int camaraOffsetX; // Desplazamiento horizontal absoluto dentro del MAPA_ANCHO

public:
    CCamara() {
        this->camaraOffsetX = 0;
    }

    // anchoVentanaReal = this->ClientSize.Width del Form (cambia segun el monitor / si esta maximizado)
    void enfocar(int jugadorX, int anchoVentanaReal) {
        camaraOffsetX = jugadorX - (anchoVentanaReal / 3);

        // RESTRICCION 1: No pasar del borde izquierdo absoluto del mapa
        if (camaraOffsetX < 0) {
            camaraOffsetX = 0;
        }

        // RESTRICCION 2: No pasar del borde derecho absoluto del mapa
        if (camaraOffsetX > MAPA_ANCHO - anchoVentanaReal) {
            camaraOffsetX = MAPA_ANCHO - anchoVentanaReal;
        }

        // Si la ventana es mas ancha que el mapa (caso extremo), evita offset negativo
        if (camaraOffsetX < 0) camaraOffsetX = 0;
    }

    // Sobrecarga generica: recibe el ancho del mapa como parametro en vez de
    // usar el MAPA_ANCHO global (60000, del Nivel 1). Se agrega para poder
    // reutilizar esta misma camara en el Nivel 2 (5803px) u otros niveles
    // futuros, sin tocar el comportamiento de enfocar() de arriba, que el
    // Nivel 1 sigue usando exactamente igual que antes.
    void enfocar(int jugadorX, int anchoVentanaReal, int anchoMapa) {
        camaraOffsetX = jugadorX - (anchoVentanaReal / 3);

        if (camaraOffsetX < 0) {
            camaraOffsetX = 0;
        }

        if (camaraOffsetX > anchoMapa - anchoVentanaReal) {
            camaraOffsetX = anchoMapa - anchoVentanaReal;
        }

        if (camaraOffsetX < 0) camaraOffsetX = 0;
    }

    int getOffsetX() {
        return camaraOffsetX;
    }
};