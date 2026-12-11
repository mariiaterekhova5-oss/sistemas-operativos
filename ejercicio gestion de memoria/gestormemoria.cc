
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ncurses.h>

using namespace std;

int const MEMORIA_FISICA = 2000;
int const MINIMA_ASIGN = 100;

struct Proceso
{
    string nombre;
    int instante;
    int memoria_requerida;
    int tiempo;
};

struct Particion
{
    int direccion;
    int tamanio;
    string estado;
    int tiempo_fn;
};

// 1.1 Redondea la memoria pedida al multiplo de la unidad minima de asignacion (100)
int redondearMemoria(int memoria)
{
    return ((memoria + MINIMA_ASIGN - 1) / MINIMA_ASIGN) * MINIMA_ASIGN;
}

// 1.2 Valida un proceso leido del fichero (y redondea su memoria).
bool validarProceso(Proceso &p)
{
    if (p.memoria_requerida <= 0 || p.tiempo <= 0 || p.instante < 0)
    {
        cout << "Aviso: proceso " << p.nombre << " ignorado por datos invalidos." << endl;
        return false;
    }
    p.memoria_requerida = redondearMemoria(p.memoria_requerida);
    if (p.memoria_requerida > MEMORIA_FISICA)
    {
        cout << "Aviso: proceso " << p.nombre << " excede la memoria fisica (" << MEMORIA_FISICA << ") y se ignora." << endl;
        return false;
    }
    return true;
}

// 1.3 Lectura del fichero de procesos: una linea por proceso
vector<Proceso> LeerFichero(string nombre_fichero)
{
    vector<Proceso> lista;
    Proceso p;
    ifstream archivo(nombre_fichero);
    if (!archivo.is_open())
    {
        cout << "Error: no se pudo abrir el fichero " << nombre_fichero << endl;
        return lista;
    }
    while (archivo >> p.nombre >> p.instante >> p.memoria_requerida >> p.tiempo)
    {
        if (validarProceso(p))
        {
            lista.push_back(p);
        }
    }
    if (!archivo.eof())
    {
        cout << "Aviso: linea con formato incorrecto; se ignoran las lineas siguientes del fichero." << endl;
    }
    archivo.close();
    return lista;
}

// 2. Menu de seleccion de algoritmo
int menu()
{
    int opcion;
    cout << "Elige un numero" << endl;
    cout << "1. Mejor Hueco" << endl;
    cout << "2. Peor Hueco" << endl;
    if (!(cin >> opcion))
    {
        return 0;
    }
    return opcion;
}

// 3. Escritura de una linea en particiones.txt
void escribirEstado(ofstream &salida, int instante, vector<Particion> &memoria)
{
    salida << instante;
    for (int i = 0; i < (int)memoria.size(); i++)
    {
        salida << " [" << memoria[i].direccion << " " << memoria[i].estado << " " << memoria[i].tamanio << "]";
    }
    salida << endl;
}

// 4. Liberacion de procesos que terminan y fusion de huecos contiguos
bool liberarProcesos(vector<Particion> &memoria, int instante)
{
    bool huboCambio = false;
    for (int i = 0; i < (int)memoria.size(); i++)
    {
        if (memoria[i].estado != "hueco" && memoria[i].tiempo_fn == instante)
        {
            memoria[i].estado = "hueco";
            memoria[i].tiempo_fn = -1;
            huboCambio = true;
        }
    }
    for (int i = 0; i < (int)memoria.size() - 1; i++)
    {
        if (memoria[i].estado == "hueco" && memoria[i + 1].estado == "hueco")
        {
            memoria[i].tamanio = memoria[i].tamanio + memoria[i + 1].tamanio;
            memoria.erase(memoria.begin() + i + 1);
            i--;
        }
    }
    return huboCambio;
}

// 5. Seleccion del hueco segun Mejor Hueco (1) o Peor Hueco (2)
int buscarHueco(const vector<Particion> &memoria, int memoria_necesaria, int opcion)
{
    int indice = -1;
    for (int i = 0; i < (int)memoria.size(); i++)
    {
        if (memoria[i].estado == "hueco" && memoria[i].tamanio >= memoria_necesaria)
        {
            if (indice == -1)
            {
                indice = i;
            }
            // mejor hueco
            else if (opcion == 1 && memoria[i].tamanio < memoria[indice].tamanio)
            {
                indice = i;
            }
            // peor hueco
            else if (opcion == 2 && memoria[i].tamanio > memoria[indice].tamanio)
            {
                indice = i;
            }
        }
    }
    return indice;
}

