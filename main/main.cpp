#include <iostream>
#include <vector>
#include <string>
#include <dirent.h>
#include <fstream>
#include <sys/types.h>
#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>
#include <thread>
#include <cstring>
#include <array>
#include <memory>
#include <filesystem>
#include <mutex>

std::mutex coutMutex;

using namespace std;

const char* getPythonScriptPath(const std::string& scriptName) {
    static std::string fullPathStr; // static para que el puntero devuelto sea válido
    char exePath[PATH_MAX];
    
    ssize_t len = readlink("/proc/self/exe", exePath, sizeof(exePath) - 1);
    if (len == -1) {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cerr << "Error al obtener la ruta del ejecutable" << std::endl;
        return nullptr;
    }
    exePath[len] = '\0';

    std::filesystem::path exeDir = std::filesystem::path(exePath).parent_path();
    std::filesystem::path scriptPath = exeDir / scriptName;

    fullPathStr = scriptPath.string(); // almacenar en static
    return fullPathStr.c_str();
}

// Hilo para multimedia vía D-Bus (MPRIS)
void escucharMultimedia() {
    std::string cmdStr = std::string("python3 -u ") + getPythonScriptPath("main.py");
    const char* cmd = cmdStr.c_str();


    cout << "[*] Ejecutando script Python para multimedia: " << cmd << endl;

    char buffer[128];
    FILE* pPipe;

    pPipe = popen(cmd, "r");

    if(pPipe == nullptr) {
        std::lock_guard<std::mutex> lock(coutMutex);
        cerr << "Error al ejecutar el script Python." << endl;
        return;
    }
    cout<<"[+] Escuchando multimedia vía D-Bus..." << endl;
    while (fgets(buffer, sizeof(buffer), pPipe) != NULL) {
        std::lock_guard<std::mutex> lock(coutMutex);
        cout << "C++ recibió: " << buffer;
    }
    cout<<"[-] Fin de la escucha multimedia." << endl;
    pclose(pPipe);
}

void escucharEventos() {
    std::string cmdStr = std::string("sudo ") + getPythonScriptPath("keys");
    const char* cmd = cmdStr.c_str();


    cout << "[*] Ejecutando script para eventos: " << cmd << endl;

    char buffer[128];
    FILE* pPipe;

    pPipe = popen(cmd, "r");

    if(pPipe == nullptr) {
        std::lock_guard<std::mutex> lock(coutMutex);
        cerr << "Error al ejecutar el script key." << endl;
        return;
    }
    cout<<"[+] Escuchando eventos" << endl;
    while (fgets(buffer, sizeof(buffer), pPipe) != NULL) {
        std::lock_guard<std::mutex> lock(coutMutex);
        cout << "C++ recibió: " << buffer;
    }
    cout<<"[-] Fin de la escucha de eventos." << endl;
    pclose(pPipe);
}



int main() {

    thread teclas;
    thread multimedia;


    multimedia = thread(escucharMultimedia);
    std::this_thread::sleep_for(std::chrono::seconds(1)); // Espera un segundo para asegurar que el hilo de multimedia inicie primero
    teclas = thread(escucharEventos);

    //
    
    multimedia.join();
    teclas.join();
    return 0;
}
