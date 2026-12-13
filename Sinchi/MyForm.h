#pragma once
// NOGDI excluye las funciones de dibujo nativas de Windows (incluida una
// llamada "Rectangle", que choca directo con System::Drawing::Rectangle
// usado en todo el juego). Sin esto, TODO el proyecto falla con "simbolo
// ambiguo" apenas se incluye <windows.h> en cualquier archivo.
#define NOGDI
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib") // se enlaza directo aqui, sin agregar ninguna referencia en Visual Studio
#include "GameManager.h"
#include "GameManager2.h"
#include "GameManager3.h"
#include "Menu.h"
#include "Puntajes.h"

namespace JUEGOH2 {

    using namespace System;
    using namespace System::ComponentModel;
    using namespace System::Windows::Forms;
    using namespace System::Drawing;
    using namespace System::Runtime::InteropServices;

    public ref class MyForm : public System::Windows::Forms::Form
    {
    private:
        // Nivel (objeto GameManager) cuya derrota ya se registro en
        // SCORES.bin, para no pedir el nombre dos veces por la misma partida.
        Object^ nivelConDerrotaRegistrada;

        // Fin de partida (YOU WIN o YOU LOST): calcula el puntaje, pide el
        // nombre, lo guarda en FILES/SCORES.bin y muestra el ranking.
        // Puntaje = VALOR_NIVEL por cada nivel completado + monedas
        // (+ la vida restante si gano).
        void RegistrarFinDePartida(bool victoria, int nivel, int monedas, int vida) {
            bool timerActivo = this->timer1->Enabled;
            this->timer1->Stop();

            int nivelesCompletados = victoria ? 3 : nivel - 1;
            int puntaje = nivelesCompletados * VALOR_NIVEL + monedas + (victoria ? vida : 0);

            CRegistroPuntaje^ registro = gcnew CRegistroPuntaje();
            registro->Nombre = CVentanasPuntaje::PedirNombre(this, puntaje, victoria);
            registro->Puntaje = puntaje;
            registro->Fecha = DateTime::Now;
            registro->Victoria = victoria;
            registro->Nivel = nivel;

            List<CRegistroPuntaje^>^ ranking = CPuntajes::Agregar(registro);
            CVentanasPuntaje::MostrarRanking(this, ranking, registro);

            if (timerActivo) this->timer1->Start();
        }

        // Que hacer apenas termina (o se omite) la secuencia de historia
        // actual: arrancar el gameplay del Nivel 1, o mostrar la pantalla
        // de transicion de "Nivel 1 completado" antes de seguir al Nivel 2.
        enum class AccionTrasHistoria {
            Ninguna,
            IniciarNivel1,
            MostrarTransicionNivel1,
            HistoriaPreNivel2,
            IniciarNivel2,
            MostrarTransicionNivel2,
            HistoriaPreNivel3,
            IniciarNivel3,
            VolverAlMenuTrasHistoriaFinal
        };

    public:
        MyForm(void)
        {
            InitializeComponent();

            this->DoubleBuffered = true;
            this->KeyPreview = true;

            this->SetStyle(
                ControlStyles::OptimizedDoubleBuffer |
                ControlStyles::AllPaintingInWmPaint |
                ControlStyles::UserPaint,
                true
            );
            this->UpdateStyles();

            // --- VENTANA MAXIMIZADA (con bordes y barra de titulo) ---
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::Sizable;
            this->WindowState = FormWindowState::Maximized;

            this->menu = gcnew MenuPrincipal();
            this->gameManager = gcnew CGameManager();
            this->gameManager2 = nullptr; // se crea recien cuando se entra al Nivel 2
            this->gameManager3 = nullptr; // se crea recien cuando se entra al Nivel 3
            this->nivelActual = 1;

            // >>> PANTALLA DE TRANSICION ENTRE NIVELES <<<
            mostrandoTransicion = false;
            timerTransicion = 0;
            imagenTransicionActual = nullptr;
            try { imgNivel1Completado = Image::FromFile("Imagenes\\backgrounds\\nivel1_completado.png"); }
            catch (...) { imgNivel1Completado = nullptr; }
            try { imgNivel2Completado = Image::FromFile("Imagenes\\backgrounds\\nivel2_completado.png"); }
            catch (...) { imgNivel2Completado = nullptr; }
            // >>> FIN PANTALLA DE TRANSICION <<<

            // >>> HISTORIA (imagenes narrativas) <<<
            mostrandoHistoria = false;
            indiceHistoriaActual = 0;
            accionTrasHistoriaActual = AccionTrasHistoria::Ninguna;
            accionTrasTransicionActual = AccionTrasHistoria::Ninguna;
            quiereJugarAnterior = false;
            timerEsperaTrasNivel2 = -1;
            timerEsperaTrasNivel3 = -1;

            imagenesHistoria = gcnew array<Image^>(37);
            for (int i = 1; i <= 37; i++) {
                try { imagenesHistoria[i - 1] = Image::FromFile("Historia\\" + i + ".jpg"); }
                catch (...) { imagenesHistoria[i - 1] = nullptr; }
            }
            try { imgInstrucciones = Image::FromFile("Historia\\instrucciones.jpg"); }
            catch (...) { imgInstrucciones = nullptr; }
            try { imgCapitulo1 = Image::FromFile("Historia\\capitulo1.jpg"); }
            catch (...) { imgCapitulo1 = nullptr; }
            try { imgCapitulo2 = Image::FromFile("Historia\\capitulo2.jpg"); }
            catch (...) { imgCapitulo2 = nullptr; }
            try { imgCapitulo3 = Image::FromFile("Historia\\capitulo3.jpg"); }
            catch (...) { imgCapitulo3 = nullptr; }
            // >>> FIN HISTORIA <<<

            // >>> MUSICA DE FONDO <<<
            pistaMusicalActual = ""; // MCI no necesita crear ningun objeto, se usa directo con comandos
            volumenMusicaAplicado = -1; // fuerza que se aplique el volumen la primera vez, sin importar el valor inicial del menu
            // >>> FIN MUSICA DE FONDO <<<

            this->Resize += gcnew EventHandler(this, &MyForm::MyForm_Resize);
            this->Load += gcnew EventHandler(this, &MyForm::MyForm_Load);

            this->timer1->Start();
            ReconstruirBuffer();
        }
    protected:
        ~MyForm() { if (components) delete components; }

        // ============================================================
        //  POR QUE ES NECESARIO ESTE OVERRIDE
        //  Windows Forms trata Enter, Tab y las flechas como "teclas de
        //  dialogo" por defecto: el Form las intercepta ANTES de que
        //  lleguen al evento KeyDown (incluso con KeyPreview = true),
        //  porque normalmente sirven para navegar entre botones/campos.
        //  Como este juego no tiene controles visuales (todo se dibuja
        //  a mano con GDI+), hay que decirle explicitamente al Form que
        //  trate estas teclas como entrada NORMAL de juego, para que
        //  MyForm_KeyDown las reciba igual que W, A, S, D, etc.
        //  Sin esto, la tecla Enter (usada para pasar del Nivel 1 al
        //  Nivel 2) nunca llega a dispararse.
        // ============================================================
        virtual bool IsInputKey(Keys keyData) override {
            if (keyData == Keys::Enter || keyData == Keys::Tab ||
                keyData == Keys::Up || keyData == Keys::Down ||
                keyData == Keys::Left || keyData == Keys::Right) {
                return true;
            }
            return Form::IsInputKey(keyData);
        }

    private:
        System::Windows::Forms::Timer^ timer1;
        System::ComponentModel::IContainer^ components;
        CGameManager^ gameManager;
        CGameManager2^ gameManager2;
        CGameManager3^ gameManager3;
        int nivelActual; // 1 = Nivel 1, 2 = Nivel 2, 3 = Nivel 3
        MenuPrincipal^ menu;
        BufferedGraphics^ buffer;

        // >>> PANTALLA DE TRANSICION ENTRE NIVELES (nivel1_completado.png / nivel2_completado.png) <<<
        bool mostrandoTransicion;
        int timerTransicion;
        Image^ imagenTransicionActual;
        Image^ imgNivel1Completado;
        Image^ imgNivel2Completado;
        static const int FRAMES_TRANSICION = 120; // 2 segundos a 60 FPS
        // >>> FIN PANTALLA DE TRANSICION <<<

        // >>> HISTORIA (imagenes narrativas) <<<
        array<Image^>^ imagenesHistoria; // indice 0 = "1.png", indice 36 = "37.png"
        Image^ imgInstrucciones;
        Image^ imgCapitulo1;
        Image^ imgCapitulo2;
        Image^ imgCapitulo3;

        bool mostrandoHistoria;
        array<Image^>^ secuenciaHistoriaActual; // las imagenes de la escena que se esta reproduciendo ahora
        int indiceHistoriaActual;
        AccionTrasHistoria accionTrasHistoriaActual;

        // Que hacer cuando termina la pantalla de carga (nivel1/2_completado):
        // a diferencia de antes, ahora casi siempre encadena con OTRA
        // secuencia de historia (capitulo2+15-19, capitulo3+25-29), no
        // directo con el gameplay.
        AccionTrasHistoria accionTrasTransicionActual;

        // Detecta el momento EXACTO en que se presiona "INICIAR JUEGO" en
        // el menu (quiereJugar pasa de false a true), para disparar la
        // secuencia de imagenes 1-11 justo ahi, antes de que arranque el
        // Nivel 1 de verdad.
        bool quiereJugarAnterior;

        // Archivo de musica que corresponde a la tanda de historia actual
        // (y a la pantalla de carga que venga justo despues, si aplica).
        String^ pistaHistoriaActual;

        // Espera de 1 segundo despues de derrotar a los enemigos del
        // Nivel 2 (ronda final) o al Sacerdote del Nivel 3, ANTES de
        // cortar a las imagenes de historia. -1 = espera inactiva.
        int timerEsperaTrasNivel2;
        int timerEsperaTrasNivel3;
        static const int FRAMES_ESPERA_TRAS_DERROTA = 60; // 1 segundo a 60 FPS

        // Arma una secuencia de imagenes 1 sola tanda: opcionalmente un
        // capitulo AL INICIO (capitulo2.png, capitulo3.png), seguido de
        // un rango desde..hasta de las 37 imagenes numeradas. Usada para
        // todas las secuencias EXCEPTO la intro (que lleva el capitulo
        // en medio, ver IniciarSecuenciaIntro). pistaMusica es el archivo
        // que debe sonar durante TODA esta tanda (y tambien durante la
        // pantalla de carga que pueda venir despues, ver timer1_Tick).
        void IniciarSecuenciaHistoria(Image^ capituloAlInicio, int desde, int hasta, AccionTrasHistoria accion, String^ pistaMusica) {
            int cantidadRango = hasta - desde + 1;
            int cantidad = cantidadRango + (capituloAlInicio != nullptr ? 1 : 0);
            secuenciaHistoriaActual = gcnew array<Image^>(cantidad);

            int idx = 0;
            if (capituloAlInicio != nullptr) secuenciaHistoriaActual[idx++] = capituloAlInicio;
            for (int i = desde; i <= hasta; i++) {
                secuenciaHistoriaActual[idx++] = imagenesHistoria[i - 1];
            }

            mostrandoHistoria = true;
            indiceHistoriaActual = 0;
            accionTrasHistoriaActual = accion;
            pistaHistoriaActual = pistaMusica;
        }

        // Caso especial: la intro (antes del Nivel 1) lleva capitulo1.png
        // METIDO EN MEDIO (entre la imagen 7 y la 8), no al inicio ni al final.
        void IniciarSecuenciaIntro() {
            secuenciaHistoriaActual = gcnew array<Image^>(13); // instrucciones + 7 + capitulo1 + 4 = 13
            int idx = 0;
            secuenciaHistoriaActual[idx++] = imgInstrucciones;
            for (int i = 1; i <= 7; i++) secuenciaHistoriaActual[idx++] = imagenesHistoria[i - 1];
            secuenciaHistoriaActual[idx++] = imgCapitulo1;
            for (int i = 8; i <= 11; i++) secuenciaHistoriaActual[idx++] = imagenesHistoria[i - 1];

            mostrandoHistoria = true;
            indiceHistoriaActual = 0;
            accionTrasHistoriaActual = AccionTrasHistoria::IniciarNivel1;
            pistaHistoriaActual = "Musica\\inicio.mp3";
        }

        // Se llama al terminar la ultima imagen, o al presionar "O" para
        // omitir todo lo que quedaba de la escena actual. Cada caso
        // encadena con el siguiente paso de la secuencia completa.
        void TerminarHistoria() {
            mostrandoHistoria = false;

            switch (accionTrasHistoriaActual) {
            case AccionTrasHistoria::MostrarTransicionNivel1:
                mostrandoTransicion = true;
                timerTransicion = 0;
                imagenTransicionActual = imgNivel1Completado;
                accionTrasTransicionActual = AccionTrasHistoria::HistoriaPreNivel2;
                break;

            case AccionTrasHistoria::MostrarTransicionNivel2:
                mostrandoTransicion = true;
                timerTransicion = 0;
                imagenTransicionActual = imgNivel2Completado;
                accionTrasTransicionActual = AccionTrasHistoria::HistoriaPreNivel3;
                break;

            case AccionTrasHistoria::VolverAlMenuTrasHistoriaFinal:
                // YOU WIN: el Sacerdote fue derrotado y termino la historia final
                if (gameManager3 != nullptr)
                    RegistrarFinDePartida(true, 3, gameManager3->MonedasJugador, gameManager3->VidaJugador);
                menu->quiereJugar = false;
                nivelActual = 1;
                gameManager = gcnew CGameManager();
                gameManager2 = nullptr;
                gameManager3 = nullptr;
                break;

            case AccionTrasHistoria::IniciarNivel1:
            case AccionTrasHistoria::IniciarNivel2:
            case AccionTrasHistoria::IniciarNivel3:
            case AccionTrasHistoria::Ninguna:
            default:
                // No hace falta nada especial: el juego ya esta listo
                // para seguir con el estado actual (nivelActual/gameManager).
                break;
            }

            accionTrasHistoriaActual = AccionTrasHistoria::Ninguna;
        }

        // Se llama cuando termina el timer de la pantalla de carga
        // (nivel1_completado / nivel2_completado). Encadena con la
        // siguiente tanda de historia (capitulo2+15-19, capitulo3+25-29).
        void EjecutarAccionTrasTransicion() {
            switch (accionTrasTransicionActual) {
            case AccionTrasHistoria::HistoriaPreNivel2:
                IniciarSecuenciaHistoria(imgCapitulo2, 15, 19, AccionTrasHistoria::IniciarNivel2, "Musica\\cierre1_inicio2.mp3");
                break;
            case AccionTrasHistoria::HistoriaPreNivel3:
                IniciarSecuenciaHistoria(imgCapitulo3, 25, 29, AccionTrasHistoria::IniciarNivel3, "Musica\\cierre2_inicio3.mp3");
                break;
            default:
                break;
            }
            accionTrasTransicionActual = AccionTrasHistoria::Ninguna;
        }
        // >>> FIN HISTORIA <<<

        // >>> MUSICA DE FONDO <<<
        // Guarda el archivo que esta sonando AHORA MISMO, para no reiniciar
        // la pista de cero en cada frame (timer1_Tick corre ~60 veces por
        // segundo): solo se cambia de musica cuando el archivo pedido es
        // distinto al que ya esta sonando.
        String^ pistaMusicalActual;

        // Ultimo volumen (0-100, misma escala que el slider del menu) que
        // se le aplico REALMENTE al MCI. Se compara cada frame contra
        // menu->VolumenMusica para saber si el usuario movio la barra.
        int volumenMusicaAplicado;

        // Envia un comando MCI (Media Control Interface), la forma nativa de
        // Windows para controlar reproduccion de audio/video sin necesitar
        // ninguna referencia COM en el proyecto. Convierte el String^
        // administrado a texto nativo (ANSI) para poder pasarselo a la API
        // de Windows, y libera esa memoria despues.
        void EjecutarComandoMCI(String^ comando) {
            IntPtr puntero = Marshal::StringToHGlobalAnsi(comando);
            mciSendStringA(static_cast<LPCSTR>(puntero.ToPointer()), NULL, 0, NULL);
            Marshal::FreeHGlobal(puntero);
        }

        // "musicaFondo" es un alias fijo: siempre se usa el mismo nombre,
        // asi que para cambiar de pista basta con cerrar el alias anterior
        // y abrir uno nuevo con el archivo distinto.
        void ReproducirMusica(String^ archivo) {
            if (pistaMusicalActual == archivo) return; // ya esta sonando esta pista, no reiniciar

            if (pistaMusicalActual != "") {
                EjecutarComandoMCI("close musicaFondo");
            }

            pistaMusicalActual = archivo;
            EjecutarComandoMCI("open \"" + archivo + "\" type mpegvideo alias musicaFondo");
            EjecutarComandoMCI("play musicaFondo repeat"); // "repeat" = se repite en bucle sola

            // El volumen de MCI se resetea cada vez que se abre el
            // dispositivo de nuevo, asi que hay que reaplicar el ultimo
            // volumen conocido apenas arranca la pista nueva.
            AjustarVolumenMusica(volumenMusicaAplicado);
        }

        void DetenerMusica() {
            if (pistaMusicalActual != "") {
                EjecutarComandoMCI("close musicaFondo");
                pistaMusicalActual = "";
            }
        }

        // volumenPorcentaje va de 0 a 100 (misma escala que la barra del
        // menu de Configuracion). MCI trabaja internamente de 0 a 1000,
        // asi que se multiplica por 10 antes de mandarlo.
        void AjustarVolumenMusica(int volumenPorcentaje) {
            volumenMusicaAplicado = volumenPorcentaje;
            if (pistaMusicalActual == "") return; // no hay nada sonando todavia

            int volumenMCI = volumenPorcentaje * 10;
            EjecutarComandoMCI("setaudio musicaFondo volume to " + volumenMCI);
        }
        // >>> FIN MUSICA DE FONDO <<<

        void ReconstruirBuffer() {
            if (this->ClientSize.Width <= 0 || this->ClientSize.Height <= 0) return;
            if (buffer != nullptr) delete buffer;
            buffer = BufferedGraphicsManager::Current->Allocate(
                this->CreateGraphics(), this->ClientRectangle);
        }

        // Al momento del constructor, Windows aun no aplico el estado Maximized,
        // por eso el buffer se reconstruye otra vez aqui, cuando el ClientSize
        // maximizado ya es el real. Esto evita la franja blanca al abrir.
        void MyForm_Load(Object^ sender, EventArgs^ e) {
            ReconstruirBuffer();
            this->Invalidate();
        }

        void MyForm_Resize(Object^ sender, EventArgs^ e) {
            ReconstruirBuffer();
            this->Invalidate();
        }

#pragma region Windows Form Designer generated code
        void InitializeComponent(void)
        {
            this->components = (gcnew System::ComponentModel::Container());
            this->timer1 = (gcnew System::Windows::Forms::Timer(this->components));
            this->SuspendLayout();
            //
            // timer1
            //
            this->timer1->Interval = TIMER_MS;
            this->timer1->Tick += gcnew System::EventHandler(this, &MyForm::timer1_Tick);
            //
            // MyForm
            //
            this->ClientSize = System::Drawing::Size(PANTALLA_ANCHO, PANTALLA_ALTO);
            this->Name = L"MyForm";
            this->Text = L"SINCHI - The C++nquerors";
            this->Paint += gcnew System::Windows::Forms::PaintEventHandler(this, &MyForm::MyForm_Paint);
            this->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &MyForm::MyForm_KeyDown);
            this->KeyUp += gcnew System::Windows::Forms::KeyEventHandler(this, &MyForm::MyForm_KeyUp);
            this->MouseMove += gcnew System::Windows::Forms::MouseEventHandler(this, &MyForm::MyForm_MouseMove);
            this->MouseClick += gcnew System::Windows::Forms::MouseEventHandler(this, &MyForm::MyForm_MouseClick);
            this->MouseWheel += gcnew System::Windows::Forms::MouseEventHandler(this, &MyForm::MyForm_MouseWheel);
            this->MouseDown += gcnew System::Windows::Forms::MouseEventHandler(this, &MyForm::MyForm_MouseDown);
            this->MouseUp += gcnew System::Windows::Forms::MouseEventHandler(this, &MyForm::MyForm_MouseUp);
            this->ResumeLayout(false);
        }
#pragma endregion

