# AntiRansomwareIA - Sistema Avanzado de Detección y Mitigación de Ransomware en Tiempo Real

Este repositorio contiene el ecosistema completo de **AntiRansomwareIA**, una solución híbrida de ciberseguridad 
diseñada para interceptar, analizar y bloquear ataques de ransomware en tiempo real antes de que se complete el 
cifrado destructivo de archivos. 

El sistema combina la potencia y velocidad de un **Driver de Filtro de Sistema de Archivos (Minifilter)** a nivel
de kernel con la inteligencia y flexibilidad de un **Motor de Análisis Heurístico/IA (Core)** en espacio de 
usuario.

---

## 🏛️ Arquitectura del Sistema y Estructura del Repositorio

El proyecto está organizado de manera modular en dos soluciones principales de Visual Studio (`.sln`), 
estructurando el aislamiento entre el espacio de kernel y el espacio de usuario:
AntiRansomwareIA/
│
├── AntiRansomwareCore/               # 🧠 MÓDULO DE INTELIGENCIA (User-Mode)
│   ├── AntiRansomwareCore.sln        # Solución del núcleo de análisis
│   └── AntiRansomwareCore/           # Lógica del motor heurístico e IA (C++)
│
└── AntiRansomwareFilter/             # 🛠️ MÓDULO DE INTERCEPCIÓN Y CONTROL (Kernel/User)
├── AntiRansomwareFilter.sln      # Solución unificada de control y simulación
├── AntiRansomwareFilter/         # Driver Minifilter de Kernel (.sys)
├── AntiRansomwareApp/            # Servicio/Agente de Usuario (Puente de comunicación)
└── RansomwareSim/                # Simulador de comportamiento de Ransomware

### 📋 Detalle de los Componentes

#### 1. AntiRansomwareCore (Lógica Central de la IA)
* **Propósito:** Actúa como el cerebro analítico del sistema. Recibe los flujos de telemetría enviados desde el     
espacio del sistema de archivos y evalúa el comportamiento de los procesos en ejecución.
* **Funcionalidad:** Implementa algoritmos de análisis heurístico, cálculo dinámico de entropía en bloques de 
datos y reconocimiento de patrones secuenciales de modificación (típicos de bucles de cifrado masivo).

#### 2. AntiRansomwareFilter (Driver de Kernel)
* **Propósito:** Intercepta de manera transparente todas las operaciones de E/S (I/O) del sistema de archivos 
usando el **Filter Manager** de Windows.
* **Funcionalidad:** Monitorea solicitudes críticas pre-operación (`Pre-Operation Callbacks`) como 
`IRP_MJ_CREATE`, `IRP_MJ_WRITE` y `IRP_MJ_CLEANUP`. Extrae el contexto del proceso emisor (PID, rutas, tokens de
seguridad) y suspende temporalmente las acciones sospechosas mientras consulta al servicio de usuario.

#### 3. AntiRansomwareApp (Agente de Comunicación)
* **Propósito:** Es el puente intermedio entre el driver de kernel y el motor de IA.
* **Funcionalidad:** Establece un canal bidireccional de mensajería de alta velocidad mediante puertos de 
comunicación dedicados (`FilterConnectCommunicationPort`). Recibe las alertas del driver, las transfiere 
al **AntiRansomwareCore** para su evaluación y devuelve el veredicto final (`STATUS_SUCCESS` o `STATUS_ACCESS_DENIED`) al driver.

#### 4. RansomwareSim (Entorno de Validación / Simulador)
* **Propósito:** Herramienta de pruebas controlada diseñada para emular de forma fidedigna las tácticas, 
técnicas y procedimientos (TTPs) de familias reales de ransomware.
* **Funcionalidad:** Realiza operaciones de lectura, cifrado (por ejemplo, simulando flujos AES/RSA) y 
renombrado masivo de archivos de prueba con extensiones arbitrarias para validar la efectividad de los modelos 
de detección de la IA sin poner en riesgo datos reales.

---

## 🔄 Flujo de Trabajo Operacional (Workflow)

1.  **Intercepción:** Un proceso (ej. `RansomwareSim` o una amenaza real) intenta abrir o modificar un archivo. 
El driver `AntiRansomwareFilter` intercepta la solicitud en `Pre-Operation`.
2.  **Telemetría:** El driver extrae los metadatos del proceso y los envía de inmediato a través del puerto de 
comunicación a `AntiRansomwareApp`.
3.  **Evaluación:** `AntiRansomwareApp` delega el análisis al módulo `AntiRansomwareCore`, que examina la tasa 
de modificaciones, cambios de extensiones y la entropía de los datos que se pretenden escribir.
4.  **Mitigación:** Si la IA determina con alta certeza que el comportamiento corresponde a un ransomware, el 
servicio instruye al driver a denegar la operación. El driver responde inmediatamente al sistema operativo con 
`STATUS_ACCESS_DENIED`, deteniendo en seco el ataque y protegiendo el archivo.

