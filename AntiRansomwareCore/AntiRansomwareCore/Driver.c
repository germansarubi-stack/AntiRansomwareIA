#include <ntddk.h>
#include <wdf.h>

// Declaración anticipada de la función de carga del dispositivo
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD KmdfHelloWorldEvtDeviceAdd;

/*
    DriverEntry:
    Es el equivalente al "main()" de una aplicación normal.
    Aquí es donde Windows despierta a tu driver.
*/
NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    // Configuración básica del driver
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;

    // Conectamos la función que se ejecutará cuando se detecte el dispositivo
    WDF_DRIVER_CONFIG_INIT(&config, KmdfHelloWorldEvtDeviceAdd);

    // Creamos el objeto Driver
    status = WdfDriverCreate(DriverObject,
        RegistryPath,
        WDF_NO_OBJECT_ATTRIBUTES,
        &config,
        WDF_NO_HANDLE);

    return status;
}

/*
    KmdfHelloWorldEvtDeviceAdd:
    Esta función se llama cuando el driver se carga en memoria.
*/
NTSTATUS KmdfHelloWorldEvtDeviceAdd(
    _In_    WDFDRIVER       Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
)
{
    // No usamos el objeto Driver por ahora, así que lo marcamos como no usado
    UNREFERENCED_PARAMETER(Driver);

    NTSTATUS status;
    WDFDEVICE hDevice;

    // Creamos el dispositivo (Device Object)
    status = WdfDeviceCreate(&DeviceInit, WDF_NO_OBJECT_ATTRIBUTES, &hDevice);

    return status;
}