        System::Void timer1_Tick(System::Object^ sender, System::EventArgs^ e) {
            int w = this->ClientSize.Width;
            int h = this->ClientSize.Height;

            // >>> PANTALLA DE TRANSICION ENTRE NIVELES <<<
            if (mostrandoTransicion) {
                if (pistaHistoriaActual != nullptr) ReproducirMusica(pistaHistoriaActual);
                timerTransicion++;
                if (timerTransicion >= FRAMES_TRANSICION) {
                    mostrandoTransicion = false;
                    EjecutarAccionTrasTransicion();
                }
                this->Invalidate();
                return;
            }
            // >>> FIN PANTALLA DE TRANSICION <<<

            // >>> HISTORIA (imagenes narrativas) <<<
            if (mostrandoHistoria) {
                if (pistaHistoriaActual != nullptr) ReproducirMusica(pistaHistoriaActual);
                this->Invalidate();
                return; // el avance es manual (tecla X/O), no hay timer que correr aqui
            }

            // Justo cuando se presiona "INICIAR JUEGO" (quiereJugar pasa de
            // false a true), se dispara la secuencia 1-11 + capitulo1.png
            // ANTES de que el Nivel 1 arranque de verdad.
            if (menu->quiereJugar && !quiereJugarAnterior) {
                IniciarSecuenciaIntro();
                ReproducirMusica(pistaHistoriaActual); // arranca inicio.mp3 de inmediato, sin esperar al siguiente frame
                quiereJugarAnterior = menu->quiereJugar;
                this->Invalidate();
                return;
            }
            quiereJugarAnterior = menu->quiereJugar;
            // >>> FIN HISTORIA <<<

            // >>> MUSICA DE FONDO <<<
            if (!menu->quiereJugar) {
                ReproducirMusica("Musica\\musica_intro.mp3");
            }
            else if (nivelActual == 1) {
                ReproducirMusica("Musica\\musica_nivel1.mp3");
            }
            else if (nivelActual == 2) {
                ReproducirMusica("Musica\\musica_nivel2.mp3");
            }
            else {
                ReproducirMusica("Musica\\musica_nivel3.mp3");
            }

            // El usuario puede mover la barra de volumen mientras esta en
            // la pantalla de Configuracion; se revisa cada frame si cambio
            // respecto al ultimo valor aplicado, para actualizarlo en vivo.
            if (menu->VolumenMusica != volumenMusicaAplicado) {
                AjustarVolumenMusica(menu->VolumenMusica);
            }
            // >>> FIN MUSICA DE FONDO <<<

            if (!menu->quiereJugar) {
                menu->ActualizarEscala(w, h);
                menu->Actualizar();
            }
            else if (nivelActual == 1) {
                gameManager->actualizarCiclo(w, h);

                // YOU LOST: Kusi se quedo sin vida en este nivel
                if (!gameManager->JugadorVivo && nivelConDerrotaRegistrada != gameManager) {
                    nivelConDerrotaRegistrada = gameManager;
                    RegistrarFinDePartida(false, 1, gameManager->MonedasJugador, 0);
                }

                // Nivel 1 completado: pasa AUTOMATICAMENTE al Nivel 2 (sin
                // esperar ninguna tecla), pero primero muestra las imagenes
                // 12-14 y recien despues la pantalla de transicion.
                if (gameManager->NivelTerminado) {
                    nivelActual = 2;
                    gameManager2 = gcnew CGameManager2();
                    gameManager2->HeredarDeNivel1(gameManager->TieneHuaracaJugador, gameManager->TieneGolpeJugador,
                        gameManager->MonedasJugador, gameManager->HojasCocaJugador, gameManager->InfusionesMunaJugador, gameManager->DanoCompradoJugador, gameManager->VidaJugador);

                    IniciarSecuenciaHistoria(nullptr, 12, 14, AccionTrasHistoria::MostrarTransicionNivel1, "Musica\\cierre1_inicio2.mp3");
                }
            }
            else if (nivelActual == 2) {
                gameManager2->actualizarCiclo(w, h);

                // YOU LOST: Kusi se quedo sin vida en este nivel
                if (!gameManager2->JugadorVivo && nivelConDerrotaRegistrada != gameManager2) {
                    nivelConDerrotaRegistrada = gameManager2;
                    RegistrarFinDePartida(false, 2, gameManager2->MonedasJugador, 0);
                }

                // Nivel 2 completado: espera 1 segundo (para que se note el
                // golpe final) antes de pasar a las imagenes 20-24 y luego
                // al Nivel 3.
                if (gameManager2->NivelTerminado) {
                    if (timerEsperaTrasNivel2 < 0) {
                        timerEsperaTrasNivel2 = FRAMES_ESPERA_TRAS_DERROTA;
                    }
                    else if (timerEsperaTrasNivel2 > 0) {
                        timerEsperaTrasNivel2--;
                    }
                    else {
                        timerEsperaTrasNivel2 = -1;
                        nivelActual = 3;
                        gameManager3 = gcnew CGameManager3();
                        gameManager3->HeredarDeNivel1(gameManager2->TieneHuaracaJugador, gameManager2->TieneGolpeJugador,
                            gameManager2->MonedasJugador, gameManager2->HojasCocaJugador, gameManager2->InfusionesMunaJugador, gameManager2->DanoCompradoJugador, gameManager2->VidaJugador);

                        IniciarSecuenciaHistoria(nullptr, 20, 24, AccionTrasHistoria::MostrarTransicionNivel2, "Musica\\cierre2_inicio3.mp3");
                    }
                }
            }
            else {
                gameManager3->actualizarCiclo(w, h);

                // YOU LOST: Kusi se quedo sin vida en este nivel
                if (!gameManager3->JugadorVivo && nivelConDerrotaRegistrada != gameManager3) {
                    nivelConDerrotaRegistrada = gameManager3;
                    RegistrarFinDePartida(false, 3, gameManager3->MonedasJugador, 0);
                }

                // Nivel 3 completado (Sacerdote derrotado): misma espera de
                // 1 segundo antes de mostrar las imagenes 30-37.
                if (gameManager3->NivelTerminado) {
                    if (timerEsperaTrasNivel3 < 0) {
                        timerEsperaTrasNivel3 = FRAMES_ESPERA_TRAS_DERROTA;
                    }
                    else if (timerEsperaTrasNivel3 > 0) {
                        timerEsperaTrasNivel3--;
                    }
                    else {
                        timerEsperaTrasNivel3 = -1;
                        IniciarSecuenciaHistoria(nullptr, 30, 37, AccionTrasHistoria::VolverAlMenuTrasHistoriaFinal, "Musica\\final.mp3");
                    }
                }
            }
            this->Invalidate();
        }

