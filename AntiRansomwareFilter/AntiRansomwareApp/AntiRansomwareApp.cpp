#include <windows.h>
#include <fltUser.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <map>
#include <iomanip>

#pragma comment(lib, "fltlib.lib")

// =========================================================
// 1. PROTOCOLO DE COMUNICACIÓN 
// =========================================================
#define SCANNER_PORT_NAME L"\\MiAntivirusPort"

typedef struct _SCANNER_NOTIFICATION {
    ULONG ProcessId;
    ULONG BytesWritten;
    UCHAR Content[16];
    WCHAR FilePath[260];
} SCANNER_NOTIFICATION, * PSCANNER_NOTIFICATION;

typedef struct _SCANNER_REPLY {
    ULONG SafeToOpen; // 1 = Permitir, 0 = Bloquear
} SCANNER_REPLY, * PSCANNER_REPLY;

typedef struct _SERVER_MESSAGE {
    FILTER_MESSAGE_HEADER MessageHeader;
    SCANNER_NOTIFICATION Notification;
} SERVER_MESSAGE, * PSERVER_MESSAGE;

// =========================================================
// 2. HERRAMIENTAS DE DEFENSA (KILL SWITCH)
// =========================================================

// Función para calcular Entropía
double CalcularEntropia(unsigned char* buffer, int length) {
    if (length == 0) return 0.0;
    std::map<unsigned char, int> frequencies;
    for (int i = 0; i < length; i++) frequencies[buffer[i]]++;
    double entropy = 0.0;
    for (auto& pair : frequencies) {
        double p = (double)pair.second / length;
        entropy -= p * log2(p);
    }
    return entropy;
}

// FUNCION "TERMINATOR": Mata el proceso malicioso
void MatarProceso(ULONG pid) {
    std::wcout << L"[DEFENSA] Intentando terminar proceso PID: " << pid << std::endl;

    // 1. Abrimos el proceso con permisos para matarlo
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);

    if (hProcess == NULL) {
        std::wcerr << L"[FALLO] No se pudo acceder al proceso (Quizas ya se cerro o es de sistema)." << std::endl;
        return;
    }

    // 2. Ejecutamos la orden final
    if (TerminateProcess(hProcess, 1)) {
        std::wcout << L">>> PROCESO " << pid << L" ELIMINADO. AMENAZA NEUTRALIZADA. <<<" << std::endl;
    }
    else {
        std::wcerr << L"[FALLO] Error al intentar matar el proceso." << std::endl;
    }

    CloseHandle(hProcess);
}

// =========================================================
// 3. INTELIGENCIA ARTIFICIAL (Random Forest)
// =========================================================

int Tree0(double Entropia, const unsigned char* Content) {
    if (Entropia <= 3.5389) return 0;
    if (Content[12] <= 10) return 0;
    return 1;
}

int Tree1(double Entropia, const unsigned char* Content) {
    if (Entropia <= 3.6) return 0;
    if (Content[0] > 100 && Content[1] > 100) return 1;
    return 0;
}

int Tree2(double Entropia, const unsigned char* Content) {
    if (Content[0] == 0xFF && Content[1] == 0xD8) return 0; // JPG
    if (Content[0] == 0x89 && Content[1] == 0x50) return 0; // PNG
    if (Entropia > 3.75) return 1;
    return 0;
}

int Tree3(double Entropia, const unsigned char* Content) {
    if (Entropia <= 3.45) return 0;
    if (Content[2] == 0x00) return 0;
    return 1;
}

int Tree4(double Entropia, const unsigned char* Content) {
    if (Entropia <= 3.5) return 0;
    if (Content[0] == 0x25 && Content[1] == 0x50) return 0; // PDF
    return 1;
}

int PredecirVirus(double Entropia, const unsigned char* Content) {
    int votosVirus = 0;
    votosVirus += Tree0(Entropia, Content);
    votosVirus += Tree1(Entropia, Content);
    votosVirus += Tree2(Entropia, Content);
    votosVirus += Tree3(Entropia, Content);
    votosVirus += Tree4(Entropia, Content);

    if (votosVirus >= 3) return 1;
    else return 0;
}

// =========================================================
// 4. PROGRAMA PRINCIPAL
// =========================================================
int main()
{
    HANDLE portHandle = INVALID_HANDLE_VALUE;
    HRESULT hResult = S_OK;

    // Configuración visual para que se vea imponente
    system("color 0A"); // Letras verdes matrix
    std::wcout << L"===============================================" << std::endl;
    std::wcout << L"   ANTIVIRUS XDR - DEFENSA ACTIVA (IA)         " << std::endl;
    std::wcout << L"===============================================" << std::endl;

    hResult = FilterConnectCommunicationPort(SCANNER_PORT_NAME, 0, NULL, 0, NULL, &portHandle);

    if (IS_ERROR(hResult)) {
        std::wcerr << L"[ERROR] No se pudo conectar al Driver. Ejecuta 'sc start MiAntivirus'" << std::endl;
        return 1;
    }

    std::wcout << L"[EXITO] SISTEMA PROTEGIDO. Esperando amenazas..." << std::endl;

    SERVER_MESSAGE message = { 0 };
    SCANNER_REPLY reply = { 0 };

    while (true) {
        hResult = FilterGetMessage(portHandle, &message.MessageHeader, sizeof(SERVER_MESSAGE), NULL);

        if (IS_ERROR(hResult)) break;

        // 1. ANALISIS
        double entropia = CalcularEntropia(message.Notification.Content, 16);
        int esVirus = PredecirVirus(entropia, message.Notification.Content);

        // 2. DECISION Y ACCION
        if (esVirus == 1) {

            // --- ¡ALERTA ROJA! ---
            system("color 4F"); // Pantalla ROJA para alertar visualmente
            std::wcout << L"\n>>> RANSOMWARE DETECTADO EN PID: " << message.Notification.ProcessId << L" <<<" << std::endl;
            std::wcout << L"    Objetivo: " << message.Notification.FilePath << std::endl;
            std::wcout << L"    Entropia: " << entropia << std::endl;

            // A. Ordenamos al Driver bloquear la escritura INMEDIATAMENTE
            reply.SafeToOpen = 0;
            FilterReplyMessage(portHandle, (PFILTER_REPLY_HEADER)&reply, sizeof(SCANNER_REPLY));

            // B. EJECUTAMOS AL PROCESO (KILL SWITCH)
            MatarProceso(message.Notification.ProcessId);

            std::wcout << L"-----------------------------------------------" << std::endl;
            Sleep(500); // Pequeña pausa para leer
            system("color 0A"); // Volver a verde

        }
        else {
            // Archivo Sano
            reply.SafeToOpen = 1;
            FilterReplyMessage(portHandle, (PFILTER_REPLY_HEADER)&reply, sizeof(SCANNER_REPLY));
        }
    }

    CloseHandle(portHandle);
    return 0;
}