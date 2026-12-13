#pragma once
#include "Constantes.h"

// <windows.h> (incluido por MyForm.h) define las macros MessageBox y
// CreateDirectory, que chocan con las clases de .NET del mismo nombre.
#ifdef MessageBox
#undef MessageBox
#endif
#ifdef CreateDirectory
#undef CreateDirectory
#endif

using namespace System;
using namespace System::IO;
using namespace System::Collections::Generic;
using namespace System::Windows::Forms;
using namespace System::Drawing;

// Un registro del ranking: quien jugo, cuanto saco, cuando y como termino.
public ref class CRegistroPuntaje
{
public:
    String^ Nombre;
    int Puntaje;
    DateTime Fecha;
    bool Victoria;
    int Nivel; // nivel alcanzado (1 a 3)
};

// ============================================================
//  CPuntajes
//  Gestiona FILES/SCORES.bin (archivo binario).
//  Formato: firma "SNCH" (int), version (int), cantidad (int) y
//  luego cada registro: nombre (string), puntaje (int),
//  fecha (int64), victoria (bool), nivel (int).
//  - Si el archivo no existe, se crea vacio.
//  - Si esta danado (firma, version, cantidad o datos incorrectos),
//    se avisa con un mensaje, se guarda una copia como
//    SCORES_danado.bin y se empieza un ranking nuevo.
// ============================================================
public ref class CPuntajes abstract sealed
{
public:
    literal String^ CARPETA = "FILES";
    literal String^ RUTA = "FILES\\SCORES.bin";
    literal String^ RUTA_DANADO = "FILES\\SCORES_danado.bin";
    literal int FIRMA = 0x48434E53; // "SNCH"
    literal int VERSION_FORMATO = 1;
    literal int MAX_REGISTROS = 100;

    // Se llama al iniciar el juego: valida la existencia e integridad.
    static void Validar()
    {
        try {
            if (!Directory::Exists(CARPETA)) Directory::CreateDirectory(CARPETA);
            if (!File::Exists(RUTA)) {
                Guardar(gcnew List<CRegistroPuntaje^>());
                return;
            }
            String^ error = nullptr;
            Leer(error);
            if (error != nullptr) Reparar(error);
        }
        catch (Exception^ ex) {
            Avisar("No se pudo acceder a " + RUTA + ": " + ex->Message);
        }
    }

    // Lee todos los registros. Si hay un problema, devuelve una lista
    // vacia y deja la descripcion en "error".
    static List<CRegistroPuntaje^>^ Leer(String^% error)
    {
        error = nullptr;
        List<CRegistroPuntaje^>^ lista = gcnew List<CRegistroPuntaje^>();
        if (!File::Exists(RUTA)) return lista;

        FileStream^ archivo = nullptr;
        BinaryReader^ lector = nullptr;
        try {
            archivo = gcnew FileStream(RUTA, FileMode::Open, FileAccess::Read);
            lector = gcnew BinaryReader(archivo);

            if (lector->ReadInt32() != FIRMA)
                throw gcnew InvalidDataException("la firma del archivo no es valida");
            if (lector->ReadInt32() != VERSION_FORMATO)
                throw gcnew InvalidDataException("version de formato desconocida");
            int cantidad = lector->ReadInt32();
            if (cantidad < 0 || cantidad > MAX_REGISTROS)
                throw gcnew InvalidDataException("cantidad de registros invalida");

            for (int i = 0; i < cantidad; i++) {
                CRegistroPuntaje^ r = gcnew CRegistroPuntaje();
                r->Nombre = lector->ReadString();
                r->Puntaje = lector->ReadInt32();
                r->Fecha = DateTime::FromBinary(lector->ReadInt64());
                r->Victoria = lector->ReadBoolean();
                r->Nivel = lector->ReadInt32();
                lista->Add(r);
            }
            if (archivo->Position != archivo->Length)
                throw gcnew InvalidDataException("el archivo tiene datos de mas");
        }
        catch (Exception^ ex) {
            error = ex->Message;
            lista->Clear();
        }
        finally {
            if (lector != nullptr) lector->Close();
            else if (archivo != nullptr) archivo->Close();
        }
        return lista;
    }

    // Agrega un registro, guarda el archivo y devuelve el ranking ordenado.
    static List<CRegistroPuntaje^>^ Agregar(CRegistroPuntaje^ nuevo)
    {
        String^ error = nullptr;
        List<CRegistroPuntaje^>^ lista = Leer(error);
        if (error != nullptr) Reparar(error);

        lista->Add(nuevo);
        lista->Sort(gcnew Comparison<CRegistroPuntaje^>(&CPuntajes::Comparar));
        while (lista->Count > MAX_REGISTROS) lista->RemoveAt(lista->Count - 1);

        try {
            Guardar(lista);
        }
        catch (Exception^ ex) {
            Avisar("No se pudo guardar el puntaje en " + RUTA + ": " + ex->Message);
        }
        return lista;
    }

private:
    static int Comparar(CRegistroPuntaje^ a, CRegistroPuntaje^ b)
    {
        return b->Puntaje.CompareTo(a->Puntaje); // de mayor a menor
    }

    static void Guardar(List<CRegistroPuntaje^>^ lista)
    {
        if (!Directory::Exists(CARPETA)) Directory::CreateDirectory(CARPETA);
        BinaryWriter^ escritor = gcnew BinaryWriter(gcnew FileStream(RUTA, FileMode::Create, FileAccess::Write));
        try {
            escritor->Write(FIRMA);
            escritor->Write(VERSION_FORMATO);
            escritor->Write(lista->Count);
            for each (CRegistroPuntaje^ r in lista) {
                escritor->Write(r->Nombre);
                escritor->Write(r->Puntaje);
                escritor->Write(r->Fecha.ToBinary());
                escritor->Write(r->Victoria);
                escritor->Write(r->Nivel);
            }
        }
        finally {
            escritor->Close();
        }
    }

    static void Reparar(String^ error)
    {
        try { File::Copy(RUTA, RUTA_DANADO, true); }
        catch (...) {}
        Avisar(RUTA + " esta danado (" + error + ").\n" +
            "Se guardo una copia en " + RUTA_DANADO + " y se empezo un ranking nuevo.");
        Guardar(gcnew List<CRegistroPuntaje^>());
    }

    static void Avisar(String^ texto)
    {
        MessageBox::Show(texto, "Sinchi - SCORES.bin", MessageBoxButtons::OK, MessageBoxIcon::Warning);
    }
};

