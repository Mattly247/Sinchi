#include "MyForm.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute]
int main(array<String^>^ args) {
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);
	JUEGOH2::MyForm^ ventana = gcnew JUEGOH2::MyForm();

	Application::Run(ventana);

	return 0;
}