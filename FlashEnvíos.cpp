#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>

using namespace std;

// ============================================================================
// CONSTANTES Y NOMBRES DE ARCHIVOS
// ============================================================================
const char* FILE_CLIENTES     = "clientes.dat";
const char* FILE_REPARTIDORES = "repartidores.dat";
const char* FILE_ZONAS        = "zonas.dat";
const char* FILE_CATEGORIAS   = "categorias.dat";
const char* FILE_ENCOMIENDAS  = "encomiendas.dat";
const char* FILE_BITACORA     = "bitacora_diaria.csv";

// ============================================================================
// ESTRUCTURAS DE TAMAÑO FIJO PARA ARCHIVOS BINARIOS
// ============================================================================
struct Cliente {
    char cedula[20];
    char nombre[60];
    char telefono[25];
    char direccion[100];
    bool activo;
};

struct Repartidor {
    char cedula[20];
    char nombre[60];
    char placa[15];
    int  estado;           // 0 = Disponible, 1 = Ocupado
    int  zonaActualId;     // ID de zona donde se encuentra actualmente
    double sumaCalif;      // Acumulado de calificaciones recibidas
    int  totalCalif;       // Cantidad de calificaciones recibidas
    int  entregasHoy;      // Entregas completadas en la jornada actual
    char paqueteActual[24]; // Codigo de rastreo asignado si esta ocupado
    bool activo;

    double promedioCalificacion() const {
        return (totalCalif > 0) ? (sumaCalif / totalCalif) : 5.0;
    }
};

struct Zona {
    int  id;
    char nombre[50];
    double tarifaBase;
    int  recepcionesHoy;   // Cantidad de paquetes recibidos (destino) en el dia
    bool activo;
};

struct Categoria {
    int  id;
    char descripcion[50];
    double recargo;
    bool activo;
};

struct Encomienda {
    char codigo[24];
    char cedulaRemitente[20];
    char destinatario[60];
    int  zonaOrigenId;
    int  zonaDestinoId;
    int  categoriaId;
    char repartidorCedula[20];
    double costoTotal;
    int  estado;           // 0 = En espera, 1 = En transito, 2 = Entregado, 3 = Devuelto
    bool registradaHoy;
    char fechaHora[24];
};

// ============================================================================
// UTILIDADES DE CONSOLA, CADENAS Y FECHA/HORA
// ============================================================================
void limpiarBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void pausar() {
    cout << "\nPresione ENTER para continuar...";
    cin.get();
}

void copiarSeguro(char* destino, const string& origen, size_t tam) {
    strncpy(destino, origen.c_str(), tam - 1);
    destino[tam - 1] = '\0';
}

string leerLinea(const string& prompt, bool permitirVacio = false) {
    string linea;
    while (true) {
        cout << prompt;
        getline(cin, linea);
        if (!linea.empty() || permitirVacio) {
            return linea;
        }
        cout << "  [!] Este campo no puede quedar vacio.\n";
    }
}

int leerEntero(const string& prompt, int minVal = numeric_limits<int>::min(), int maxVal = numeric_limits<int>::max()) {
    int valor;
    while (true) {
        cout << prompt;
        if (cin >> valor) {
            limpiarBuffer();
            if (valor >= minVal && valor <= maxVal) {
                return valor;
            }
            cout << "  [!] Ingrese un numero entre " << minVal << " y " << maxVal << ".\n";
        } else {
            cout << "  [!] Entrada invalida. Ingrese un numero entero.\n";
            limpiarBuffer();
        }
    }
}

double leerDouble(const string& prompt, double minVal = 0.0) {
    double valor;
    while (true) {
        cout << prompt;
        if (cin >> valor) {
            limpiarBuffer();
            if (valor >= minVal) {
                return valor;
            }
            cout << "  [!] Ingrese un monto mayor o igual a " << fixed << setprecision(2) << minVal << ".\n";
        } else {
            cout << "  [!] Entrada invalida. Ingrese un monto numerico.\n";
            limpiarBuffer();
        }
    }
}

string fechaHoraActual() {
    time_t ahora = time(nullptr);
    tm* t = localtime(&ahora);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    return string(buf);
}

string timestampArchivo() {
    time_t ahora = time(nullptr);
    tm* t = localtime(&ahora);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", t);
    return string(buf);
}

const char* nombreEstadoEncomienda(int estado) {
    switch (estado) {
        case 0: return "En espera";
        case 1: return "En transito";
        case 2: return "Entregado";
        case 3: return "Devuelto";
        default: return "Desconocido";
    }
}

// ============================================================================
// OPERACIONES GENÉRICAS SOBRE ARCHIVOS BINARIOS
// ============================================================================
template <typename T>
void inicializarArchivoSiNoExiste(const char* nombreArchivo) {
    ifstream in(nombreArchivo, ios::binary);
    if (!in.good()) {
        ofstream out(nombreArchivo, ios::binary | ios::app);
        out.close();
    }
}

template <typename T>
vector<T> cargarTodos(const char* nombreArchivo) {
    vector<T> lista;
    ifstream in(nombreArchivo, ios::binary);
    if (!in) return lista;

    T item;
    while (in.read(reinterpret_cast<char*>(&item), sizeof(T))) {
        lista.push_back(item);
    }
    return lista;
}

template <typename T>
bool sobrescribirTodos(const char* nombreArchivo, const vector<T>& lista) {
    ofstream out(nombreArchivo, ios::binary | ios::trunc);
    if (!out) return false;
    for (const auto& item : lista) {
        out.write(reinterpret_cast<const char*>(&item), sizeof(T));
    }
    return out.good();
}

template <typename T>
bool anexarRegistro(const char* nombreArchivo, const T& item) {
    ofstream out(nombreArchivo, ios::binary | ios::app);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(&item), sizeof(T));
    return out.good();
}

