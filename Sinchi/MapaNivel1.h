#pragma once
#include "Mapa.h"
#include "Constantes.h"

using namespace System;
using namespace System::Drawing;
using namespace System::IO;

// ============================================================
//  MapaNivel1
//
//  *** POR QUE 2 PARTES Y NO 1 SOLA IMAGEN GIGANTE ***
//  GDI+ (la base de System::Drawing en .NET) usa coordenadas de
//  16 bits con signo en varias operaciones internas de
//  Graphics/DrawImage, lo que da un limite practico de ~32,767px
//  por lado. Un fondo de 60,000px de ancho en UN SOLO archivo
//  se pasa de ese limite: el Bitmap se crea, pero fondo->Width
//  queda truncado/corrupto, y dibujar() termina mostrando negro
//  despues de cierto punto sin lanzar ningun error.
//
//  La solucion es partir el fondo en 2 archivos, cada uno por
//  debajo del limite de GDI+:
//      PARTE1.png -> 30558px de ancho
//      PARTE2.png -> 29442px de ancho
//      Suma total: 60000px (coincide con MAPA_ANCHO)
//
//  Si en algun momento cambias las imagenes, el codigo usa el
//  ANCHO REAL de cada Bitmap cargado (parte1->Width, parte2->Width),
//  no un numero fijo a la mitad. Asi nunca se desincroniza aunque
//  las 2 partes no midan exactamente lo mismo.
// ============================================================
public ref class MapaNivel1 : public CMapa {
private:
    Bitmap^ parte1; // PARTE1.png (0px hasta anchoParte1)
    Bitmap^ parte2; // PARTE2.png (anchoParte1px hasta el final)
    int anchoParte1; // Ancho REAL de PARTE1.png, leido del archivo cargado
    int anchoParte2; // Ancho REAL de PARTE2.png, leido del archivo cargado

    // ========================================================
    //  ZONA BLOQUEADA: LIMITE DE MONTANA (pared invisible arriba)
    //  COMO TANTEAR LOS NUMEROS:
    //  Rectangle(x, y, ancho, alto)
    //    x, y      = esquina superior izquierda de la zona bloqueada
    //    ancho     = cuanto mide la zona en horizontal
    //    alto      = cuanto mide la zona en vertical
    // ========================================================
    static const int MAX_ZONAS_GRIETAS = 40;
    static const int MAX_ZONAS_BLOQUEADAS = 60;
    array<Rectangle>^ zonasBloqueadas;
    array<Rectangle>^ zonasGrietas;
    int cantidadGrietas;
    int cantidadZonas;

    // ========================================================
    //  FRAME EXTRA (zona final del mapa, puesto del Camayoc)
    //  Los ultimos "anchoFrameExtra" pixeles del mapa muestran
    //  este fondo especial en vez de PARTE2.png. Si frameExtra.png
    //  no existe, simplemente no se usa y el mapa sigue mostrando
    //  PARTE2.png hasta el final.
    // ========================================================
    Bitmap^ frameExtra;
    bool hayFrameExtra;
    int anchoFrameExtra;  // Ancho reservado para la zona final (ancho real de frameExtra.png)
    int inicioFrameExtra; // Coordenada X del mapa donde empieza la zona final

public:
    // Ancho de reserva por defecto para la zona del Camayoc, usado
    // solo si frameExtra.png no se pudo cargar (para que el resto
    // de calculos no se rompan).
    static const int ANCHO_FRAME_EXTRA_DEFECTO = 1753;

    MapaNivel1() : CMapa(MAPA_ANCHO, MAPA_ALTO) {
        cantidadZonas = 0;
        hayFrameExtra = false;
        anchoFrameExtra = ANCHO_FRAME_EXTRA_DEFECTO;
        anchoParte1 = 0;
        anchoParte2 = 0;

        zonasBloqueadas = gcnew array<Rectangle>(MAX_ZONAS_BLOQUEADAS);
        zonasGrietas = gcnew array<Rectangle>(MAX_ZONAS_GRIETAS);
        cantidadGrietas = 0;
        generarEscenario();

        // El frame extra ocupa el ultimo tramo del mapa, justo antes del final.
        // Se calcula usando el ancho REAL total (parte1 + parte2), no la
        // constante MAPA_ANCHO, por si en algun momento no coinciden exacto.
        int anchoTotalReal = anchoParte1 + anchoParte2;
        inicioFrameExtra = anchoTotalReal - anchoFrameExtra;

        generarZonas();
    }

    // Agrega una zona bloqueada al arreglo fijo, si todavia hay espacio.
    void agregarZonaBloqueada(int x, int y, int ancho, int alto) {
        if (cantidadZonas < MAX_ZONAS_BLOQUEADAS) {
            zonasBloqueadas[cantidadZonas] = Rectangle(x, y, ancho, alto);
            cantidadZonas++;
        }
    }
    void agregarZonaSalto(int x, int y, int ancho, int alto) {
        if (cantidadGrietas < MAX_ZONAS_GRIETAS) {
            zonasGrietas[cantidadGrietas] = Rectangle(x, y, ancho, alto);
            cantidadGrietas++;
        }
    }
    // ========================================================
    //  AQUI SE EDITAN LOS NUMEROS A MANO MIENTRAS TANTEAS.
    // ========================================================
    void generarZonas() {
        cantidadZonas = 0;

        // --- LIMITE DE MONTANA / FONDO GENERAL ---
        // Cubre todo el ancho REAL del mapa (parte1 + parte2) de una sola vez,
        // desde y=0 hasta y=200. Esto reemplaza el limite viejo de y=0-160:
        // se agrando para cubrir de golpe el fondo general (montana, cielo),
        // dejando las estructuras especificas (casas, plantas) como zonas
        // aparte mas abajo, donde se pueden tantear una por una.
        agregarZonaBloqueada(0, 0, anchoParte1 + anchoParte2, 155);

        // --- LIMITE ALREDEDOR DEL PUESTO DEL CAMAYOC (zona final) ---
        // El Camayoc esta ubicado en (inicioFrameExtra + 800, 420), ver
        // GameManager.h si cambias esa posicion alla, cambia tambien estos
        // numeros aqui para que el limite siga coincidiendo con el puesto.
        int puestoX = inicioFrameExtra + 800 - 60; // un poco antes del Camayoc
        int puestoY = 200;                          // un poco arriba del Camayoc
        int puestoAncho = 350;
        int puestoAlto = 140;
        agregarZonaBloqueada(puestoX, puestoY, puestoAncho, puestoAlto);

        // --- LIMITE SOBRE EL SPRITE DEL CUY (no se puede caminar encima) ---
        // Zona separada de la del puesto: esta cubre especificamente donde
        // esta PARADO el cuy (camayocX, camayocY en GameManager.h), no la
        // estructura del puesto en si. El sprite del cuy mide 64x64 logico
        // pero se DIBUJA al doble (128x128 en pantalla), y su hitbox real
        // ya usa ese mismo tamano doble (ver CEntidad::getHitbox), asi que
        // este rectangulo tambien usa 128x128 para coincidir exacto.
        //
        // PARA TANTEAR: si mueves al Camayoc en GameManager.h (camayocX /
        // camayocY), cambia tambien estos numeros para que sigan coincidiendo.
        int cuyX = inicioFrameExtra + 800; // mismo valor que camayocX en GameManager.h
        int cuyY = 360;                     // mismo valor que camayocY en GameManager.h
        int cuyAncho = 128;                 // SPRITE_ANCHO * 2 (igual que su hitbox real)
        int cuyAlto = 60;                  // SPRITE_ALTO * 2
        agregarZonaBloqueada(cuyX, cuyY, cuyAncho, cuyAlto);

        // ====================================================
        //  GRIETAS (zonas bloqueadas, igual que el limite de montana)
        //  Por ahora las grietas funcionan EXACTAMENTE igual que el
        //  limite de montana: bloquean el paso caminando, pero se
        //  pueden cruzar saltando (CJugador ya ignora hayColisionConLimite
        //  mientras estaSaltando == true). No matan ni reinician el nivel.
        //
        //  Coordenadas medidas a mano sobre PARTE1.png y PARTE2.png.
        //  Las de PARTE1 van directas (empieza en x=0 del mundo).
        //  Las de PARTE2 llevan sumado el ancho real de PARTE1
        //  (anchoParte1) para caer en su posicion correcta dentro
        //  del mundo completo, ya que PARTE2 empieza justo donde
        //  termina PARTE1, no en x=0.
        //
        //  PARA TANTEAR: cambia cualquiera de estos 4 numeros por
        //  grieta (x, y, ancho, alto) hasta que el rectangulo invisible
        //  coincida con el dibujo real de la grieta en el fondo.
        // ====================================================

        // --- Grietas en PARTE1 (coordenadas directas, sin offset) ---
       // --- Grietas en PARTE1 ---
        agregarZonaSalto(3922, 300, 250, 500);
        agregarZonaSalto(7050, 193, 400, 600);
        agregarZonaSalto(10250, 184, 369, 600);
        agregarZonaSalto(13688, 350, 190, 500);
        agregarZonaSalto(16845, 250, 266, 600);
        agregarZonaSalto(21642, 320, 298, 500);
        agregarZonaSalto(27966, 250, 325, 600);

        // --- Grietas en PARTE2 ---
        agregarZonaSalto(615 + anchoParte1, 185, 392, 700);
        agregarZonaSalto(3871 + anchoParte1, 182, 387, 650);
        agregarZonaSalto(7195 + anchoParte1, 350, 272, 500);
        agregarZonaSalto(11885 + anchoParte1, 199, 290, 600);
        agregarZonaSalto(18356 + anchoParte1, 197, 315, 600);
        agregarZonaSalto(21552 + anchoParte1, 184, 350, 600);
        agregarZonaSalto(24802 + anchoParte1, 175, 384, 600);

        // ====================================================
        //  ESTRUCTURAS (casas, plantas, y demas elementos del
        //  fondo en general). Mismo sistema que las grietas:
        //  zonas bloqueadas normales, se cruzan saltando, no
        //  matan ni reinician el nivel.
        //
        //  Coordenadas medidas a mano sobre PARTE1.png y PARTE2.png.
        //  Las de PARTE1 van directas. Las de PARTE2 llevan sumado
        //  el ancho real de PARTE1 (anchoParte1) para caer en su
        //  posicion correcta dentro del mundo completo.
        //
        //  PARA TANTEAR: cambia cualquiera de estos 4 numeros por
        //  estructura (x, y, ancho, alto) hasta que el rectangulo
        //  invisible coincida con el dibujo real en el fondo.
        // ====================================================

        // --- Estructuras en PARTE1 (coordenadas directas, sin offset) ---
        agregarZonaBloqueada(244, 78, 1000, 209);
        agregarZonaBloqueada(1969, 68, 520, 150);
        agregarZonaBloqueada(2540, 92, 350, 200);
        agregarZonaBloqueada(3323, 122, 1350, 78);
        agregarZonaBloqueada(5178, 137, 1000, 135);
        agregarZonaBloqueada(8754, 82, 520, 180);
        agregarZonaBloqueada(11578, 88, 1050, 150);  //llama
        agregarZonaBloqueada(13189, 79, 980, 200);  //grieta
        agregarZonaBloqueada(14745, 97, 1100, 200);  // 3 agujeros
        agregarZonaBloqueada(16500, 97, 950, 120);  // flores
        agregarZonaBloqueada(18049, 60, 1050, 270); //ESTRUCTURA RARA 
        agregarZonaBloqueada(19578, 90, 1100, 220); //3 AGUJEROS
        agregarZonaBloqueada(21100, 90, 1070, 100); //ESTRUCTURA CON FLORES
        agregarZonaBloqueada(22700, 90, 1100, 150); //ARCO
        agregarZonaBloqueada(24321, 90, 1070, 171);
        agregarZonaBloqueada(26063, 91, 450, 115);
        agregarZonaBloqueada(27650, 91, 950, 115);//FLORES CON GRIETA
        agregarZonaBloqueada(26657, 92, 390, 180);//CASA
        agregarZonaBloqueada(29252, 98, 1000, 200); //TEMPLO

        // --- Estructuras en PARTE2 (coordenada X + anchoParte1) ---
        agregarZonaBloqueada(2291 + anchoParte1, 43, 554, 200);
        agregarZonaBloqueada(5106 + anchoParte1, 137, 1105, 94);
        agregarZonaBloqueada(6705 + anchoParte1, 98, 1122, 153);
        agregarZonaBloqueada(8281 + anchoParte1, 96, 1125, 159);
        agregarZonaBloqueada(9975 + anchoParte1, 86, 996, 142);
        agregarZonaBloqueada(13129 + anchoParte1, 63, 1090, 181);
        agregarZonaBloqueada(14716 + anchoParte1, 91, 1086, 158);
        agregarZonaBloqueada(16437 + anchoParte1, 94, 571, 112);
        agregarZonaBloqueada(17030 + anchoParte1, 95, 402, 156);
        agregarZonaBloqueada(19655 + anchoParte1, 86, 1028, 153);
        agregarZonaBloqueada(23214 + anchoParte1, 76, 577, 169);
        agregarZonaBloqueada(26044 + anchoParte1, 84, 1036, 148);
        agregarZonaBloqueada(27579 + anchoParte1, 45, 1084, 200);
        agregarZonaBloqueada(29215 + anchoParte1, 9, 227, 247);
    }

    // Devuelve true si el rectangulo "caja" (la hitbox de una entidad) choca
    // con alguna zona bloqueada (limite de montana, grietas, o el puesto
    // del Camayoc). Todas funcionan igual: bloquean el paso caminando,
    // pero se pueden cruzar saltando (ver CJugador::mover()).
    bool hayColisionConBloqueoDuro(Rectangle caja) {
        for (int i = 0; i < cantidadZonas; i++) {
            if (zonasBloqueadas[i].IntersectsWith(caja)) {
                return true;
            }
        }
        return false;
    }

    bool hayColisionConZonaSalto(Rectangle caja) {
        for (int i = 0; i < cantidadGrietas; i++) {
            if (zonasGrietas[i].IntersectsWith(caja)) {
                return true;
            }
        }
        return false;
    }

    bool hayColisionMovimiento(Rectangle caja, bool estaSaltando) {
        // Obstáculos duros: siempre bloquean.
        // Ejemplo: llama, casa, templo, arco, flores, montaña.
        if (hayColisionConBloqueoDuro(caja)) {
            return true;
        }

        // Grietas: bloquean solo si NO estás saltando.
        if (!estaSaltando && hayColisionConZonaSalto(caja)) {
            return true;
        }

        return false;
    }

    // Carga un PNG completo a RAM via MemoryStream + Clone (carga "eager",
    // evita que .NET vaya leyendo el archivo de a poco en cada frame).
    // Funcion compartida para no repetir el mismo bloque try/catch 3 veces.
    Bitmap^ CargarImagenCompleta(String^ nombreArchivo) {
        try {
            array<Byte>^ bytes = File::ReadAllBytes(nombreArchivo);
            MemoryStream^ stream = gcnew MemoryStream(bytes);
            Bitmap^ temporal = gcnew Bitmap(stream);
            Bitmap^ resultado = (Bitmap^)temporal->Clone();
            delete temporal;
            return resultado;
        }
        catch (...) {
            return nullptr;
        }
    }

    virtual void generarEscenario() override {
        // Carga PARTE1.png. Si no se encuentra, se crea un lienzo vacio
        // del ancho de reserva por defecto (mitad del mapa) para que el
        // juego no truene aunque falte el archivo.
        parte1 = CargarImagenCompleta("Imagenes\\backgrounds\\PARTE1.png");
        if (parte1 == nullptr) {
            parte1 = gcnew Bitmap(MAPA_ANCHO / 2, alto);
        }
        anchoParte1 = parte1->Width;

        // Carga PARTE2.png. Mismo fallback que PARTE1.
        parte2 = CargarImagenCompleta("Imagenes\\backgrounds\\PARTE2.png");
        if (parte2 == nullptr) {
            parte2 = gcnew Bitmap(MAPA_ANCHO / 2, alto);
        }
        anchoParte2 = parte2->Width;

        // Intenta cargar frameExtra.png (zona final del mapa, puesto del
        // Camayoc). Si no existe, hayFrameExtra se queda en false y el
        // mapa simplemente sigue mostrando PARTE2.png hasta el final.
        frameExtra = CargarImagenCompleta("Imagenes\\backgrounds\\frameExtra.png");
        if (frameExtra != nullptr) {
            hayFrameExtra = true;
            anchoFrameExtra = frameExtra->Width;
        }
        else {
            hayFrameExtra = false;
        }
    }

    // Dibuja la porcion visible del fondo segun camaraOffsetX, eligiendo
    // entre PARTE1, PARTE2, o ambas a la vez si el borde entre ellas cae
    // dentro de la ventana visible.
    virtual void dibujar(Graphics^ g, int camaraOffsetX, int anchoVentana, int altoVentana) override {
        int camX = camaraOffsetX;
        if (camX < 0) camX = 0;

        // Si la camara ya entro en la zona final y existe frameExtra.png,
        // se dibuja ese fondo especial cubriendo toda la ventana.
        if (hayFrameExtra && camX >= inicioFrameExtra) {
            int offsetDentroExtra = camX - inicioFrameExtra;
            g->DrawImage(
                frameExtra,
                -offsetDentroExtra, 0,
                frameExtra->Width, altoVentana
            );
            return;
        }

        // --- CASO 1: la ventana esta completamente dentro de PARTE1 ---
        if (camX + anchoVentana <= anchoParte1) {
            DibujarRecorte(g, parte1, camX, 0, anchoVentana, altoVentana, 0);
            return;
        }

        // --- CASO 2: la ventana esta completamente dentro de PARTE2 ---
        if (camX >= anchoParte1) {
            int camXDentroDeParte2 = camX - anchoParte1;
            DibujarRecorte(g, parte2, camXDentroDeParte2, 0, anchoVentana, altoVentana, 0);
            return;
        }

        // --- CASO 3: el borde entre PARTE1 y PARTE2 cae DENTRO de la
        //     ventana visible (mitad de pantalla muestra una, mitad la
        //     otra). Se dibujan las dos, una pegada a la otra. ---
        int anchoVisibleDeParte1 = anchoParte1 - camX;
        DibujarRecorte(g, parte1, camX, 0, anchoVisibleDeParte1, altoVentana, 0);

        int anchoRestante = anchoVentana - anchoVisibleDeParte1;
        DibujarRecorte(g, parte2, 0, 0, anchoRestante, altoVentana, anchoVisibleDeParte1);
    }

    // Dibuja un recorte de "bitmap" empezando en (origenX, origenY) del
    // bitmap, con tamano (anchoRecorte x altoVentana), posicionado en la
    // pantalla en x = destinoXEnPantalla. Se usa para los 3 casos de
    // dibujar() sin repetir la misma logica de Rectangle 3 veces.
    void DibujarRecorte(Graphics^ g, Bitmap^ bitmap, int origenX, int origenY,
        int anchoRecorte, int altoVentana, int destinoXEnPantalla) {
        if (bitmap == nullptr || anchoRecorte <= 0) return;

        // No pedir mas alla del borde real del bitmap (seguridad extra).
        if (origenX + anchoRecorte > bitmap->Width) {
            anchoRecorte = bitmap->Width - origenX;
        }
        if (anchoRecorte <= 0) return;

        Rectangle origenRecorte(origenX, origenY, anchoRecorte, bitmap->Height);
        Rectangle destinoPantalla(destinoXEnPantalla, 0, anchoRecorte, altoVentana);

        g->DrawImage(
            bitmap,
            destinoPantalla,
            origenRecorte,
            GraphicsUnit::Pixel
        );
    }

    int getAnchoTotal() { return ancho; }
    int getAnchoRealTotal() { return anchoParte1 + anchoParte2; } // Suma real de las 2 partes cargadas
    int getInicioFrameExtra() { return inicioFrameExtra; } // Donde empieza la zona segura (puesto del Camayoc)

    // Devuelve true si, con este camaraOffsetX, dibujar() esta mostrando
    // frameExtra.png en este momento (usa la MISMA condicion exacta que
    // dibujar() usa internamente, para que ambos coincidan siempre).
    bool seEstaDibujandoFrameExtra(int camaraOffsetX) {
        int camX = camaraOffsetX;
        if (camX < 0) camX = 0;
        return hayFrameExtra && camX >= inicioFrameExtra;
    }
};