// ============================================================
//  CVentanasPuntaje
//  Ventanas que aparecen al terminar cada partida: una pide el
//  nombre del jugador y la otra muestra el ranking actualizado.
// ============================================================
public ref class CVentanasPuntaje abstract sealed
{
public:
    static String^ PedirNombre(IWin32Window^ dueno, int puntaje, bool victoria)
    {
        Form^ f = gcnew Form();
        if (victoria) f->Text = "Sinchi - YOU WIN";
        else f->Text = "Sinchi - YOU LOST";
        f->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        f->StartPosition = FormStartPosition::CenterParent;
        f->MaximizeBox = false;
        f->MinimizeBox = false;
        f->ShowInTaskbar = false;
        f->ClientSize = System::Drawing::Size(360, 140);

        Label^ etiqueta = gcnew Label();
        etiqueta->Text = String::Format("Puntaje obtenido: {0}\nEscribe tu nombre para el ranking:", puntaje);
        etiqueta->SetBounds(16, 12, 330, 40);

        TextBox^ caja = gcnew TextBox();
        caja->SetBounds(16, 58, 328, 24);
        caja->MaxLength = 20;
        caja->Text = "Kusi";

        Button^ boton = gcnew Button();
        boton->Text = "Guardar";
        boton->DialogResult = System::Windows::Forms::DialogResult::OK;
        boton->SetBounds(244, 96, 100, 30);

        f->Controls->Add(etiqueta);
        f->Controls->Add(caja);
        f->Controls->Add(boton);
        f->AcceptButton = boton;
        f->ShowDialog(dueno);

        String^ nombre = caja->Text->Trim();
        delete f;
        if (nombre->Length == 0) nombre = "Anonimo";
        return nombre;
    }

    static void MostrarRanking(IWin32Window^ dueno, List<CRegistroPuntaje^>^ ranking, CRegistroPuntaje^ nuevo)
    {
        Form^ f = gcnew Form();
        f->Text = "Sinchi - Ranking";
        f->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        f->StartPosition = FormStartPosition::CenterParent;
        f->MaximizeBox = false;
        f->MinimizeBox = false;
        f->ShowInTaskbar = false;
        f->ClientSize = System::Drawing::Size(600, 380);

        ListView^ lista = gcnew ListView();
        lista->View = System::Windows::Forms::View::Details;
        lista->FullRowSelect = true;
        lista->GridLines = true;
        lista->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        lista->SetBounds(12, 12, 576, 290);
        lista->Columns->Add("#", 40);
        lista->Columns->Add("Nombre", 160);
        lista->Columns->Add("Puntaje", 80);
        lista->Columns->Add("Resultado", 90);
        lista->Columns->Add("Nivel", 55);
        lista->Columns->Add("Fecha", 125);

        int mostrar = Math::Min(10, ranking->Count);
        for (int i = 0; i < mostrar; i++) {
            CRegistroPuntaje^ r = ranking[i];
            ListViewItem^ fila = gcnew ListViewItem(Convert::ToString(i + 1));
            fila->SubItems->Add(r->Nombre);
            fila->SubItems->Add(Convert::ToString(r->Puntaje));
            String^ resultado;
            if (r->Victoria) resultado = "YOU WIN";
            else resultado = "YOU LOST";
            fila->SubItems->Add(resultado);
            fila->SubItems->Add(Convert::ToString(r->Nivel));
            fila->SubItems->Add(r->Fecha.ToString("dd/MM/yyyy HH:mm"));
            if (r == nuevo) {
                fila->BackColor = Color::Gold;
                fila->Font = gcnew System::Drawing::Font(lista->Font, FontStyle::Bold);
            }
            lista->Items->Add(fila);
        }

        Label^ etiqueta = gcnew Label();
        int posicion = ranking->IndexOf(nuevo) + 1;
        if (posicion > 0)
            etiqueta->Text = String::Format("Tu puntaje: {0}  -  Puesto {1} de {2}", nuevo->Puntaje, posicion, ranking->Count);
        etiqueta->SetBounds(12, 314, 450, 24);

        Button^ boton = gcnew Button();
        boton->Text = "Cerrar";
        boton->DialogResult = System::Windows::Forms::DialogResult::OK;
        boton->SetBounds(488, 338, 100, 30);

        f->Controls->Add(lista);
        f->Controls->Add(etiqueta);
        f->Controls->Add(boton);
        f->AcceptButton = boton;
        f->ShowDialog(dueno);
        delete f;
    }
};