        System::Void MyForm_Paint(System::Object^ sender, System::Windows::Forms::PaintEventArgs^ e) {
            if (buffer == nullptr) {
                ReconstruirBuffer();
                if (buffer == nullptr) return;
            }

            Graphics^ g = buffer->Graphics;

            // >>> HISTORIA (imagenes narrativas) <<<
            if (mostrandoHistoria) {
                Image^ imagenActual = (secuenciaHistoriaActual != nullptr && indiceHistoriaActual < secuenciaHistoriaActual->Length)
                    ? secuenciaHistoriaActual[indiceHistoriaActual]
                    : nullptr;

                if (imagenActual != nullptr) {
                    g->DrawImage(imagenActual, 0, 0, this->ClientSize.Width, this->ClientSize.Height);
                }
                else {
                    g->Clear(Color::Black);
                }

                // Las imagenes de capitulo (capitulo1/2/3.png) no traen el
                // texto de "X para continuar" dibujado en el archivo, a
                // diferencia de las 37 imagenes numeradas (que si lo traen
                // incluido). Por eso, SOLO en estos 3 casos se agrega el
                // texto por codigo encima.
                if (imagenActual == imgInstrucciones || imagenActual == imgCapitulo1 || imagenActual == imgCapitulo2 || imagenActual == imgCapitulo3) {
                    float escalaCap = ((float)this->ClientSize.Width / PANTALLA_ANCHO +
                        (float)this->ClientSize.Height / PANTALLA_ALTO) / 2.0f;

                    String^ txtContinuar = "X - CONTINUAR";
                    System::Drawing::Font^ fContinuar = gcnew System::Drawing::Font("Arial", 15 * escalaCap, FontStyle::Bold);
                    SizeF tamContinuar = g->MeasureString(txtContinuar, fContinuar);

                    float xTxt = (this->ClientSize.Width - tamContinuar.Width) / 2.0f;
                    float yTxt = this->ClientSize.Height - (int)(60 * escalaCap);

                    SolidBrush^ brFondoTxt = gcnew SolidBrush(Color::FromArgb(160, 0, 0, 0));
                    g->FillRectangle(brFondoTxt, xTxt - 14 * escalaCap, yTxt - 6 * escalaCap, tamContinuar.Width + 28 * escalaCap, tamContinuar.Height + 12 * escalaCap);
                    delete brFondoTxt;

                    SolidBrush^ brSombraTxt = gcnew SolidBrush(Color::FromArgb(200, 0, 0, 0));
                    g->DrawString(txtContinuar, fContinuar, brSombraTxt, xTxt + 1, yTxt + 1);
                    delete brSombraTxt;
                    SolidBrush^ brTxt = gcnew SolidBrush(Color::FromArgb(255, 240, 225, 190));
                    g->DrawString(txtContinuar, fContinuar, brTxt, xTxt, yTxt);
                    delete brTxt;
                    delete fContinuar;
                }

                buffer->Render(e->Graphics);
                return;
            }
            // >>> FIN HISTORIA <<<

            // >>> PANTALLA DE TRANSICION ENTRE NIVELES <<<
            if (mostrandoTransicion) {
                if (imagenTransicionActual != nullptr) {
                    g->DrawImage(imagenTransicionActual, 0, 0, this->ClientSize.Width, this->ClientSize.Height);
                }
                else {
                    g->Clear(Color::Black);
                }

                float progreso = (float)timerTransicion / (float)FRAMES_TRANSICION;
                if (progreso > 1.0f) progreso = 1.0f;
                int porcentaje = (int)(progreso * 100);

                float escala = ((float)this->ClientSize.Width / PANTALLA_ANCHO +
                    (float)this->ClientSize.Height / PANTALLA_ALTO) / 2.0f;

                int barraAncho = (int)(this->ClientSize.Width * 0.45f);
                int barraAlto = (int)(32 * escala);
                int barraX = (this->ClientSize.Width - barraAncho) / 2;
                int barraY = this->ClientSize.Height - (int)(80 * escala);

                // Fondo de la barra (hundido, oscuro)
                SolidBrush^ brFondoBarra = gcnew SolidBrush(Color::FromArgb(200, 15, 8, 10));
                g->FillRectangle(brFondoBarra, barraX, barraY, barraAncho, barraAlto);
                delete brFondoBarra;

                // Relleno degradado terracota->dorado, mismo lenguaje visual que el resto del juego
                System::Drawing::Drawing2D::LinearGradientBrush^ brRelleno =
                    gcnew System::Drawing::Drawing2D::LinearGradientBrush(
                        Point(barraX, barraY), Point(barraX + barraAncho, barraY),
                        Color::FromArgb(255, 160, 60, 30), Color::FromArgb(255, 212, 160, 23));
                g->FillRectangle(brRelleno, barraX, barraY, (int)(barraAncho * progreso), barraAlto);
                delete brRelleno;

                // Marco dorado
                Pen^ penBorde = gcnew Pen(Color::FromArgb(255, 212, 160, 23), 2.5f * escala);
                g->DrawRectangle(penBorde, barraX, barraY, barraAncho, barraAlto);
                delete penBorde;

                // Porcentaje centrado DENTRO de la barra
                System::Drawing::Font^ fPct = gcnew System::Drawing::Font("Arial", 13 * escala, FontStyle::Bold);
                String^ txtPct = porcentaje + "%";
                SizeF szPct = g->MeasureString(txtPct, fPct);
                SolidBrush^ brPct = gcnew SolidBrush(Color::White);
                g->DrawString(txtPct, fPct, brPct,
                    barraX + (barraAncho - szPct.Width) / 2.0f,
                    barraY + (barraAlto - szPct.Height) / 2.0f);
                delete brPct;
                delete fPct;

                buffer->Render(e->Graphics);
                return;
            }
            // >>> FIN PANTALLA DE TRANSICION <<<

            if (!menu->quiereJugar) {
                menu->Dibujar(g);
            }
            else if (nivelActual == 1) {
                gameManager->renderizarEscena(g, this->ClientSize.Width, this->ClientSize.Height);
            }
            else if (nivelActual == 2) {
                gameManager2->renderizarEscena(g, this->ClientSize.Width, this->ClientSize.Height);
            }
            else {
                gameManager3->renderizarEscena(g, this->ClientSize.Width, this->ClientSize.Height);
            }

            buffer->Render(e->Graphics);
        }

