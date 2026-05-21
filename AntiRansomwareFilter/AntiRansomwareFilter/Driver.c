#include <fltKernel.h>
#include <dontuse.h>
#include <suppress.h>

// =========================================================
// 1. ESTRUCTURAS Y VARIABLES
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

PFLT_FILTER gFilterHandle;
PFLT_PORT   gServerPort;
PFLT_PORT   gClientPort;
ULONG       gClientPID = 0; // ID del proceso del Antivirus (App)

// =========================================================
// 2. PROTOTIPOS
// =========================================================
NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath);
NTSTATUS Unload(_In_ FLT_FILTER_UNLOAD_FLAGS Flags);
FLT_PREOP_CALLBACK_STATUS PreCreateOperation(_Inout_ PFLT_CALLBACK_DATA Data, _In_ PCFLT_RELATED_OBJECTS FltObjects, _Flt_CompletionContext_Outptr_ PVOID* CompletionContext);
FLT_PREOP_CALLBACK_STATUS PreWriteOperation(_Inout_ PFLT_CALLBACK_DATA Data, _In_ PCFLT_RELATED_OBJECTS FltObjects, _Flt_CompletionContext_Outptr_ PVOID* CompletionContext);

NTSTATUS PortConnectNotify(_In_ PFLT_PORT ClientPort, _In_ PVOID ServerPortCookie, _In_reads_bytes_(SizeOfContext) PVOID ConnectionContext, _In_ ULONG SizeOfContext, _Outptr_result_maybenull_ PVOID* ConnectionPortCookie);
VOID PortDisconnectNotify(_In_opt_ PVOID ConnectionCookie);
NTSTATUS PortMessageNotify(_In_opt_ PVOID PortCookie, _In_reads_bytes_opt_(InputBufferLength) PVOID InputBuffer, _In_ ULONG InputBufferLength, _Out_writes_bytes_to_opt_(OutputBufferLength, *ReturnOutputBufferLength) PVOID OutputBuffer, _In_ ULONG OutputBufferLength, _Out_ PULONG ReturnOutputBufferLength);

// =========================================================
// 3. REGISTRO
// =========================================================
const FLT_OPERATION_REGISTRATION Callbacks[] = {
    { IRP_MJ_CREATE, 0, PreCreateOperation, NULL },
    { IRP_MJ_WRITE,  0, PreWriteOperation,  NULL },
    { IRP_MJ_OPERATION_END }
};

const FLT_REGISTRATION FilterRegistration = {
    sizeof(FLT_REGISTRATION), FLT_REGISTRATION_VERSION, 0, NULL, Callbacks, Unload, NULL, NULL, NULL, NULL, NULL, NULL, NULL
};

// =========================================================
// 4. LÓGICA DE COMUNICACIÓN
// =========================================================
NTSTATUS PortConnectNotify(_In_ PFLT_PORT ClientPort, _In_ PVOID ServerPortCookie, _In_reads_bytes_(SizeOfContext) PVOID ConnectionContext, _In_ ULONG SizeOfContext, _Outptr_result_maybenull_ PVOID* ConnectionPortCookie) {
    UNREFERENCED_PARAMETER(ServerPortCookie); UNREFERENCED_PARAMETER(ConnectionContext); UNREFERENCED_PARAMETER(SizeOfContext); UNREFERENCED_PARAMETER(ConnectionPortCookie);

    gClientPort = ClientPort;
    // Guardamos el PID de nuestra App para no escanearla a ella misma
    gClientPID = (ULONG)(ULONG_PTR)PsGetCurrentProcessId();
    DbgPrint("!!! ANTIVIRUS: Cerebro conectado (PID: %lu) !!!\n", gClientPID);
    return STATUS_SUCCESS;
}

VOID PortDisconnectNotify(_In_opt_ PVOID ConnectionCookie) {
    UNREFERENCED_PARAMETER(ConnectionCookie);
    FltCloseClientPort(gFilterHandle, &gClientPort);
    gClientPort = NULL;
    gClientPID = 0;
}

NTSTATUS PortMessageNotify(_In_opt_ PVOID PortCookie, _In_reads_bytes_opt_(InputBufferLength) PVOID InputBuffer, _In_ ULONG InputBufferLength, _Out_writes_bytes_to_opt_(OutputBufferLength, *ReturnOutputBufferLength) PVOID OutputBuffer, _In_ ULONG OutputBufferLength, _Out_ PULONG ReturnOutputBufferLength) {
    UNREFERENCED_PARAMETER(PortCookie); UNREFERENCED_PARAMETER(InputBuffer); UNREFERENCED_PARAMETER(InputBufferLength); UNREFERENCED_PARAMETER(OutputBuffer); UNREFERENCED_PARAMETER(OutputBufferLength); UNREFERENCED_PARAMETER(ReturnOutputBufferLength);
    return STATUS_SUCCESS;
}

// =========================================================
// 5. FUNCIONES PRINCIPALES
// =========================================================
NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath) {
    UNREFERENCED_PARAMETER(RegistryPath);
    NTSTATUS status;
    PSECURITY_DESCRIPTOR sd;
    OBJECT_ATTRIBUTES oa;
    UNICODE_STRING uniString;

    status = FltRegisterFilter(DriverObject, &FilterRegistration, &gFilterHandle);
    if (!NT_SUCCESS(status)) return status;

    RtlInitUnicodeString(&uniString, SCANNER_PORT_NAME);
    status = FltBuildDefaultSecurityDescriptor(&sd, FLT_PORT_ALL_ACCESS);
    if (NT_SUCCESS(status)) {
        InitializeObjectAttributes(&oa, &uniString, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, sd);
        status = FltCreateCommunicationPort(gFilterHandle, &gServerPort, &oa, NULL, PortConnectNotify, PortDisconnectNotify, PortMessageNotify, 1);
        FltFreeSecurityDescriptor(sd);
        if (NT_SUCCESS(status)) {
            status = FltStartFiltering(gFilterHandle);
            if (!NT_SUCCESS(status)) { FltCloseCommunicationPort(gServerPort); FltUnregisterFilter(gFilterHandle); }
        }
    }
    return status;
}

