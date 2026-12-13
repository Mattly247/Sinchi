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

// ============================================================
//  CConfiguracion
//  Gestiona FILES/PARAMETERS.txt (archivo de texto).
//  - Lectura: al iniciar el juego lee los parametros CLAVE=valor.
//  - Validacion: si el archivo no existe, una linea esta mal
//    escrita, una clave es desconocida, falta un dato o un valor
//    esta fuera de rango, muestra un mensaje de error y usa el
//    valor por defecto para ese dato.
//  - Escritura: vuelve a escribir el archivo con los valores
//    validos, para que quede siempre completo y corregido.
// ============================================================
public ref class CConfiguracion abstract sealed
{
public:
    literal String^ CARPETA = "FILES";
    literal String^ RUTA = "FILES\\PARAMETERS.txt";

    static void Cargar()
    {
        List<String^>^ problemas = gcnew List<String^>();
        try {
            if (!Directory::Exists(CARPETA)) Directory::CreateDirectory(CARPETA);

            if (!File::Exists(RUTA)) {
                problemas->Add("No se encontro " + RUTA + ". Se creo con los valores por defecto.");
            }
            else {
                List<String^>^ leidas = gcnew List<String^>();
                StreamReader^ lector = gcnew StreamReader(RUTA);
                try {
                    String^ linea;
                    while ((linea = lector->ReadLine()) != nullptr) {
                        String^ l = linea->Trim();
                        if (l->Length == 0 || l->StartsWith("#")) continue;

                        int igual = l->IndexOf('=');
                        if (igual <= 0) {
                            problemas->Add("Linea mal escrita: \"" + l + "\"");
                            continue;
                        }
                        String^ clave = l->Substring(0, igual)->Trim()->ToUpper();
                        String^ texto = l->Substring(igual + 1)->Trim();
                        int valor = 0;
                        if (!Int32::TryParse(texto, valor)) {
                            problemas->Add(clave + ": \"" + texto + "\" no es un numero entero");
                            continue;
                        }
                        String^ error = Asignar(clave, valor);
                        if (error != nullptr) problemas->Add(error);
                        else leidas->Add(clave);
                    }
                }
                finally {
                    lector->Close();
                }

                for each (String^ clave in Claves())
                    if (!leidas->Contains(clave))
                        problemas->Add("Falta el dato " + clave + "; se usa el valor por defecto");
            }

            Guardar();
        }
        catch (Exception^ ex) {
            problemas->Add("Error al leer o escribir " + RUTA + ": " + ex->Message);
        }

        if (problemas->Count > 0) {
            MessageBox::Show(
                String::Join("\n", problemas->ToArray()) +
                "\n\nEl juego continuara con valores validos.",
                "Sinchi - " + RUTA,
                MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
    }

private:
    static array<String^>^ Claves()
    {
        return gcnew array<String^> {
            "VIDA_MAX", "DANO_CHASQUI", "VIDA_ARARIWA",
            "RONDAS_TOTALES_NIVEL2", "CANTIDAD_ARQUEROS_POR_RONDA", "VIDA_SACERDOTE"
        };
    }

    // Aplica un valor si la clave existe y esta en rango.
    // Devuelve nullptr si todo bien, o el texto del error.
    static String^ Asignar(String^ clave, int valor)
    {
        if (clave == "VIDA_MAX")                    return Aplicar(clave, valor, 50, 500, ::VIDA_MAX);
        if (clave == "DANO_CHASQUI")                return Aplicar(clave, valor, 1, 100, ::DANO_CHASQUI);
        if (clave == "VIDA_ARARIWA")                return Aplicar(clave, valor, 5, 300, ::VIDA_ARARIWA);
        if (clave == "RONDAS_TOTALES_NIVEL2")       return Aplicar(clave, valor, 1, 10, ::RONDAS_TOTALES_NIVEL2);
        if (clave == "CANTIDAD_ARQUEROS_POR_RONDA") return Aplicar(clave, valor, 0, 6, ::CANTIDAD_ARQUEROS_POR_RONDA);
        if (clave == "VIDA_SACERDOTE")              return Aplicar(clave, valor, 10, 1000, ::VIDA_SACERDOTE);
        return "Dato desconocido: " + clave;
    }

    static String^ Aplicar(String^ clave, int valor, int minimo, int maximo, int& destino)
    {
        if (valor < minimo || valor > maximo)
            return String::Format("{0}={1} esta fuera de rango ({2} a {3})", clave, valor, minimo, maximo);
        destino = valor;
        return nullptr;
    }

    static void Guardar()
    {
        StreamWriter^ escritor = gcnew StreamWriter(RUTA, false);
        try {
            escritor->WriteLine("# Sinchi - parametros de configuracion");
            escritor->WriteLine("# Formato: CLAVE=valor. El juego lo lee y lo reescribe al iniciar.");
            escritor->WriteLine(String::Format("VIDA_MAX={0}", ::VIDA_MAX));
            escritor->WriteLine(String::Format("DANO_CHASQUI={0}", ::DANO_CHASQUI));
            escritor->WriteLine(String::Format("VIDA_ARARIWA={0}", ::VIDA_ARARIWA));
            escritor->WriteLine(String::Format("RONDAS_TOTALES_NIVEL2={0}", ::RONDAS_TOTALES_NIVEL2));
            escritor->WriteLine(String::Format("CANTIDAD_ARQUEROS_POR_RONDA={0}", ::CANTIDAD_ARQUEROS_POR_RONDA));
            escritor->WriteLine(String::Format("VIDA_SACERDOTE={0}", ::VIDA_SACERDOTE));
        }
        finally {
            escritor->Close();
        }
    }
};
