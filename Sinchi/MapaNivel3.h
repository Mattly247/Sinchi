#pragma once
#include "Mapa.h"
#include "Constantes.h"

using namespace System;
using namespace System::Drawing;
using namespace System::IO;

// ============================================================
//  MapaNivel3
//  Ya NO es estatico: el mapa (nivel3.png, 3066px de ancho) es
//  mas ancho que una sola pantalla, asi que la camara se mueve
//  igual que en el Nivel 1 y 2, mostrando solo una "ventana" de
//  esos 3066px a la vez (aproximadamente el equivalente a 2
//  pantallas de PANTALLA_ANCHO cada una). Como 3066px esta muy
//  por debajo del limite de GDI+ (~32,767px), no hace falta
//  partir la imagen en archivos separados como en el Nivel 1.
// ============================================================
public ref class MapaNivel3 : public CMapa {
private:
    Bitmap^ fondo; // nivel3.png

public:
    MapaNivel3() : CMapa(MAPA3_ANCHO, MAPA3_ALTO) {
        generarEscenario();
    }

    virtual void generarEscenario() override {
        // Carga completa a RAM via MemoryStream + Clone (carga "eager"),
        // mismo patron que MapaNivel1/MapaNivel2.
        try {
            array<Byte>^ bytes = File::ReadAllBytes("Imagenes\\backgrounds\\nivel3.png");
            MemoryStream^ stream = gcnew MemoryStream(bytes);
            Bitmap^ temporal = gcnew Bitmap(stream);
            fondo = (Bitmap^)temporal->Clone();
            delete temporal;
        }
        catch (...) {
            fondo = gcnew Bitmap(MAPA3_ANCHO, MAPA3_ALTO);
        }
    }

    // Dibuja la porcion visible del fondo segun camaraOffsetX, exactamente
    // igual que MapaNivel2 (recorte explicito, sin pasarle el Bitmap
    // completo a DrawImage, para no volver a tener el lag de archivos
    // pesados que se resolvio en el Nivel 1).
    virtual void dibujar(Graphics^ g, int camaraOffsetX, int anchoVentana, int altoVentana) override {
        if (fondo == nullptr) return;

        int camX = camaraOffsetX;
        if (camX < 0) camX = 0;

        int anchoVisible = anchoVentana;
        if (camX + anchoVisible > fondo->Width) {
            anchoVisible = fondo->Width - camX; // no pedir mas alla del borde real del archivo
        }
        if (anchoVisible <= 0) return;

        Rectangle origenRecorte(camX, 0, anchoVisible, fondo->Height);
        Rectangle destinoPantalla(0, 0, anchoVisible, altoVentana);

        g->DrawImage(fondo, destinoPantalla, origenRecorte, GraphicsUnit::Pixel);
    }
};