template <typename T>
bool actualizarEnPosicion(const char* nombreArchivo, size_t indice, const T& item) {
    fstream file(nombreArchivo, ios::binary | ios::in | ios::out);
    if (!file) return false;
    file.seekp(static_cast<streamoff>(indice * sizeof(T)), ios::beg);
    file.write(reinterpret_cast<const char*>(&item), sizeof(T));
    return file.good();
}

void registrarBitacora(const string& evento, const string& codigoEnvio, const string& detalle, double monto = 0.0) {
    bool existe = ifstream(FILE_BITACORA).good();
    ofstream out(FILE_BITACORA, ios::app);
    if (!out) return;
    if (!existe) {
        out << "FechaHora,Evento,CodigoEncomienda,MontoUSD,Detalle\n";
    }
    out << fechaHoraActual() << ","
        << evento << ","
        << codigoEnvio << ","
        << fixed << setprecision(2) << monto << ","
        << "\"" << detalle << "\"\n";
}

// ============================================================================
// BÚSQUEDAS AUXILIARES
// ============================================================================
int buscarIndiceCliente(const vector<Cliente>& lista, const string& cedula) {
    for (size_t i = 0; i < lista.size(); ++i) {
        if (lista[i].activo && cedula == lista[i].cedula) return static_cast<int>(i);
    }
    return -1;
}

int buscarIndiceRepartidor(const vector<Repartidor>& lista, const string& cedula) {
    for (size_t i = 0; i < lista.size(); ++i) {
        if (lista[i].activo && cedula == lista[i].cedula) return static_cast<int>(i);
    }
    return -1;
}

