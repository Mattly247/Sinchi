#pragma once
#include "Mapa.h"
#include "Constantes.h"

using namespace System;
using namespace System::Drawing;
using namespace System::IO;

// ============================================================
//  MapaNivel2
//  A diferencia del Nivel 1 (60000px, dividido en PARTE1/PARTE2
//  por el limite de GDI+), el Nivel 2 es UN SOLO archivo
//  "nivel2.png" de 5803x500px, muy por debajo del limite de
//  ~32,767px de GDI+, asi que no hace falta partirlo.
// ============================================================
public ref class MapaNivel2 : public CMapa {
private:
    Bitmap^ fondo; // nivel2.png

    // ========================================================
    //  ZONAS BLOQUEADAS (mismo sistema que MapaNivel1.h)
    //  Arreglo fijo de Rectangle. cantidadZonas dice cuantas
    //  posiciones estan realmente en uso.
    //
    //  COMO TANTEAR LOS NUMEROS:
    //  Rectangle(x, y, ancho, alto)
    //    x, y  = esquina superior izquierda de la zona bloqueada
    //    ancho = cuanto mide en horizontal
    //    alto  = cuanto mide en vertical
    //
    //  A diferencia del Nivel 1, aqui la colision se valida DESDE
    //  GameManager2.h (despues de mover al jugador), no dentro de
    //  CJugador::mover(), porque ese metodo esta escrito especifi-
    //  camente para MapaNivel1^. Ver CGameManager2::actualizarCiclo().
    // ========================================================
    static const int MAX_ZONAS_BLOQUEADAS = 30;
    array<Rectangle>^ zonasBloqueadas;
    int cantidadZonas;

public:
    MapaNivel2() : CMapa(MAPA2_ANCHO, MAPA2_ALTO) {
        cantidadZonas = 0;
        zonasBloqueadas = gcnew array<Rectangle>(MAX_ZONAS_BLOQUEADAS);

        generarEscenario();
        generarZonas();
    }

    // Agrega una zona bloqueada al arreglo fijo, si todavia hay espacio.
    void agregarZonaBloqueada(int x, int y, int ancho, int alto) {
        if (cantidadZonas < MAX_ZONAS_BLOQUEADAS) {
            zonasBloqueadas[cantidadZonas] = Rectangle(x, y, ancho, alto);
            cantidadZonas++;
        }
    }

    // ========================================================
    //  AQUI SE EDITAN LOS NUMEROS A MANO MIENTRAS TANTEAS.
    //  Cada linea = 1 zona. Agrega tantas como necesites, hasta
    //  el maximo definido arriba (MAX_ZONAS_BLOQUEADAS).
    //
    //  Ejemplo: si hay un pilar de piedra en x=1200 que bloquea
    //  desde y=100 hasta y=300, con 80px de ancho:
    //      agregarZonaBloqueada(1200, 100, 80, 200);
    // ========================================================
    void generarZonas() {
        cantidadZonas = 0;



    }

    // Devuelve true si "caja" choca con alguna zona bloqueada.
    bool hayColisionConLimite(Rectangle caja) {
        for (int i = 0; i < cantidadZonas; i++) {
            if (zonasBloqueadas[i].IntersectsWith(caja)) return true;
        }
        return false;
    }

    virtual void generarEscenario() override {
        // Carga completa a RAM via MemoryStream + Clone (carga "eager"),
        // mismo patron que MapaNivel1, para evitar lag por lectura lenta
        // del archivo en cada frame.
        try {
            array<Byte>^ bytes = File::ReadAllBytes("Imagenes\\backgrounds\\nivel2.png");
            MemoryStream^ stream = gcnew MemoryStream(bytes);
            Bitmap^ temporal = gcnew Bitmap(stream);
            fondo = (Bitmap^)temporal->Clone();
            delete temporal;
        }
        catch (...) {
            // Si no se encuentra el archivo, se crea un lienzo vacio para
            // que el juego no truene (se veria negro hasta que se agregue
            // el archivo real en la carpeta correcta).
            fondo = gcnew Bitmap(MAPA2_ANCHO, MAPA2_ALTO);
        }
    }

    // Dibuja la porcion visible del fondo segun camaraOffsetX. Al ser un
    // solo archivo chico (no dividido en partes), es mas simple que el
    // dibujar() de MapaNivel1: no hay que decidir entre PARTE1/PARTE2.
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

    int getAnchoReal() { return (fondo != nullptr) ? fondo->Width : MAPA2_ANCHO; }
};