        System::Void MyForm_KeyDown(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e) {
            // >>> HISTORIA (imagenes narrativas) <<<
            if (mostrandoHistoria) {
                if (e->KeyCode == Keys::X) {
                    indiceHistoriaActual++;
                    if (indiceHistoriaActual >= secuenciaHistoriaActual->Length) {
                        TerminarHistoria();
                    }
                }
                else if (e->KeyCode == Keys::O) {
                    TerminarHistoria(); // omite TODO lo que quedaba de esta escena
                }
                return;
            }
            // >>> FIN HISTORIA <<<

            if (!menu->quiereJugar) {
                menu->ProcesarTeclado(e);
            }
            else if (nivelActual == 1) {
                gameManager->registrarTeclaAbajo((int)e->KeyCode);
            }
            else if (nivelActual == 2) {
                gameManager2->registrarTeclaAbajo((int)e->KeyCode);
            }
            else {
                gameManager3->registrarTeclaAbajo((int)e->KeyCode);
            }
        }

        System::Void MyForm_KeyUp(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e) {
            if (!menu->quiereJugar) return;

            if (nivelActual == 1) {
                gameManager->registrarTeclaArriba((int)e->KeyCode);
            }
            else if (nivelActual == 2) {
                gameManager2->registrarTeclaArriba((int)e->KeyCode);
            }
            else {
                gameManager3->registrarTeclaArriba((int)e->KeyCode);
            }
        }