// 6. Asignacion del proceso al hueco elegido
// Funcion auxiliar: rellena el hueco elegido y crea el hueco sobrante si es mayor
void ocuparHueco(vector<Particion> &memoria, int indice, Proceso p, int instante)
{
    if (memoria[indice].tamanio == p.memoria_requerida)
    {
        memoria[indice].estado = p.nombre;
        memoria[indice].tiempo_fn = instante + p.tiempo;
    }
    else
    {
        Particion sobrante;
        sobrante.direccion = memoria[indice].direccion + p.memoria_requerida;
        sobrante.tamanio = memoria[indice].tamanio - p.memoria_requerida;
        sobrante.estado = "hueco";
        sobrante.tiempo_fn = -1;
        memoria[indice].estado = p.nombre;
        memoria[indice].tamanio = p.memoria_requerida;
        memoria[indice].tiempo_fn = instante + p.tiempo;
        memoria.insert(memoria.begin() + indice + 1, sobrante);
    }
}

// Funcion principal de asignacion: localiza el hueco y delega la modificacion
bool asignarProceso(vector<Particion> &memoria, Proceso p, int instante, int opcion)
{
    int indice = buscarHueco(memoria, p.memoria_requerida, opcion);
    if (indice == -1)
    {
        return false;
    }
    ocuparHueco(memoria, indice, p, instante);
    return true;
}

// 7. Representacion grafica en terminal con ncurses

// 7.1 Titulo, algoritmo elegido, instante actual y aviso si la terminal es estrecha
void dibujarCabecera(int instante, int opcion)
{
    if (opcion == 1)
    {
        mvprintw(1, 2, "SIMULADOR DE MEMORIA - ALGORITMO: MEJOR HUECO");
    }
    else
    {
        mvprintw(1, 2, "SIMULADOR DE MEMORIA - ALGORITMO: PEOR HUECO");
    }
    mvprintw(2, 2, "Instante actual: %d", instante);
    int anchoNecesario = (MEMORIA_FISICA / MINIMA_ASIGN) * 3 + 4;
    if (COLS < anchoNecesario)
    {
        mvprintw(3, 2, "Aviso: amplia la terminal (minimo %d columnas)", anchoNecesario);
    }
}

// 7.2 Dibuja UNA particion: rectangulo de 3 filas, su texto y el separador '|'
void dibujarParticion(int col, int ancho, string estado)
{
    if (estado == "hueco")
    {
        attron(COLOR_PAIR(1));
    }
    else
    {
        attron(COLOR_PAIR(2));
    }
    for (int f = 4; f <= 6; f++)
    {
        for (int c = 0; c < ancho; c++)
        {
            mvaddch(f, col + c, ' ');
        }
    }
    if (estado == "hueco")
    {
        mvprintw(5, col + 1, "H");
    }
    else
    {
        string nombre = estado.substr(0, ancho - 1);
        mvprintw(5, col, "%s", nombre.c_str());
    }
    attroff(COLOR_PAIR(1));
    attroff(COLOR_PAIR(2));
    mvaddch(5, col + ancho - 1, '|');
}

// 7.3 Dibuja la barra completa: todas las particiones una a continuacion de otra
void dibujarBarra(vector<Particion> &memoria)
{
    int col = 2;
    for (int i = 0; i < (int)memoria.size(); i++)
    {
        int ancho = (memoria[i].tamanio / MINIMA_ASIGN) * 3;
        dibujarParticion(col, ancho, memoria[i].estado);
        col = col + ancho;
    }
}

// 7.4 Muestra la cola de espera: nombre y memoria de cada proceso que aun no ha entrado
void dibujarCola(vector<Proceso> &espera)
{
    string cola = "Cola de espera: ";
    if (espera.empty())
    {
        cola += "(vacia)";
    }
    for (int i = 0; i < (int)espera.size(); i++)
    {
        cola += espera[i].nombre + "(" + to_string(espera[i].memoria_requerida) + ") ";
    }
    mvprintw(8, 2, "%s", cola.c_str());
}

