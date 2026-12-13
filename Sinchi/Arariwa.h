#pragma once
#include "Enemigo.h"
#include "Jugador.h"

using namespace System;
using namespace System::Drawing;

// ============================================================
//  CArariwa
//  Enemigo del Nivel 2. Persigue a Kusi en ambos ejes (X y Y).
//  Al chocar con el, se congela y reproduce su animacion de
//  golpe (golpe_arariwa.png) UNA sola vez; el dano recien se
//  aplica cuando esa animacion termina.
//
//  COMPORTAMIENTO DE RODEO: cada Arariwa tiene un angulo propio
//  (anguloRodeo). Mientras esta LEJOS de Kusi, va directo hacia
//  el. Al acercarse (menos de DISTANCIA_ACTIVAR_RODEO), en vez de
//  seguir yendo a la posicion EXACTA de Kusi (lo que apilaria a
//  los 3 en el mismo punto), apunta a un punto alrededor de Kusi
//  segun su propio angulo, a RADIO_RODEO_ARARIWA de distancia.
//  Como cada uno tiene un angulo distinto, terminan repartidos
//  alrededor de Kusi en vez de amontonados en una linea.
// ============================================================
public ref class CArariwa : public CEnemigo {
private:
    int timerAnimacion;
    int vida;
    int vidaMax;

    // Angulo (en radianes) que este Arariwa mantiene alrededor de Kusi
    // cuando esta cerca. Se asigna una vez al crearlo, ver ConfigurarAngulo().
    double anguloRodeo;

    // --- ANIMACION DE GOLPE ---
    bool estaGolpeando;
    int timerAnimacionGolpe;
    int indexColumnaGolpe;
    Image^ spriteGolpe;
    static const int COLS_GOLPE = 13; // golpe_arariwa.png: 13 columnas x 4 filas, 64x64

    // walk_arariwa.png -> 4 filas x 9 columnas, 64x64
    Image^ spriteCaminar;
    static const int COLS_CAMINAR = 9;

public:
    CArariwa(int x, int y)
        : CEnemigo(x, y, SPRITE_ANCHO, SPRITE_ALTO, DANO_ARARIWA, VELOCIDAD_ARARIWA) {

        this->timerAnimacion = 0;
        this->vida = VIDA_ARARIWA;
        this->vidaMax = VIDA_ARARIWA;
        this->anguloRodeo = 0.0;

        this->estaGolpeando = false;
        this->timerAnimacionGolpe = 0;
        this->indexColumnaGolpe = 0;
        this->spriteGolpe = nullptr;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;
    }

    // Se llama UNA VEZ al crear el Arariwa (ver GameManager2::CrearArariwas),
    // para asignarle su angulo de rodeo. Repartiendo los angulos entre los
    // 3 Arariwas de una ronda (ej: 0, 120, 240 grados), terminan formando
    // un triangulo alrededor de Kusi en vez de apilarse.
    void ConfigurarAngulo(double anguloRadianes) {
        anguloRodeo = anguloRadianes;
    }

    // Tambien reinicia la vida a full (util al reciclar el arreglo de
    // Arariwas para la siguiente ronda, en vez de crear objetos nuevos).
    void Reiniciar(int x, int y) {
        mundoX = x;
        mundoY = y;
        vida = vidaMax;
        activo = true;
        estaGolpeando = false;
        timerAnimacionGolpe = 0;
        indexColumnaGolpe = 0;
    }

    // Recibe dano de la huaraca o el golpe de Kusi. Si la vida llega a 0,
    // se desactiva (activo = false, heredado de CEntidad): deja de
    // dibujarse, de perseguir, y de colisionar con nada.
    void recibirDano(int cantidad) {
        if (!activo) return;

        vida -= cantidad;
        if (vida <= 0) {
            vida = 0;
            activo = false;
        }
    }

    // Sin uso: se mantiene vacio para cumplir con el metodo virtual puro de CEnemigo.
    virtual void patrullar() override {}

    // Persigue a Kusi. Si esta lejos, va directo a su posicion. Si esta
    // cerca (menos de DISTANCIA_ACTIVAR_RODEO), apunta a un punto alrededor
    // de Kusi segun su propio anguloRodeo, para no apilarse con los demas.
    void perseguir(int objetivoX, int objetivoY) override {
        if (!activo || estaGolpeando) return;

        // Distancia real a Kusi (sin raiz cuadrada de mas: se compara el
        // cuadrado de la distancia contra el cuadrado del umbral, mas barato).
        int dxReal = objetivoX - mundoX;
        int dyReal = objetivoY - mundoY;
        long distanciaCuadrada = (long)dxReal * dxReal + (long)dyReal * dyReal;
        long umbralCuadrado = (long)DISTANCIA_ACTIVAR_RODEO * DISTANCIA_ACTIVAR_RODEO;

        int metaX = objetivoX;
        int metaY = objetivoY;

        if (distanciaCuadrada < umbralCuadrado) {
            // Cerca: el punto al que se dirige ya no es Kusi exacto, sino
            // un punto a RADIO_RODEO_ARARIWA de distancia, en la direccion
            // de su propio angulo asignado.
            metaX = objetivoX + (int)(Math::Cos(anguloRodeo) * RADIO_RODEO_ARARIWA);
            metaY = objetivoY + (int)(Math::Sin(anguloRodeo) * RADIO_RODEO_ARARIWA);
        }

        int dx = metaX - mundoX;
        int dy = metaY - mundoY;

        if (Math::Abs(dx) >= Math::Abs(dy)) {
            indexFila = (dx > 0) ? 3 : 1; // Derecha / Izquierda
        }
        else {
            indexFila = (dy > 0) ? 2 : 0; // Abajo / Arriba
        }

        if (Math::Abs(dx) > velocidad) {
            if (dx > 0 && mundoX + velocidad + ancho <= MAPA2_ANCHO) mundoX += velocidad;
            else if (dx < 0 && mundoX - velocidad >= 0) mundoX -= velocidad;
        }

        if (Math::Abs(dy) > velocidad) {
            if (dy > 0 && mundoY + velocidad + alto <= NIVEL2_LIMITE_Y_ABAJO) mundoY += velocidad;
            else if (dy < 0 && mundoY - velocidad >= NIVEL2_LIMITE_Y_ARRIBA) mundoY -= velocidad;
        }

        animar();
    }

    // Inicia la animacion de golpe. No hace nada si ya esta golpeando o esta muerto.
    void IniciarGolpe() {
        if (activo && !estaGolpeando) {
            estaGolpeando = true;
            timerAnimacionGolpe = 0;
            indexColumnaGolpe = 0;
        }
    }

    // Se llama cada frame desde el GameManager2 mientras estaGolpeando.
    // Devuelve true SOLO en el frame exacto en que la animacion completa
    // termino (13 columnas), momento en el que recien se aplica el dano.
    bool ActualizarGolpe() {
        if (!activo || !estaGolpeando) return false;

        timerAnimacionGolpe++;
        if (timerAnimacionGolpe >= 3) {
            timerAnimacionGolpe = 0;
            indexColumnaGolpe++;

            if (indexColumnaGolpe >= COLS_GOLPE) {
                estaGolpeando = false;
                indexColumnaGolpe = 0;
                return true;
            }
        }
        return false;
    }

    property bool EstaGolpeando { bool get() { return estaGolpeando; } }
    property int Vida { int get() { return vida; } }
    property int VidaMax { int get() { return vidaMax; } }

    virtual void mover() override {
        // La logica real esta en perseguir(), llamada desde el GameManager2
    }

    void animar() {
        timerAnimacion++;
        if (timerAnimacion >= 4) {
            indexColumna = (indexColumna + 1) % maxColumnas;
            timerAnimacion = 0;
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (!activo) return; // muerto: no se dibuja

        Image^ spriteActivo = estaGolpeando ? spriteGolpe : spriteCaminar;
        int columnasSprite = estaGolpeando ? COLS_GOLPE : COLS_CAMINAR;
        int colDibujo = estaGolpeando ? indexColumnaGolpe : indexColumna;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        // --- Barra de vida arriba del sprite ---
        int anchoBarra = ancho * 2;
        int altoBarra = 6;
        int yBarra = pantallaY - altoBarra - 4;

        SolidBrush^ brFondoBarra = gcnew SolidBrush(Color::FromArgb(180, 0, 0, 0));
        g->FillRectangle(brFondoBarra, pantallaX, yBarra, anchoBarra, altoBarra);
        delete brFondoBarra;

        float pctVida = (float)vida / (float)vidaMax;
        if (pctVida < 0) pctVida = 0;
        SolidBrush^ brVida = gcnew SolidBrush(Color::FromArgb(255, 220, 70, 55));
        g->FillRectangle(brVida, pantallaX, yBarra, (int)(anchoBarra * pctVida), altoBarra);
        delete brVida;

        Pen^ penBordeBarra = gcnew Pen(Color::FromArgb(200, 0, 0, 0), 1);
        g->DrawRectangle(penBordeBarra, pantallaX, yBarra, anchoBarra, altoBarra);
        delete penBordeBarra;

        if (spriteActivo == nullptr) return;
        if (colDibujo >= columnasSprite) colDibujo = 0;

        int sourceX = colDibujo * ancho;
        int sourceY = indexFila * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    property Image^ SpriteCaminar { void set(Image^ value) { spriteCaminar = value; } }
    property Image^ SpriteGolpe { void set(Image^ value) { spriteGolpe = value; } }
};