NTSTATUS Unload(_In_ FLT_FILTER_UNLOAD_FLAGS Flags) {
    UNREFERENCED_PARAMETER(Flags);
    FltCloseCommunicationPort(gServerPort);
    FltUnregisterFilter(gFilterHandle);
    return STATUS_SUCCESS;
}

FLT_PREOP_CALLBACK_STATUS PreCreateOperation(_Inout_ PFLT_CALLBACK_DATA Data, _In_ PCFLT_RELATED_OBJECTS FltObjects, _Flt_CompletionContext_Outptr_ PVOID* CompletionContext) {
    UNREFERENCED_PARAMETER(FltObjects); UNREFERENCED_PARAMETER(CompletionContext); UNREFERENCED_PARAMETER(Data);
    return FLT_PREOP_SUCCESS_NO_CALLBACK;
}

// --- LA DEFENSA ACTIVA ---
FLT_PREOP_CALLBACK_STATUS PreWriteOperation(_Inout_ PFLT_CALLBACK_DATA Data, _In_ PCFLT_RELATED_OBJECTS FltObjects, _Flt_CompletionContext_Outptr_ PVOID* CompletionContext) {
    UNREFERENCED_PARAMETER(FltObjects); UNREFERENCED_PARAMETER(CompletionContext);

    // 1. ANTI-BUCLE: Si el que escribe es el Antivirus, ignorar.
    ULONG requestorPID = FltGetRequestorProcessId(Data);
    if (requestorPID == gClientPID) return FLT_PREOP_SUCCESS_NO_CALLBACK;

    // Si no hay cerebro conectado, no podemos consultar
    if (gClientPort == NULL) return FLT_PREOP_SUCCESS_NO_CALLBACK;

    PFLT_FILE_NAME_INFORMATION nameInfo;
    NTSTATUS status;
    ULONG bytesWriting = 0;
    PVOID bufferPtr = NULL;

    if (Data->Iopb != NULL) {
        bytesWriting = Data->Iopb->Parameters.Write.Length;
        bufferPtr = Data->Iopb->Parameters.Write.WriteBuffer;
    }

    if (bytesWriting > 0 && bufferPtr != NULL) {
        status = FltGetFileNameInformation(Data, FLT_FILE_NAME_NORMALIZED | FLT_FILE_NAME_QUERY_DEFAULT, &nameInfo);
        if (NT_SUCCESS(status)) {
            status = FltParseFileNameInformation(nameInfo);
            if (NT_SUCCESS(status)) {

                // 2. FILTRO DE EXTENSIONES (Optimización)
                // Solo analizamos archivos de usuario susceptibles a Ransomware
                BOOLEAN esInteresante = FALSE;
                if (wcsstr(nameInfo->Name.Buffer, L".txt") || wcsstr(nameInfo->Name.Buffer, L".TXT") ||
                    wcsstr(nameInfo->Name.Buffer, L".doc") || wcsstr(nameInfo->Name.Buffer, L".DOC") ||
                    wcsstr(nameInfo->Name.Buffer, L".xls") || wcsstr(nameInfo->Name.Buffer, L".pdf") ||
                    wcsstr(nameInfo->Name.Buffer, L".jpg") || wcsstr(nameInfo->Name.Buffer, L".png")) {
                    esInteresante = TRUE;
                }

                if (esInteresante) {
                    SCANNER_NOTIFICATION notification = { 0 };
                    SCANNER_REPLY reply = { 0 };
                    ULONG replyLength = sizeof(SCANNER_REPLY);
                    LARGE_INTEGER timeout;
                    timeout.QuadPart = -30000000; // 3 segundos maximo de espera

                    notification.BytesWritten = bytesWriting;
                    notification.ProcessId = requestorPID;

                    USHORT copyLen = nameInfo->Name.Length;
                    if (copyLen > 518) copyLen = 518;
                    RtlCopyMemory(&notification.FilePath, nameInfo->Name.Buffer, copyLen);

                    __try {
                        unsigned char* pData = (unsigned char*)bufferPtr;
                        ULONG limit = (bytesWriting < 16) ? bytesWriting : 16;
                        RtlCopyMemory(&notification.Content, pData, limit);
                    }
                    __except (EXCEPTION_EXECUTE_HANDLER) {}

                    // 3. CONSULTAR A LA APP
                    status = FltSendMessage(gFilterHandle, &gClientPort, &notification, sizeof(SCANNER_NOTIFICATION), &reply, &replyLength, &timeout);

                    // 4. EJECUTAR ORDEN DE LA IA
                    if (NT_SUCCESS(status) && reply.SafeToOpen == 0) {
                        DbgPrint("!!! DRIVER BLOQUEANDO: Ransomware detectado en %wZ !!!\n", &nameInfo->Name);
                        FltReleaseFileNameInformation(nameInfo);

                        Data->IoStatus.Status = STATUS_ACCESS_DENIED;
                        Data->IoStatus.Information = 0;
                        return FLT_PREOP_COMPLETE; // ACCESO DENEGADO
                    }
                }
            }
            FltReleaseFileNameInformation(nameInfo);
        }
    }
    return FLT_PREOP_SUCCESS_NO_CALLBACK;
}