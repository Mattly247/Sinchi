#include "MyForm.h"
#include "Configuracion.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute]
int main(array<String^>^ args) {
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);
	CConfiguracion::Cargar(); // lee y valida FILES/PARAMETERS.txt antes de crear los niveles
	CPuntajes::Validar();     // valida FILES/SCORES.bin (lo crea si no existe)
	JUEGOH2::MyForm^ ventana = gcnew JUEGOH2::MyForm();

	Application::Run(ventana);

	return 0;
}