        System::Void MyForm_MouseMove(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e) {
            if (!menu->quiereJugar) {
                menu->ProcesarMouseMove(e);
            }
            else if (nivelActual == 1) {
                // Mientras se esta jugando, el mouse tambien se usa para el
                // hover de los botones del menu de pausa (Reanudar / Salir).
                gameManager->ActualizarMousePausa(e->X, e->Y);
            }
            else if (nivelActual == 2) {
                gameManager2->ActualizarMousePausa(e->X, e->Y);
            }
            else {
                gameManager3->ActualizarMousePausa(e->X, e->Y);
            }
        }

        // Solo tiene efecto en el menu principal, pantalla de CONTROLES
        // (MenuPrincipal::ProcesarMouseWheel ya valida eso internamente).
        System::Void MyForm_MouseWheel(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e) {
            if (!menu->quiereJugar) {
                menu->ProcesarMouseWheel(e);
            }
        }

        // Se usa para detectar cuando se empieza a arrastrar el thumb
        // de la scrollbar de Controles (click sostenido sobre el).
        System::Void MyForm_MouseDown(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e) {
            if (!menu->quiereJugar) {
                menu->ProcesarMouseDown(e);
            }
        }

        // Se usa para soltar el arrastre del thumb de la scrollbar,
        // sin importar donde se haya soltado el mouse.
        System::Void MyForm_MouseUp(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e) {
            if (!menu->quiereJugar) {
                menu->ProcesarMouseUp(e);
            }
        }

