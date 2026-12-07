# Sistema de Semáforos con FreeRTOS y Arduino Uno

## Descripción

Este ejercicio implementa un sistema de control de semáforos para una intersección vial utilizando un **Arduino Uno R3** y **FreeRTOS** como sistema operativo de tiempo real.

El sistema controla dos semáforos vehiculares y dos semáforos peatonales, permitiendo gestionar el flujo de vehículos y habilitar el cruce de peatones mediante un botón de solicitud.

La lógica de funcionamiento se basa en una máquina de estados finitos (FSM), mientras que FreeRTOS permite distribuir las responsabilidades del sistema en tareas independientes y establecer comunicación entre ellas mediante una cola (*Queue*).

El objetivo principal es aplicar conceptos de sistemas operativos de tiempo real, como multitarea, planificación, prioridades, comunicación entre tareas y temporización.

## Características

- Control de dos semáforos vehiculares con luces roja, amarilla y verde.
- Control de dos semáforos peatonales con luces roja y verde.
- Solicitud de cruce peatonal mediante un pulsador.
- Antirrebote por software para la detección del botón.
- Máquina de estados finitos para coordinar las fases de la intersección.
- Arquitectura multitarea implementada con FreeRTOS.
- Comunicación entre tareas mediante colas.
- Temporización basada en los ticks del sistema operativo.
- Visualización de eventos y cambios de estado mediante el monitor serial.

## Hardware utilizado

| Componente | Cantidad |
|---|---:|
| Arduino Uno R3 | 1 |
| LEDs rojos | 4 |
| LEDs amarillos | 2 |
| LEDs verdes | 4 |
| Resistencias de 330 Ω | 10 |
| Pulsador | 1 |
| Protoboard | 1 |
| Cables Dupont | Según necesidad |

Cada LED utiliza una resistencia individual de 330 Ω para limitar la corriente. Todos los componentes comparten una conexión común a GND.

## Asignación de pines

### Semáforos vehiculares

| Semáforo | Color | Pin |
|---|---|---|
| SV1 | Rojo | D2 |
| SV1 | Amarillo | D3 |
| SV1 | Verde | D4 |
| SV2 | Rojo | D5 |
| SV2 | Amarillo | D6 |
| SV2 | Verde | D7 |

### Semáforos peatonales

| Semáforo | Color | Pin |
|---|---|---|
| SP1 | Rojo | D8 |
| SP1 | Verde | D9 |
| SP2 | Rojo | D10 |
| SP2 | Verde | D11 |

### Botón de solicitud

| Componente | Pin |
|---|---|
| Pulsador | D12 |

El pulsador se conecta entre el pin D12 y GND. Se utiliza la resistencia pull-up interna del microcontrolador mediante `INPUT_PULLUP`, por lo que el estado lógico es `HIGH` cuando el botón está liberado y `LOW` cuando está presionado.

Los pines D0 y D1 se reservan para la comunicación serial mediante USB.

## Arquitectura del sistema

El programa utiliza dos tareas de FreeRTOS, cada una con una responsabilidad específica.

### TaskButton

Se encarga de detectar las pulsaciones del botón de solicitud peatonal.

Sus responsabilidades son:

- Leer periódicamente el estado del pulsador.
- Aplicar un mecanismo de antirrebote por software.
- Detectar el flanco de pulsación.
- Enviar un evento a la cola de comunicación cuando se registra una solicitud.

### TaskTraffic

Se encarga de controlar el funcionamiento de toda la intersección.

Sus responsabilidades son:

- Ejecutar la máquina de estados finitos.
- Controlar las salidas digitales correspondientes a los semáforos.
- Consultar la cola para identificar solicitudes peatonales.
- Administrar los tiempos de cada fase mediante los ticks de FreeRTOS.
- Mostrar los cambios de estado y eventos en el monitor serial.

Ambas tareas tienen prioridad 2.

### Comunicación entre tareas

La comunicación se realiza mediante una cola creada con `xQueueCreate()`.

El flujo de información es el siguiente:

1. `TaskButton` detecta una pulsación válida.
2. Envía un evento a la cola mediante `xQueueSend()`.
3. `TaskTraffic` consulta la cola mediante `xQueueReceive()`.
4. Si recibe el evento, registra una solicitud peatonal pendiente.
5. La solicitud se atiende cuando termina el ciclo vehicular, sin interrumpir abruptamente las fases en ejecución.

La cola tiene capacidad para un elemento, ya que únicamente es necesario conservar una solicitud pendiente y no contar todas las pulsaciones realizadas.

## Máquina de estados

El control de los semáforos se implementa mediante cinco estados:

| Estado | SV1 | SV2 | SP1 y SP2 | Duración |
|---|---|---|---|---|
| SV1 en verde | Verde | Rojo | Rojo | 10 s |
| SV1 en amarillo | Amarillo | Rojo | Rojo | 3 s |
| SV2 en verde | Rojo | Verde | Rojo | 10 s |
| SV2 en amarillo | Rojo | Amarillo | Rojo | 3 s |
| Cruce peatonal | Rojo | Rojo | Verde | 7 s |

El ciclo normal se ejecuta continuamente. Cuando se registra una solicitud peatonal, esta queda pendiente hasta finalizar las fases vehiculares. Posteriormente, se habilita el cruce peatonal durante 7 segundos y el sistema regresa al estado inicial.

### Diagrama de estados

```mermaid
flowchart TD
    A[SV1 en verde] -->|10 segundos| B[SV1 en amarillo]
    B -->|3 segundos| C[SV2 en verde]
    C -->|10 segundos| D[SV2 en amarillo]
    D -->|3 segundos| E{¿Solicitud peatonal?}
    E -->|No| A
    E -->|Sí| F[Cruce peatonal]
    F -->|7 segundos| A
```

## Tecnologías y conceptos utilizados

- **Arduino Uno R3:** plataforma de hardware basada en el microcontrolador ATmega328P.
- **C++:** lenguaje utilizado para desarrollar la lógica de control.
- **Arduino IDE:** entorno de desarrollo y carga del programa.
- **FreeRTOS:** sistema operativo de tiempo real utilizado para administrar las tareas.
- **FSM (Finite State Machine):** modelo de control basado en estados y transiciones.
- **Queue:** mecanismo de comunicación y transferencia de eventos entre tareas.

### Funciones principales de FreeRTOS utilizadas

| Función | Descripción |
|---|---|
| `xTaskCreate()` | Crea las tareas del sistema. |
| `vTaskDelay()` | Suspende temporalmente una tarea. |
| `xQueueCreate()` | Crea una cola de comunicación. |
| `xQueueSend()` | Envía información a una cola. |
| `xQueueReceive()` | Recibe información de una cola. |
| `xTaskGetTickCount()` | Obtiene el contador de ticks del sistema. |

## Requisitos e instalación

Para ejecutar el proyecto se necesita:

1. Tener instalado [Arduino IDE](https://www.arduino.cc/en/software).
2. Instalar la biblioteca **Arduino_FreeRTOS_Library** para microcontroladores AVR.
3. Conectar el Arduino Uno R3 al equipo mediante USB.
4. Abrir el archivo `.ino` del proyecto.
5. Seleccionar la placa Arduino Uno y el puerto correspondiente.
6. Compilar y cargar el programa.

Una vez cargado, abrir el monitor serial a **9600 baudios** para visualizar los eventos y cambios de estado del sistema.

## Estructura del repositorio

```text
Ejercicio RTOS/
│
├── FreeRTOS-Traffic-Light.ino
├── README.md
```

## Consideraciones

- El ejercicio está diseñado para Arduino Uno R3.
- Los tiempos de ejecución son configurables mediante constantes.
- La implementación utiliza la biblioteca FreeRTOS para AVR, por lo que sus características de temporización dependen de la configuración de dicha biblioteca.

## Objetivo

Este ejercicio permite experimentar con los fundamentos de los sistemas operativos de tiempo real mediante un caso práctico de control embebido. Se aplican conceptos de multitarea, planificación de tareas, comunicación mediante colas, temporización y diseño de máquinas de estados finitos en un microcontrolador con recursos limitados.