int buscarIndiceZona(const vector<Zona>& lista, int id) {
    for (size_t i = 0; i < lista.size(); ++i) {
        if (lista[i].activo && lista[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

int buscarIndiceCategoria(const vector<Categoria>& lista, int id) {
    for (size_t i = 0; i < lista.size(); ++i) {
        if (lista[i].activo && lista[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

string nombreZonaPorId(const vector<Zona>& zonas, int id) {
    int idx = buscarIndiceZona(zonas, id);
    return (idx >= 0) ? string(zonas[idx].nombre) : ("Zona #" + to_string(id));
}

string nombreCategoriaPorId(const vector<Categoria>& cats, int id) {
    int idx = buscarIndiceCategoria(cats, id);
    return (idx >= 0) ? string(cats[idx].descripcion) : ("Categoria #" + to_string(id));
}

// ============================================================================
// 1. GESTIÓN DE CLIENTES
// ============================================================================
void agregarCliente() {
    auto lista = cargarTodos<Cliente>(FILE_CLIENTES);
    string cedula = leerLinea("Cedula del cliente: ");
    if (buscarIndiceCliente(lista, cedula) >= 0) {
        cout << "  [!] Ya existe un cliente activo con esa cedula.\n";
        return;
    }

    Cliente c{};
    copiarSeguro(c.cedula, cedula, sizeof(c.cedula));
    copiarSeguro(c.nombre, leerLinea("Nombre completo: "), sizeof(c.nombre));
    copiarSeguro(c.telefono, leerLinea("Telefono: "), sizeof(c.telefono));
    copiarSeguro(c.direccion, leerLinea("Direccion principal (San Cristobal): "), sizeof(c.direccion));
    c.activo = true;

    if (anexarRegistro(FILE_CLIENTES, c)) {
        cout << "  [OK] Cliente registrado exitosamente.\n";
    } else {
        cout << "  [X] Error al guardar cliente.\n";
    }
}

void modificarCliente() {
    auto lista = cargarTodos<Cliente>(FILE_CLIENTES);
    string cedula = leerLinea("Ingrese cedula del cliente a modificar: ");
    int idx = buscarIndiceCliente(lista, cedula);
    if (idx < 0) {
        cout << "  [!] Cliente no encontrado.\n";
        return;
    }

    Cliente& c = lista[idx];
    cout << "Editando a " << c.nombre << " (deje vacio para conservar el valor actual):\n";
    string tmp;
    tmp = leerLinea("Nuevo nombre [" + string(c.nombre) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(c.nombre, tmp, sizeof(c.nombre));

    tmp = leerLinea("Nuevo telefono [" + string(c.telefono) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(c.telefono, tmp, sizeof(c.telefono));

    tmp = leerLinea("Nueva direccion [" + string(c.direccion) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(c.direccion, tmp, sizeof(c.direccion));

    if (actualizarEnPosicion(FILE_CLIENTES, static_cast<size_t>(idx), c)) {
        cout << "  [OK] Cliente actualizado.\n";
    }
}

void consultarClientes() {
    auto lista = cargarTodos<Cliente>(FILE_CLIENTES);
    cout << "\n--- LISTADO DE CLIENTES ACTIVOS ---\n";
    int count = 0;
    for (const auto& c : lista) {
        if (!c.activo) continue;
        cout << "Cedula: " << c.cedula
             << " | Nombre: " << c.nombre
             << " | Tel: " << c.telefono
             << " | Dir: " << c.direccion << "\n";
        count++;
    }
    if (count == 0) cout << "No hay clientes registrados.\n";
}

void eliminarCliente() {
    auto lista = cargarTodos<Cliente>(FILE_CLIENTES);
    string cedula = leerLinea("Ingrese cedula del cliente a eliminar: ");
    int idx = buscarIndiceCliente(lista, cedula);
    if (idx < 0) {
        cout << "  [!] Cliente no encontrado.\n";
        return;
    }
    lista[idx].activo = false;
    if (actualizarEnPosicion(FILE_CLIENTES, static_cast<size_t>(idx), lista[idx])) {
        cout << "  [OK] Cliente dado de baja.\n";
    }
}

void menuGestionClientes() {
    int op;
    do {
        cout << "\n=== GESTION DE CLIENTES ===\n"
             << "1. Agregar\n2. Modificar\n3. Consultar\n4. Eliminar\n0. Volver\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: agregarCliente(); break;
            case 2: modificarCliente(); break;
            case 3: consultarClientes(); break;
            case 4: eliminarCliente(); break;
        }
        if (op != 0) pausar();
    } while (op != 0);
}

// ============================================================================
// 2. GESTIÓN DE REPARTIDORES
// ============================================================================
void agregarRepartidor() {
    auto lista = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);
    string cedula = leerLinea("Cedula del repartidor: ");
    if (buscarIndiceRepartidor(lista, cedula) >= 0) {
        cout << "  [!] Ya existe un repartidor activo con esa cedula.\n";
        return;
    }

    Repartidor r{};
    copiarSeguro(r.cedula, cedula, sizeof(r.cedula));
    copiarSeguro(r.nombre, leerLinea("Nombre del motorizado: "), sizeof(r.nombre));
    copiarSeguro(r.placa, leerLinea("Placa de la moto: "), sizeof(r.placa));
    r.estado = 0; // Disponible
    r.zonaActualId = (!zonas.empty()) ? zonas[0].id : 0;
    r.sumaCalif = 5.0;
    r.totalCalif = 1; // Calificacion inicial base 5.0
    r.entregasHoy = 0;
    copiarSeguro(r.paqueteActual, "NINGUNO", sizeof(r.paqueteActual));
    r.activo = true;

    if (anexarRegistro(FILE_REPARTIDORES, r)) {
        cout << "  [OK] Repartidor registrado exitosamente.\n";
    }
}

void modificarRepartidor() {
    auto lista = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    string cedula = leerLinea("Ingrese cedula del repartidor a modificar: ");
    int idx = buscarIndiceRepartidor(lista, cedula);
    if (idx < 0) {
        cout << "  [!] Repartidor no encontrado.\n";
        return;
    }

    Repartidor& r = lista[idx];
    string tmp = leerLinea("Nuevo nombre [" + string(r.nombre) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(r.nombre, tmp, sizeof(r.nombre));

    tmp = leerLinea("Nueva placa [" + string(r.placa) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(r.placa, tmp, sizeof(r.placa));

    int est = leerEntero("Estado (0=Disponible, 1=Ocupado) [" + to_string(r.estado) + "]: ", 0, 1);
    r.estado = est;

    if (actualizarEnPosicion(FILE_REPARTIDORES, static_cast<size_t>(idx), r)) {
        cout << "  [OK] Repartidor actualizado.\n";
    }
}

void consultarRepartidores() {
    auto lista = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);
    cout << "\n--- LISTADO DE REPARTIDORES ACTIVOS ---\n";
    int count = 0;
    for (const auto& r : lista) {
        if (!r.activo) continue;
        cout << "Cedula: " << r.cedula
             << " | Nombre: " << r.nombre
             << " | Placa: " << r.placa
             << " | Estado: " << (r.estado == 0 ? "Disponible" : "Ocupado")
             << " | Zona: " << nombreZonaPorId(zonas, r.zonaActualId)
             << " | Calificacion: " << fixed << setprecision(2) << r.promedioCalificacion()
             << " | Entregas hoy: " << r.entregasHoy << "\n";
        count++;
    }
    if (count == 0) cout << "No hay repartidores registrados.\n";
}

void eliminarRepartidor() {
    auto lista = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    string cedula = leerLinea("Ingrese cedula del repartidor a eliminar: ");
    int idx = buscarIndiceRepartidor(lista, cedula);
    if (idx < 0) {
        cout << "  [!] Repartidor no encontrado.\n";
        return;
    }
    if (lista[idx].estado == 1) {
        cout << "  [!] No se puede eliminar un repartidor que actualmente tiene un envio en curso.\n";
        return;
    }
    lista[idx].activo = false;
    if (actualizarEnPosicion(FILE_REPARTIDORES, static_cast<size_t>(idx), lista[idx])) {
        cout << "  [OK] Repartidor eliminado.\n";
    }
}

void menuGestionRepartidores() {
    int op;
    do {
        cout << "\n=== GESTION DE REPARTIDORES ===\n"
             << "1. Agregar\n2. Modificar\n3. Consultar\n4. Eliminar\n0. Volver\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: agregarRepartidor(); break;
            case 2: modificarRepartidor(); break;
            case 3: consultarRepartidores(); break;
            case 4: eliminarRepartidor(); break;
        }
        if (op != 0) pausar();
    } while (op != 0);
}

// ============================================================================
// 3. GESTIÓN DE ZONAS DE COBERTURA
// ============================================================================
void agregarZona() {
    auto lista = cargarTodos<Zona>(FILE_ZONAS);
    int id = leerEntero("ID de zona: ", 1);
    if (buscarIndiceZona(lista, id) >= 0) {
        cout << "  [!] Ya existe una zona activa con ese ID.\n";
        return;
    }

    Zona z{};
    z.id = id;
    copiarSeguro(z.nombre, leerLinea("Nombre de la zona (ej. Barrio Obrero, Centro): "), sizeof(z.nombre));
    z.tarifaBase = leerDouble("Tarifa base de envio ($): ", 0.10);
    z.recepcionesHoy = 0;
    z.activo = true;

    if (anexarRegistro(FILE_ZONAS, z)) {
        cout << "  [OK] Zona registrada.\n";
    }
}

void modificarZona() {
    auto lista = cargarTodos<Zona>(FILE_ZONAS);
    int id = leerEntero("ID de zona a modificar: ", 1);
    int idx = buscarIndiceZona(lista, id);
    if (idx < 0) {
        cout << "  [!] Zona no encontrada.\n";
        return;
    }

    Zona& z = lista[idx];
    string tmp = leerLinea("Nuevo nombre [" + string(z.nombre) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(z.nombre, tmp, sizeof(z.nombre));

    cout << "Tarifa base actual: " << fixed << setprecision(2) << z.tarifaBase << "\n";
    char resp = leerLinea("Desea cambiar la tarifa base? (s/n): ")[0];
    if (resp == 's' || resp == 'S') {
        z.tarifaBase = leerDouble("Nueva tarifa base ($): ", 0.10);
    }

    if (actualizarEnPosicion(FILE_ZONAS, static_cast<size_t>(idx), z)) {
        cout << "  [OK] Zona actualizada.\n";
    }
}

void consultarZonas() {
    auto lista = cargarTodos<Zona>(FILE_ZONAS);
    cout << "\n--- ZONAS DE COBERTURA ACTIVAS ---\n";
    int count = 0;
    for (const auto& z : lista) {
        if (!z.activo) continue;
        cout << "ID: " << z.id
             << " | Zona: " << z.nombre
             << " | Tarifa base: $" << fixed << setprecision(2) << z.tarifaBase
             << " | Recepciones hoy: " << z.recepcionesHoy << "\n";
        count++;
    }
    if (count == 0) cout << "No hay zonas registradas.\n";
}

void eliminarZona() {
    auto lista = cargarTodos<Zona>(FILE_ZONAS);
    int id = leerEntero("ID de zona a eliminar: ", 1);
    int idx = buscarIndiceZona(lista, id);
    if (idx < 0) {
        cout << "  [!] Zona no encontrada.\n";
        return;
    }
    lista[idx].activo = false;
    if (actualizarEnPosicion(FILE_ZONAS, static_cast<size_t>(idx), lista[idx])) {
        cout << "  [OK] Zona eliminada.\n";
    }
}

void menuGestionZonas() {
    int op;
    do {
        cout << "\n=== GESTION DE ZONAS DE COBERTURA ===\n"
             << "1. Agregar\n2. Modificar\n3. Consultar\n4. Eliminar\n0. Volver\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: agregarZona(); break;
            case 2: modificarZona(); break;
            case 3: consultarZonas(); break;
            case 4: eliminarZona(); break;
        }
        if (op != 0) pausar();
    } while (op != 0);
}

// ============================================================================
// 4. GESTIÓN DE CATEGORÍAS / TARIFAS POR TIPO DE PAQUETE
// ============================================================================
void agregarCategoria() {
    auto lista = cargarTodos<Categoria>(FILE_CATEGORIAS);
    int id = leerEntero("ID de categoria: ", 1);
    if (buscarIndiceCategoria(lista, id) >= 0) {
        cout << "  [!] Ya existe una categoria activa con ese ID.\n";
        return;
    }

    Categoria c{};
    c.id = id;
    copiarSeguro(c.descripcion, leerLinea("Descripcion (ej. Documentos, Paquete Pequeno): "), sizeof(c.descripcion));
    c.recargo = leerDouble("Recargo adicional ($): ", 0.0);
    c.activo = true;

    if (anexarRegistro(FILE_CATEGORIAS, c)) {
        cout << "  [OK] Categoria registrada.\n";
    }
}

void modificarCategoria() {
    auto lista = cargarTodos<Categoria>(FILE_CATEGORIAS);
    int id = leerEntero("ID de categoria a modificar: ", 1);
    int idx = buscarIndiceCategoria(lista, id);
    if (idx < 0) {
        cout << "  [!] Categoria no encontrada.\n";
        return;
    }

    Categoria& c = lista[idx];
    string tmp = leerLinea("Nueva descripcion [" + string(c.descripcion) + "]: ", true);
    if (!tmp.empty()) copiarSeguro(c.descripcion, tmp, sizeof(c.descripcion));

    char resp = leerLinea("Desea cambiar el recargo adicional? (s/n): ")[0];
    if (resp == 's' || resp == 'S') {
        c.recargo = leerDouble("Nuevo recargo ($): ", 0.0);
    }

    if (actualizarEnPosicion(FILE_CATEGORIAS, static_cast<size_t>(idx), c)) {
        cout << "  [OK] Categoria actualizada.\n";
    }
}

void consultarCategorias() {
    auto lista = cargarTodos<Categoria>(FILE_CATEGORIAS);
    cout << "\n--- CATEGORIAS DE PAQUETES ACTIVAS ---\n";
    int count = 0;
    for (const auto& c : lista) {
        if (!c.activo) continue;
        cout << "ID: " << c.id
             << " | Tipo/Peso: " << c.descripcion
             << " | Recargo: $" << fixed << setprecision(2) << c.recargo << "\n";
        count++;
    }
    if (count == 0) cout << "No hay categorias registradas.\n";
}

void eliminarCategoria() {
    auto lista = cargarTodos<Categoria>(FILE_CATEGORIAS);
    int id = leerEntero("ID de categoria a eliminar: ", 1);
    int idx = buscarIndiceCategoria(lista, id);
    if (idx < 0) {
        cout << "  [!] Categoria no encontrada.\n";
        return;
    }
    lista[idx].activo = false;
    if (actualizarEnPosicion(FILE_CATEGORIAS, static_cast<size_t>(idx), lista[idx])) {
        cout << "  [OK] Categoria eliminada.\n";
    }
}

void menuGestionCategorias() {
    int op;
    do {
        cout << "\n=== GESTION DE CATEGORIAS DE PAQUETE ===\n"
             << "1. Agregar\n2. Modificar\n3. Consultar\n4. Eliminar\n0. Volver\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: agregarCategoria(); break;
            case 2: modificarCategoria(); break;
            case 3: consultarCategorias(); break;
            case 4: eliminarCategoria(); break;
        }
        if (op != 0) pausar();
    } while (op != 0);
}

// ============================================================================
// OPERACIONES DIARIAS (5, 6, 7, 8 + INICIO DE JORNADA)
// ============================================================================
void iniciarJornadaAleatoria() {
    auto repartidores = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);

    vector<int> idsZonasActivas;
    for (const auto& z : zonas) {
        if (z.activo) idsZonasActivas.push_back(z.id);
    }

    if (idsZonasActivas.empty()) {
        cout << "  [!] No hay zonas activas para distribuir repartidores.\n";
        return;
    }

    int distribuidos = 0;
    for (auto& r : repartidores) {
        if (!r.activo) continue;
        int idxZona = rand() % static_cast<int>(idsZonasActivas.size());
        r.zonaActualId = idsZonasActivas[idxZona];
        r.estado = 0; // Disponible
        r.entregasHoy = 0;
        copiarSeguro(r.paqueteActual, "NINGUNO", sizeof(r.paqueteActual));
        distribuidos++;
    }

    for (auto& z : zonas) {
        if (z.activo) z.recepcionesHoy = 0;
    }

    sobrescribirTodos(FILE_REPARTIDORES, repartidores);
    sobrescribirTodos(FILE_ZONAS, zonas);

    cout << "\n  [OK] Jornada iniciada. Se distribuyeron " << distribuidos
         << " repartidores activos en " << idsZonasActivas.size() << " zonas de forma aleatoria.\n";
    for (const auto& r : repartidores) {
        if (!r.activo) continue;
        cout << "    - " << r.nombre << " (" << r.placa << ") -> Zona: "
             << nombreZonaPorId(zonas, r.zonaActualId) << " [Disponible]\n";
    }
    registrarBitacora("INICIO_JORNADA", "-", "Distribucion aleatoria de repartidores activos", 0.0);
}

string generarCodigoRastreo() {
    static int contador = 1000;
    contador++;
    char buf[24];
    snprintf(buf, sizeof(buf), "FE-%d-%d", static_cast<int>(time(nullptr) % 100000), contador);
    return string(buf);
}

void asignarRepartidorAEncomienda(Encomienda& env, vector<Repartidor>& repartidores, const vector<Zona>& zonas) {
    vector<int> indicesCandidatos;
    for (size_t i = 0; i < repartidores.size(); ++i) {
        const auto& r = repartidores[i];
        if (r.activo && r.estado == 0 && r.zonaActualId == env.zonaOrigenId) {
            indicesCandidatos.push_back(static_cast<int>(i));
        }
    }

    if (indicesCandidatos.empty()) {
        env.estado = 0; // En espera
        copiarSeguro(env.repartidorCedula, "SIN_ASIGNAR", sizeof(env.repartidorCedula));
        cout << "\n  [!] NO HAY REPARTIDORES DISPONIBLES en la zona de origen ("
             << nombreZonaPorId(zonas, env.zonaOrigenId) << ").\n"
             << "      Negacion de despacho inmediato: el paquete queda EN ESPERA. Reintente mas tarde.\n";
        registrarBitacora("EN_ESPERA", env.codigo, "Sin repartidor disponible en zona origen", env.costoTotal);
        return;
    }

    cout << "\n--- REPARTIDORES DISPONIBLES EN " << nombreZonaPorId(zonas, env.zonaOrigenId) << " ---\n";
    for (size_t i = 0; i < indicesCandidatos.size(); ++i) {
        const auto& r = repartidores[indicesCandidatos[i]];
        cout << (i + 1) << ". " << r.nombre
             << " | Placa: " << r.placa
             << " | Calificacion promedio: " << fixed << setprecision(2) << r.promedioCalificacion() << "\n";
    }

    int eleccion = leerEntero("Seleccione el numero de repartidor a asignar: ", 1, static_cast<int>(indicesCandidatos.size()));
    Repartidor& elegido = repartidores[indicesCandidatos[static_cast<size_t>(eleccion - 1)]];

    elegido.estado = 1; // Ocupado
    copiarSeguro(elegido.paqueteActual, env.codigo, sizeof(elegido.paqueteActual));
    copiarSeguro(env.repartidorCedula, elegido.cedula, sizeof(env.repartidorCedula));
    env.estado = 1; // En transito

    sobrescribirTodos(FILE_REPARTIDORES, repartidores);

    cout << "  [OK] Asignado a " << elegido.nombre << " (" << elegido.placa << "). Estado del envio: En transito.\n";
    registrarBitacora("DESPACHO_EN_TRANSITO", env.codigo,
                      "Asignado a " + string(elegido.nombre) + " (" + string(elegido.placa) + ")", env.costoTotal);
}

void registrarYDespacharEncomienda() {
    auto clientes = cargarTodos<Cliente>(FILE_CLIENTES);
    auto repartidores = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);
    auto categorias = cargarTodos<Categoria>(FILE_CATEGORIAS);

    string cedRem = leerLinea("Cedula del cliente remitente: ");
    int idxCli = buscarIndiceCliente(clientes, cedRem);
    if (idxCli < 0) {
        cout << "  [!] Cliente no registrado. Registre al cliente primero en Gestion de Clientes.\n";
        return;
    }

    consultarZonas();
    int idOrigen = leerEntero("ID de zona de ORIGEN: ", 1);
    int idxZOrig = buscarIndiceZona(zonas, idOrigen);
    if (idxZOrig < 0) {
        cout << "  [!] Zona de origen invalida.\n";
        return;
    }

    int idDestino = leerEntero("ID de zona de DESTINO: ", 1);
    int idxZDest = buscarIndiceZona(zonas, idDestino);
    if (idxZDest < 0) {
        cout << "  [!] Zona de destino invalida.\n";
        return;
    }

    consultarCategorias();
    int idCat = leerEntero("ID de categoria del paquete: ", 1);
    int idxCat = buscarIndiceCategoria(categorias, idCat);
    if (idxCat < 0) {
        cout << "  [!] Categoria invalida.\n";
        return;
    }

    string destinatario = leerLinea("Nombre del destinatario: ");

    Encomienda env{};
    string cod = generarCodigoRastreo();
    copiarSeguro(env.codigo, cod, sizeof(env.codigo));
    copiarSeguro(env.cedulaRemitente, cedRem, sizeof(env.cedulaRemitente));
    copiarSeguro(env.destinatario, destinatario, sizeof(env.destinatario));
    env.zonaOrigenId = idOrigen;
    env.zonaDestinoId = idDestino;
    env.categoriaId = idCat;
    env.costoTotal = zonas[idxZDest].tarifaBase + categorias[idxCat].recargo;
    env.registradaHoy = true;
    copiarSeguro(env.fechaHora, fechaHoraActual(), sizeof(env.fechaHora));

    // Incrementar demanda de recepcion en zona destino
    zonas[idxZDest].recepcionesHoy++;
    sobrescribirTodos(FILE_ZONAS, zonas);

    cout << "\n--- RESUMEN DE ENCOMIENDA ---\n"
         << "Codigo de rastreo: " << env.codigo << "\n"
         << "Remitente: " << clientes[idxCli].nombre << " (" << env.cedulaRemitente << ")\n"
         << "Destinatario: " << env.destinatario << "\n"
         << "Ruta: " << zonas[idxZOrig].nombre << " -> " << zonas[idxZDest].nombre << "\n"
         << "Categoria: " << categorias[idxCat].descripcion << "\n"
         << "Costo total: $" << fixed << setprecision(2) << env.costoTotal
         << " (Base $" << zonas[idxZDest].tarifaBase << " + Recargo $" << categorias[idxCat].recargo << ")\n";

    asignarRepartidorAEncomienda(env, repartidores, zonas);
    anexarRegistro(FILE_ENCOMIENDAS, env);
}

void actualizarEstadoEntrega() {
    auto encomiendas = cargarTodos<Encomienda>(FILE_ENCOMIENDAS);
    auto repartidores = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);

    string codigo = leerLinea("Ingrese codigo de rastreo: ");
    int idxEnv = -1;
    for (size_t i = 0; i < encomiendas.size(); ++i) {
        if (codigo == encomiendas[i].codigo) {
            idxEnv = static_cast<int>(i);
            break;
        }
    }

    if (idxEnv < 0) {
        cout << "  [!] Codigo de rastreo no encontrado.\n";
        return;
    }

    Encomienda& env = encomiendas[idxEnv];
    cout << "Encomienda " << env.codigo << " | Estado actual: " << nombreEstadoEncomienda(env.estado)
         << " | Destino: " << nombreZonaPorId(zonas, env.zonaDestinoId) << "\n";

    if (env.estado == 0) {
        cout << "La encomienda esta EN ESPERA. Desea intentar asignar un repartidor ahora? (s/n): ";
        char r;
        cin >> r;
        limpiarBuffer();
        if (r == 's' || r == 'S') {
            asignarRepartidorAEncomienda(env, repartidores, zonas);
            sobrescribirTodos(FILE_ENCOMIENDAS, encomiendas);
        }
        return;
    }

    if (env.estado != 1) {
        cout << "  [!] Esta encomienda ya fue finalizada (" << nombreEstadoEncomienda(env.estado) << ").\n";
        return;
    }

    cout << "Nuevo estado:\n1. Entregado\n2. Devuelto\n";
    int sel = leerEntero("Seleccione: ", 1, 2);
    int nuevoEstado = (sel == 1) ? 2 : 3;
    env.estado = nuevoEstado;

    int idxRep = buscarIndiceRepartidor(repartidores, env.repartidorCedula);
    if (idxRep >= 0) {
        Repartidor& rep = repartidores[idxRep];
        rep.zonaActualId = env.zonaDestinoId;
        rep.estado = 0; // Disponible nuevamente
        copiarSeguro(rep.paqueteActual, "NINGUNO", sizeof(rep.paqueteActual));

        if (nuevoEstado == 2) {
            rep.entregasHoy++;
            double calif = leerDouble("Calificacion del servicio para el repartidor (1.0 a 5.0): ", 1.0);
            if (calif > 5.0) calif = 5.0;
            rep.sumaCalif += calif;
            rep.totalCalif++;
        }
        sobrescribirTodos(FILE_REPARTIDORES, repartidores);
    }

    sobrescribirTodos(FILE_ENCOMIENDAS, encomiendas);

    cout << "  [OK] Estado actualizado a " << nombreEstadoEncomienda(nuevoEstado)
         << ". Repartidor reubicado en " << nombreZonaPorId(zonas, env.zonaDestinoId)
         << " y marcado como Disponible.\n";

    registrarBitacora(nuevoEstado == 2 ? "ENTREGADO" : "DEVUELTO",
                      env.codigo,
                      "Destino: " + nombreZonaPorId(zonas, env.zonaDestinoId),
                      nuevoEstado == 2 ? env.costoTotal : 0.0);
}

void consultarYRastrearEncomiendas() {
    auto encomiendas = cargarTodos<Encomienda>(FILE_ENCOMIENDAS);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);
    auto categorias = cargarTodos<Categoria>(FILE_CATEGORIAS);

    cout << "\n1. Buscar por codigo de rastreo\n2. Buscar por cedula de cliente remitente\n";
    int op = leerEntero("Opcion: ", 1, 2);
    string criterio = (op == 1) ? leerLinea("Codigo de rastreo: ") : leerLinea("Cedula del cliente: ");

    int encontrados = 0;
    for (const auto& env : encomiendas) {
        bool coincide = (op == 1) ? (criterio == env.codigo) : (criterio == env.cedulaRemitente);
        if (coincide) {
            encontrados++;
            cout << "\n----------------------------------------\n"
                 << "Codigo: " << env.codigo << " | Fecha: " << env.fechaHora << "\n"
                 << "Remitente CI: " << env.cedulaRemitente << " | Destinatario: " << env.destinatario << "\n"
                 << "Ruta: " << nombreZonaPorId(zonas, env.zonaOrigenId)
                 << " -> " << nombreZonaPorId(zonas, env.zonaDestinoId) << "\n"
                 << "Categoria: " << nombreCategoriaPorId(categorias, env.categoriaId)
                 << " | Costo: $" << fixed << setprecision(2) << env.costoTotal << "\n"
                 << "Repartidor CI: " << env.repartidorCedula
                 << " | Estado actual: " << nombreEstadoEncomienda(env.estado) << "\n";
        }
    }

    if (encontrados == 0) {
        cout << "  [!] No se encontraron encomiendas con ese criterio.\n";
    }
}

void menuOperacionesDiarias() {
    int op;
    do {
        cout << "\n=== OPERACIONES DIARIAS (FLASHENVIOS) ===\n"
             << "1. Iniciar dia (Distribuir repartidores aleatoriamente y habilitar)\n"
             << "2. Registrar y despachar encomienda\n"
             << "3. Actualizar estado y entrega de paquete\n"
             << "4. Consulta y rastreo de encomiendas\n"
             << "0. Volver al menu principal\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: iniciarJornadaAleatoria(); break;
            case 2: registrarYDespacharEncomienda(); break;
            case 3: actualizarEstadoEntrega(); break;
            case 4: consultarYRastrearEncomiendas(); break;
        }
        if (op != 0) pausar();
    } while (op != 0);
}

// ============================================================================
// CIERRE DE JORNADA (REPORTE .TXT EN PANTALLA Y ARCHIVO)
// ============================================================================
void generarReporteCierreJornada() {
    auto encomiendas = cargarTodos<Encomienda>(FILE_ENCOMIENDAS);
    auto repartidores = cargarTodos<Repartidor>(FILE_REPARTIDORES);
    auto zonas = cargarTodos<Zona>(FILE_ZONAS);

    double ingresosDia = 0.0;
    vector<Encomienda> pendientes;

    for (const auto& env : encomiendas) {
        if (env.registradaHoy && env.estado == 2) { // Entregado hoy
            ingresosDia += env.costoTotal;
        }
        if (env.estado == 0 || env.estado == 1) { // En espera o En transito
            pendientes.push_back(env);
        }
    }

    vector<Repartidor> topRep;
    for (const auto& r : repartidores) {
        if (r.activo) topRep.push_back(r);
    }
    sort(topRep.begin(), topRep.end(), [](const Repartidor& a, const Repartidor& b) {
        if (a.entregasHoy != b.entregasHoy) return a.entregasHoy > b.entregasHoy;
        return a.promedioCalificacion() > b.promedioCalificacion();
    });

    vector<Zona> topZonas;
    for (const auto& z : zonas) {
        if (z.activo) topZonas.push_back(z);
    }
    sort(topZonas.begin(), topZonas.end(), [](const Zona& a, const Zona& b) {
        return a.recepcionesHoy > b.recepcionesHoy;
    });

    string nombreArchivo = "cierre_jornada_" + timestampArchivo() + ".txt";
    ofstream rep(nombreArchivo);

    auto escribirAmbasSalidas = [&](const string& texto) {
        cout << texto;
        if (rep.is_open()) rep << texto;
    };

    escribirAmbasSalidas("\n============================================================\n");
    escribirAmbasSalidas("        REPORTE DE CIERRE DE JORNADA - FLASHENVIOS\n");
    escribirAmbasSalidas("              San Cristobal - Estado Tachira\n");
    escribirAmbasSalidas("Fecha/Hora generacion: " + fechaHoraActual() + "\n");
    escribirAmbasSalidas("============================================================\n\n");

    char bufIngreso[128];
    snprintf(bufIngreso, sizeof(bufIngreso), "1. TOTAL DE INGRESOS RECAUDADOS EN EL DIA: $%.2f\n\n", ingresosDia);
    escribirAmbasSalidas(bufIngreso);

    escribirAmbasSalidas("2. TOP 3 REPARTIDORES CON MAYOR CANTIDAD DE ENTREGAS:\n");
    int limiteRep = min(3, static_cast<int>(topRep.size()));
    if (limiteRep == 0) {
        escribirAmbasSalidas("   Sin repartidores registrados.\n");
    } else {
        for (int i = 0; i < limiteRep; ++i) {
            char linea[220];
            snprintf(linea, sizeof(linea), "   %d. %s (%s) - Entregas hoy: %d | Calificacion: %.2f\n",
                     i + 1, topRep[i].nombre, topRep[i].placa,
                     topRep[i].entregasHoy, topRep[i].promedioCalificacion());
            escribirAmbasSalidas(linea);
        }
    }
    escribirAmbasSalidas("\n");

    escribirAmbasSalidas("3. ZONAS CON MAYOR DEMANDA DE RECEPCION DE PAQUETES:\n");
    if (topZonas.empty()) {
        escribirAmbasSalidas("   Sin zonas registradas.\n");
    } else {
        for (size_t i = 0; i < topZonas.size(); ++i) {
            char linea[200];
            snprintf(linea, sizeof(linea), "   %zu. %s (ID %d) - Paquetes recibidos hoy: %d\n",
                     i + 1, topZonas[i].nombre, topZonas[i].id, topZonas[i].recepcionesHoy);
            escribirAmbasSalidas(linea);
        }
    }
    escribirAmbasSalidas("\n");

    escribirAmbasSalidas("4. ENCOMIENDAS PENDIENTES (EN TRANSITO / EN ESPERA):\n");
    if (pendientes.empty()) {
        escribirAmbasSalidas("   No hay encomiendas pendientes al cierre.\n");
    } else {
        for (const auto& p : pendientes) {
            char linea[260];
            snprintf(linea, sizeof(linea), "   - Codigo: %s | Destinatario: %s | Destino: %s | Estado: %s | Costo: $%.2f\n",
                     p.codigo, p.destinatario, nombreZonaPorId(zonas, p.zonaDestinoId).c_str(),
                     nombreEstadoEncomienda(p.estado), p.costoTotal);
            escribirAmbasSalidas(linea);
        }
    }
    escribirAmbasSalidas("============================================================\n");

    if (rep.is_open()) {
        rep.close();
        cout << "\n  [OK] Reporte guardado en archivo: " << nombreArchivo << "\n";
    }

    // Reiniciar contadores diarios de encomiendas al cerrar jornada
    for (auto& env : encomiendas) {
        env.registradaHoy = false;
    }
    sobrescribirTodos(FILE_ENCOMIENDAS, encomiendas);
    registrarBitacora("CIERRE_JORNADA", "-", "Generado " + nombreArchivo, ingresosDia);
}

// ============================================================================
// DATOS INICIALES OPCIONALES (RESPETA: CLIENTES > REPARTIDORES > ZONAS)
// ============================================================================
void cargarDatosSemilla() {
    if (cargarTodos<Zona>(FILE_ZONAS).empty()) {
        Zona z1{1, "Barrio Obrero", 2.50, 0, true};
        Zona z2{2, "Centro", 2.00, 0, true};
        Zona z3{3, "La Concordia", 2.50, 0, true};
        Zona z4{4, "Pirineos", 3.00, 0, true};
        Zona z5{5, "Paramillo", 3.50, 0, true};
        anexarRegistro(FILE_ZONAS, z1);
        anexarRegistro(FILE_ZONAS, z2);
        anexarRegistro(FILE_ZONAS, z3);
        anexarRegistro(FILE_ZONAS, z4);
        anexarRegistro(FILE_ZONAS, z5);
    }

    if (cargarTodos<Categoria>(FILE_CATEGORIAS).empty()) {
        Categoria c1{1, "Documentos / Sobre", 0.50, true};
        Categoria c2{2, "Paquete Pequeno", 1.50, true};
        Categoria c3{3, "Caja Mediana", 3.00, true};
        anexarRegistro(FILE_CATEGORIAS, c1);
        anexarRegistro(FILE_CATEGORIAS, c2);
        anexarRegistro(FILE_CATEGORIAS, c3);
    }

    // 7 repartidores (> 5 zonas)
    if (cargarTodos<Repartidor>(FILE_REPARTIDORES).empty()) {
        const char* nombres[7] = {
            "Carlos Mendoza", "Andres Rangel", "Luis Quintero", "Jose Contreras",
            "Daniel Vivas", "Kevin Mora", "Diego Zambrano"
        };
        const char* cedulas[7] = {
            "V-24111222", "V-25333444", "V-26555666", "V-27777888",
            "V-28999000", "V-29123456", "V-30654321"
        };
        const char* placas[7] = {
            "AA1B23C", "AA2D45E", "AA3F67G", "AA4H89J",
            "AA5K12L", "AA6M34N", "AA7P56Q"
        };
        for (int i = 0; i < 7; ++i) {
            Repartidor r{};
            copiarSeguro(r.cedula, cedulas[i], sizeof(r.cedula));
            copiarSeguro(r.nombre, nombres[i], sizeof(r.nombre));
            copiarSeguro(r.placa, placas[i], sizeof(r.placa));
            r.estado = 0;
            r.zonaActualId = (i % 5) + 1;
            r.sumaCalif = 4.5 + (i % 2) * 0.5;
            r.totalCalif = 1;
            r.entregasHoy = 0;
            copiarSeguro(r.paqueteActual, "NINGUNO", sizeof(r.paqueteActual));
            r.activo = true;
            anexarRegistro(FILE_REPARTIDORES, r);
        }
    }

    // 10 clientes (> 7 repartidores)
    if (cargarTodos<Cliente>(FILE_CLIENTES).empty()) {
        for (int i = 1; i <= 10; ++i) {
            Cliente c{};
            snprintf(c.cedula, sizeof(c.cedula), "V-200000%02d", i);
            snprintf(c.nombre, sizeof(c.nombre), "Cliente Prueba %d", i);
            snprintf(c.telefono, sizeof(c.telefono), "0414-700%04d", i);
            snprintf(c.direccion, sizeof(c.direccion), "San Cristobal, Sector %d", i);
            c.activo = true;
            anexarRegistro(FILE_CLIENTES, c);
        }
    }

    cout << "  [OK] Datos iniciales cargados (10 clientes, 7 repartidores, 5 zonas, 3 categorias).\n";
}

// ============================================================================
// MENÚ PRINCIPAL
// ============================================================================
void menuGestionMaestros() {
    int op;
    do {
        cout << "\n=== SUBMENU DE GESTION (ARCHIVOS MAESTROS .DAT) ===\n"
             << "1. Gestion de Clientes\n"
             << "2. Gestion de Repartidores\n"
             << "3. Gestion de Sucursales / Zonas de Cobertura\n"
             << "4. Gestion de Tarifas por Tipo / Peso de Paquete\n"
             << "0. Volver al menu principal\n";
        op = leerEntero("Opcion: ", 0, 4);
        switch (op) {
            case 1: menuGestionClientes(); break;
            case 2: menuGestionRepartidores(); break;
            case 3: menuGestionZonas(); break;
            case 4: menuGestionCategorias(); break;
        }
    } while (op != 0);
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    inicializarArchivoSiNoExiste<Cliente>(FILE_CLIENTES);
    inicializarArchivoSiNoExiste<Repartidor>(FILE_REPARTIDORES);
    inicializarArchivoSiNoExiste<Zona>(FILE_ZONAS);
    inicializarArchivoSiNoExiste<Categoria>(FILE_CATEGORIAS);
    inicializarArchivoSiNoExiste<Encomienda>(FILE_ENCOMIENDAS);

    int op;
    do {
        cout << "\n==============================================\n"
             << "          FLASHENVIOS - SAN CRISTOBAL\n"
             << "==============================================\n"
             << "1. Submenu de Gestion (Clientes, Repartidores, Zonas, Categorias)\n"
             << "2. Submenu de Operaciones Diarias (Despacho, Entrega, Rastreo)\n"
             << "3. Cargar datos semilla iniciales (si los archivos estan vacios)\n"
             << "4. Finalizar dia y generar Reporte de Cierre (.txt)\n"
             << "0. Salir sin generar cierre\n";
        op = leerEntero("Seleccione una opcion: ", 0, 4);

        switch (op) {
            case 1:
                menuGestionMaestros();
                break;
            case 2:
                menuOperacionesDiarias();
                break;
            case 3:
                cargarDatosSemilla();
                pausar();
                break;
            case 4:
                generarReporteCierreJornada();
                pausar();
                op = 0; // Finaliza la jornada y sale
                break;
        }
    } while (op != 0);

    cout << "Hasta pronto. Sistema FlashEnvios cerrado.\n";
    return 0;
}