        System::Void MyForm_MouseClick(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e) {
            if (!menu->quiereJugar) {
                menu->ProcesarMouseClick(e);
            }
            else if (nivelActual == 1) {
                if (!gameManager->JugadorVivo) {
                    // Pantalla de derrota: si se hizo click en "Reiniciar Nivel",
                    // se recrea el GameManager por completo (mismo patron que
                    // "Salir al menu", pero sin volver al MenuPrincipal).
                    bool quiereReiniciar = gameManager->ProcesarClickDerrota(e->X, e->Y);
                    if (quiereReiniciar) {
                        gameManager = gcnew CGameManager();
                    }
                }
                else if (gameManager->TiendaAbierta) {
                    // Mientras la tienda esta abierta, los clicks van ahi en vez
                    // de a la pausa (no pueden estar abiertas las dos a la vez).
                    gameManager->ProcesarClickTienda(e->X, e->Y);
                }
                else {
                    // Si se hizo click en "Salir al menu" dentro de la pausa,
                    // ProcesarClickPausa devuelve true y volvemos al MenuPrincipal.
                    bool quiereSalirAlMenu = gameManager->ProcesarClickPausa(e->X, e->Y);
                    if (quiereSalirAlMenu) {
                        menu->quiereJugar = false;
                        gameManager = gcnew CGameManager(); // reinicia el nivel para la proxima vez que se juegue
                    }
                }
            }
            else if (nivelActual == 2) {
                // --- NIVEL 2 ---
                if (!gameManager2->JugadorVivo) {
                    // Pantalla de derrota: "Reiniciar Nivel" recrea el
                    // CGameManager2 desde cero (Kusi mantiene lo del Nivel 1,
                    // vuelve a heredarlo igual que al entrar la primera vez).
                    bool quiereReiniciar = gameManager2->ProcesarClickDerrota(e->X, e->Y);
                    if (quiereReiniciar) {
                        // gameManager (Nivel 1) nunca se destruye, asi que sigue
                        // teniendo guardado lo que Kusi tenia al completar el
                        // Nivel 1 la primera vez. Se vuelve a leer desde ahi,
                        // en vez de asumir valores fijos.
                        gameManager2 = gcnew CGameManager2();
                        gameManager2->HeredarDeNivel1(gameManager->TieneHuaracaJugador, gameManager->TieneGolpeJugador,
                            gameManager->MonedasJugador, gameManager->HojasCocaJugador, gameManager->InfusionesMunaJugador, gameManager->DanoCompradoJugador, gameManager->VidaJugador);
                    }
                }
                else {
                    // Si se hizo click en "Salir al menu" dentro de la pausa
                    // del Nivel 2, volvemos al MenuPrincipal y reiniciamos
                    // todo desde el Nivel 1 la proxima vez que se juegue.
                    bool quiereSalirAlMenu = gameManager2->ProcesarClickPausa(e->X, e->Y);
                    if (quiereSalirAlMenu) {
                        menu->quiereJugar = false;
                        nivelActual = 1;
                        gameManager = gcnew CGameManager();
                        gameManager2 = nullptr;
                    }
                }
            }
            else {
                // --- NIVEL 3 ---
                if (!gameManager3->JugadorVivo) {
                    // Pantalla de derrota: "Reiniciar Nivel" recrea el
                    // CGameManager3 desde cero, heredando lo mas reciente
                    // del Nivel 2 (nunca se destruye, sigue en memoria).
                    bool quiereReiniciar = gameManager3->ProcesarClickDerrota(e->X, e->Y);
                    if (quiereReiniciar) {
                        gameManager3 = gcnew CGameManager3();
                        gameManager3->HeredarDeNivel1(gameManager2->TieneHuaracaJugador, gameManager2->TieneGolpeJugador,
                            gameManager2->MonedasJugador, gameManager2->HojasCocaJugador, gameManager2->InfusionesMunaJugador, gameManager2->DanoCompradoJugador, gameManager2->VidaJugador);
                    }
                }
                else {
                    // Si se hizo click en "Salir al menu" dentro de la pausa
                    // del Nivel 3, volvemos al MenuPrincipal y reiniciamos
                    // todo desde el Nivel 1 la proxima vez que se juegue.
                    bool quiereSalirAlMenu = gameManager3->ProcesarClickPausa(e->X, e->Y);
                    if (quiereSalirAlMenu) {
                        menu->quiereJugar = false;
                        nivelActual = 1;
                        gameManager = gcnew CGameManager();
                        gameManager2 = nullptr;
                        gameManager3 = nullptr;
                    }
                }
            }
        }
    };
}