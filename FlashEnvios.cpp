#include <iostream>
#include "clases_binario.h"

int main() {
    const char* rutaClientes = "clientes_prueba.dat";

    Cliente c1;
    if (c1.setId(1) &&
        c1.setCedula("V-12345678") &&
        c1.setNombre("Carlos Perez") &&
        c1.setTelefono("04141234567") &&
        c1.setDireccion("Barrio Obrero, Carrera 19")) {
        agregarRegistroBinario(rutaClientes, c1);
    }

    int idx = buscarIndiceActivoPorId<Cliente>(rutaClientes, 1);
    if (idx >= 0) {
        Cliente leido;
        if (leerRegistroEnIndice(rutaClientes, idx, leido) && leido.getId() == 1) {
            std::cout << "Cliente encontrado: " << leido.getNombre()
                      << " | Tel: " << leido.getTelefono() << "\n";

            leido.setTelefono("04249876543");
            sobrescribirEnIndice(rutaClientes, idx, leido);
        }
    }

    if (darBajaLogicaPorId<Cliente>(rutaClientes, 1)) {
        std::cout << "Baja logica aplicada correctamente al cliente ID 1.\n";
    }

    return 0;
}