// 7.5 Lista de particiones (solo las filas que caben en la terminal)
void dibujarDetalle(vector<Particion> &memoria)
{
    mvprintw(10, 2, "Detalle de particiones:");
    int maxFilas = LINES - 13;
    if (maxFilas < 1)
    {
        maxFilas = 1;
    }
    for (int i = 0; i < (int)memoria.size() && i < maxFilas; i++)
    {
        mvprintw(11 + i, 4, "[Dir: %4d | Estado: %-6s | Tam: %4d]",
                 memoria[i].direccion,
                 memoria[i].estado.c_str(),
                 memoria[i].tamanio);
    }
    if ((int)memoria.size() > maxFilas)
    {
        mvprintw(11 + maxFilas, 4, "... (%d particiones mas, ver particiones.txt)", (int)memoria.size() - maxFilas);
    }
}

// 7.6 Funcion principal del dibujo: limpia, pinta cada parte y espera una tecla
void dibujarMemoria(int instante, vector<Particion> &memoria, vector<Proceso> &espera, int opcion)
{
    clear();
    dibujarCabecera(instante, opcion);
    dibujarBarra(memoria);
    dibujarCola(espera);
    dibujarDetalle(memoria);
    mvprintw(LINES - 1, 2, "Pulsa cualquier tecla para avanzar al siguiente instante...");
    refresh();
    getch();
}

// 8. Recoleccion de procesos que llegan en el instante actual
void encolarLlegadas(vector<Proceso> &procesos, vector<Proceso> &espera, int instante)
{
    for (int i = 0; i < (int)procesos.size(); i++)
    {
        if (procesos[i].instante == instante)
        {
            espera.push_back(procesos[i]);
            procesos.erase(procesos.begin() + i);
            i--;
        }
    }
}

// 9. Atencion de los procesos en cola de espera
bool atenderEspera(vector<Particion> &memoria, vector<Proceso> &espera, int instante, int opcion)
{
    bool huboAsignacion = false;
    for (int i = 0; i < (int)espera.size(); i++)
    {
        if (asignarProceso(memoria, espera[i], instante, opcion))
        {
            espera.erase(espera.begin() + i);
            i--;
            huboAsignacion = true;
        }
    }
    return huboAsignacion;
}

// 10. Inicializacion de ncurses (modo pantalla y colores)
void iniciarPantalla()
{
    initscr();
    noecho();
    start_color();
    curs_set(0);
    init_pair(1, COLOR_BLACK, COLOR_WHITE);
    init_pair(2, COLOR_WHITE, COLOR_GREEN);
}

// 11. Un instante de la simulacion: libera, encola llegadas y asigna.
bool procesarInstante(vector<Proceso> &procesos, vector<Proceso> &espera, vector<Particion> &memoria, int instante, int opcion)
{
    bool cambio = false;
    if (liberarProcesos(memoria, instante))
    {
        cambio = true;
    }
    encolarLlegadas(procesos, espera, instante);
    if (atenderEspera(memoria, espera, instante, opcion))
    {
        cambio = true;
    }
    return cambio;
}

// 12. Bucle principal de simulacion por instantes
void simular(vector<Proceso> procesos, vector<Particion> &memoria, int opcion)
{
    ofstream salida("particiones.txt");
    vector<Proceso> espera;
    int instante = 0;
    iniciarPantalla();
    while (!procesos.empty() || !espera.empty() || memoria.size() > 1 || memoria[0].estado != "hueco")
    {
        if (procesarInstante(procesos, espera, memoria, instante, opcion))
        {
            escribirEstado(salida, instante, memoria);
            dibujarMemoria(instante, memoria, espera, opcion);
        }
        instante++;
    }
    endwin();
    salida.close();
}

int main(int argc, char *argv[])
{
    string fichero = "SO.txt";
    if (argc > 1)
    {
        fichero = argv[1];
    }
    vector<Proceso> procesos = LeerFichero(fichero);
    if (procesos.empty())
    {
        return 1;
    }
    vector<Particion> memoria;
    memoria.push_back({0, MEMORIA_FISICA, "hueco", -1});
    int opcion = menu();
    if (opcion == 1 || opcion == 2)
    {
        simular(procesos, memoria, opcion);
    }
    else
    {
        cout << "Opcion no valida" << endl;
    }
    return 0;
}