---

## 🛠️ Requisitos de Desarrollo

Para compilar y trabajar en este ecosistema, es necesario configurar el siguiente entorno en Windows:

* **Visual Studio 2022** (Edición Community o superior).
* **Windows 10 / 11 SDK** (Coincidente con la versión del sistema operativo de destino).
* **Windows Driver Kit (WDK)** integrado correctamente como extensión de Visual Studio.
* **Herramientas de compilación de C++ con mitigaciones Spectre** (Requisito estricto de seguridad para el 
desarrollo de drivers modernos de Windows).

---

## 📦 Guía de Compilación

Para compilar ambas soluciones de forma correcta, asegúrate de seguir este orden:

1.  **Compilar el Core:**
    * Abre `AntiRansomwareCore/AntiRansomwareCore.sln` en Visual Studio 2022.
    * Configura el perfil de compilación en **Release / x64**.
    * Compila la solución para generar las librerías o ejecutables del motor central.
2.  **Compilar el Filtro y la Aplicación:**
    * Abre `AntiRansomwareFilter/AntiRansomwareFilter.sln` en Visual Studio 2022.
    * Configura el perfil de compilación en **Release / x64** (los drivers modernos requieren entorno estricto de 64 bits).
    * Compila la solución. Esto generará el driver binario (`AntiRansomwareFilter.sys`), su archivo de 
    configuración e instalación (`AntiRansomwareFilter.inf`), el ejecutable del agente (`AntiRansomwareApp.exe`)
    y el simulador (`RansomwareSim.exe`).

---

## 🧪 Despliegue y Pruebas en Entorno Seguro

> ⚠️ **ADVERTENCIA DE SEGURIDAD CRÍTICA:** Un error de código o un fallo de manejo de memoria en un driver de 
kernel (`.sys`) provocará un Bug Check del sistema operativo, resultando en una pantalla azul inmediata (BSOD). 
**Nunca cargues ni pruebes este driver en tu sistema de producción local.** Utiliza siempre una Máquina Virtual 
(VM) aislada (Hyper-V, VMware o VirtualBox).

### 1. Preparación de la Máquina Virtual de Pruebas
Dado que el driver se encuentra en etapa de desarrollo y no cuenta con una firma digital comercial de Microsoft, 
debes habilitar el modo de firma de prueba en la VM. Abre una ventana de **CMD o PowerShell como Administrador** 
dentro de la VM y ejecuta:

```cmd
bcdedit /set testsigning on
Reinicia la máquina virtual para aplicar los cambios.

### 2. Instalación del Driver Minifilter
1) Transfiere los archivos compilados (AntiRansomwareFilter.sys y AntiRansomwareFilter.inf) a la máquina virtual.
2) Haz clic derecho sobre el archivo AntiRansomwareFilter.inf y selecciona Instalar (Install).
3) O bien, puedes registrarlo manualmente en el Administrador de Servicios desde una consola de Administrador:
sc create AntiRansomwareFilter type= kernel binPath= "C:\\Ruta\\A\\Tu\\Carpeta\\AntiRansomwareFilter.sys"

### 3. Ejecución del Sistema
1) Para poner en marcha el ecosistema completo dentro del entorno de prueba controlado:
Iniciar el Driver: Abre una terminal como Administrador y carga el minifilter usando el Filter Manager de 
Windows: fltmc load AntiRansomwareFilter

2) Iniciar el Servicio de Monitoreo: Ejecuta AntiRansomwareApp.exe para abrir el puerto de comunicación y 
activar el análisis heurístico del núcleo de la IA (AntiRansomwareCore).

3) Ejecutar la Simulación: Utiliza RansomwareSim.exe apuntando a una carpeta con archivos de prueba temporales 
para verificar cómo el sistema detecta las métricas sospechosas y bloquea las escrituras destructivas de manera 
automatizada.
Para detener el monitoreo, simplemente ejecuta: fltmc unload AntiRansomwareFilter

📄 Licencia
Este proyecto se distribuye bajo los términos de la Licencia MIT. Consulta el archivo LICENSE adjunto para 
obtener más detalles sobre los permisos de uso, modificación y distribución de este software.

