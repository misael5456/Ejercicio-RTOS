
#include <Arduino_FreeRTOS.h>
#include <queue.h>

// ============================================
// PINES DE LOS SEMAFOROS
// ============================================

// Semaforo vehicular 1
const int SV1_ROJO = 2;
const int SV1_AMARILLO = 3;
const int SV1_VERDE = 4;

// Semaforo vehicular 2
const int SV2_ROJO = 5;
const int SV2_AMARILLO = 6;
const int SV2_VERDE = 7;

// Semaforo peatonal 1
const int SP1_ROJO = 8;
const int SP1_VERDE = 9;

// Semaforo peatonal 2
const int SP2_ROJO = 10;
const int SP2_VERDE = 11;

// Boton
const int BOTON = 12;


// ============================================
// TIEMPOS
// ============================================

const unsigned long TIEMPO_VERDE = 10000;
const unsigned long TIEMPO_AMARILLO = 3000;
const unsigned long TIEMPO_PEATONAL = 7000;

const unsigned long TIEMPO_REBOTE = 50;


// Periodo de ejecucion de las tareas
const TickType_t PERIODO_TAREA = pdMS_TO_TICKS(10);


// ============================================
// ESTADOS DE LA MAQUINA
// ============================================

enum Estado {
    SV1_EN_VERDE,
    SV1_EN_AMARILLO,
    SV2_EN_VERDE,
    SV2_EN_AMARILLO,
    CRUCE_PEATONAL
};

Estado estadoActual = SV1_EN_VERDE;


// ============================================
// VARIABLES DE CONTROL
// ============================================

// Cola para solicitudes peatonales
QueueHandle_t colaBoton;

// Solicitud pendiente
bool solicitudPeatonal = false;

// Inicio del estado actual
TickType_t tiempoInicioEstado = 0;


// ============================================
// CONTROL DE LOS LEDS
// ============================================

void apagarTodos() {

    digitalWrite(SV1_ROJO, LOW);
    digitalWrite(SV1_AMARILLO, LOW);
    digitalWrite(SV1_VERDE, LOW);

    digitalWrite(SV2_ROJO, LOW);
    digitalWrite(SV2_AMARILLO, LOW);
    digitalWrite(SV2_VERDE, LOW);

    digitalWrite(SP1_ROJO, LOW);
    digitalWrite(SP1_VERDE, LOW);

    digitalWrite(SP2_ROJO, LOW);
    digitalWrite(SP2_VERDE, LOW);
}


// ============================================
// CAMBIO DE ESTADO
// ============================================

void cambiarEstado(Estado nuevoEstado) {

    estadoActual = nuevoEstado;

    tiempoInicioEstado = xTaskGetTickCount();

    apagarTodos();

    switch (estadoActual) {

        case SV1_EN_VERDE:

            digitalWrite(SV1_VERDE, HIGH);
            digitalWrite(SV2_ROJO, HIGH);

            digitalWrite(SP1_ROJO, HIGH);
            digitalWrite(SP2_ROJO, HIGH);

            Serial.println(F("ESTADO: SV1 VERDE"));
            break;


        case SV1_EN_AMARILLO:

            digitalWrite(SV1_AMARILLO, HIGH);
            digitalWrite(SV2_ROJO, HIGH);

            digitalWrite(SP1_ROJO, HIGH);
            digitalWrite(SP2_ROJO, HIGH);

            Serial.println(F("ESTADO: SV1 AMARILLO"));
            break;


        case SV2_EN_VERDE:

            digitalWrite(SV1_ROJO, HIGH);
            digitalWrite(SV2_VERDE, HIGH);

            digitalWrite(SP1_ROJO, HIGH);
            digitalWrite(SP2_ROJO, HIGH);

            Serial.println(F("ESTADO: SV2 VERDE"));
            break;


        case SV2_EN_AMARILLO:

            digitalWrite(SV1_ROJO, HIGH);
            digitalWrite(SV2_AMARILLO, HIGH);

            digitalWrite(SP1_ROJO, HIGH);
            digitalWrite(SP2_ROJO, HIGH);

            Serial.println(F("ESTADO: SV2 AMARILLO"));
            break;


        case CRUCE_PEATONAL:

            digitalWrite(SV1_ROJO, HIGH);
            digitalWrite(SV2_ROJO, HIGH);

            digitalWrite(SP1_VERDE, HIGH);
            digitalWrite(SP2_VERDE, HIGH);

            solicitudPeatonal = false;

            Serial.println(F("ESTADO: CRUCE PEATONAL"));
            break;
    }
}


// ============================================
// TAREA: DETECCION DEL BOTON
// ============================================

void TaskButton(void *pvParameters) {

    // Variables locales de antirrebote
    int ultimaLectura = digitalRead(BOTON);
    int estadoEstable = ultimaLectura;

    TickType_t ultimoCambio = xTaskGetTickCount();

    uint8_t evento = 1;

    for (;;) {

        int lectura = digitalRead(BOTON);

        TickType_t ahora = xTaskGetTickCount();

        // Detectar cambio electrico
        if (lectura != ultimaLectura) {

            ultimoCambio = ahora;
        }

        // Confirmar estabilidad de la lectura
        if ((TickType_t)(ahora - ultimoCambio) >=
            pdMS_TO_TICKS(TIEMPO_REBOTE)) {

            if (lectura != estadoEstable) {

                estadoEstable = lectura;

                // LOW significa boton presionado
                if (estadoEstable == LOW) {

                    // Enviar solicitud a la cola
                    xQueueSend(colaBoton, &evento, 0);
                }
            }
        }

        ultimaLectura = lectura;

        // Ceder el procesador
        vTaskDelay(PERIODO_TAREA);
    }
}


// ============================================
// TAREA: CONTROL DE LOS SEMAFOROS
// ============================================

void TaskTraffic(void *pvParameters) {

    uint8_t evento;

    // Iniciar la maquina de estados
    cambiarEstado(SV1_EN_VERDE);

    for (;;) {

        // ------------------------------------
        // 1. Revisar solicitudes peatonales
        // ------------------------------------

        if (xQueueReceive(colaBoton, &evento, 0) == pdTRUE) {

            if (estadoActual != CRUCE_PEATONAL) {

                solicitudPeatonal = true;

                Serial.println(F("Solicitud peatonal registrada"));
            }
        }


        // ------------------------------------
        // 2. Calcular tiempo transcurrido
        // ------------------------------------

        TickType_t tiempoActual = xTaskGetTickCount();

        TickType_t tiempoTranscurrido =
            tiempoActual - tiempoInicioEstado;


        // ------------------------------------
        // 3. Actualizar maquina de estados
        // ------------------------------------

        switch (estadoActual) {

            case SV1_EN_VERDE:

                if (tiempoTranscurrido >=
                    pdMS_TO_TICKS(TIEMPO_VERDE)) {

                    cambiarEstado(SV1_EN_AMARILLO);
                }

                break;


            case SV1_EN_AMARILLO:

                if (tiempoTranscurrido >=
                    pdMS_TO_TICKS(TIEMPO_AMARILLO)) {

                    cambiarEstado(SV2_EN_VERDE);
                }

                break;


            case SV2_EN_VERDE:

                if (tiempoTranscurrido >=
                    pdMS_TO_TICKS(TIEMPO_VERDE)) {

                    cambiarEstado(SV2_EN_AMARILLO);
                }

                break;


            case SV2_EN_AMARILLO:

                if (tiempoTranscurrido >=
                    pdMS_TO_TICKS(TIEMPO_AMARILLO)) {

                    if (solicitudPeatonal) {

                        cambiarEstado(CRUCE_PEATONAL);
                    }
                    else {

                        cambiarEstado(SV1_EN_VERDE);
                    }
                }

                break;


            case CRUCE_PEATONAL:

                if (tiempoTranscurrido >=
                    pdMS_TO_TICKS(TIEMPO_PEATONAL)) {

                    cambiarEstado(SV1_EN_VERDE);
                }

                break;
        }


        // Ceder el procesador
        vTaskDelay(PERIODO_TAREA);
    }
}


// ============================================
// CONFIGURACION INICIAL
// ============================================

void setup() {

    Serial.begin(9600);

    // Configurar LEDs
    for (int pin = 2; pin <= 11; pin++) {

        pinMode(pin, OUTPUT);
    }

    pinMode(BOTON, INPUT_PULLUP);

    apagarTodos();


    // Crear cola de solicitudes
    colaBoton = xQueueCreate(1, sizeof(uint8_t));

    if (colaBoton == NULL) {

        Serial.println(F("ERROR: No se pudo crear la cola"));

        while (1) {
        }
    }


    // Crear tarea de control de semaforos
    xTaskCreate(
        TaskTraffic,
        "Traffic",
        128,
        NULL,
        2,
        NULL
    );


    // Crear tarea de deteccion del boton
    xTaskCreate(
        TaskButton,
        "Button",
        128,
        NULL,
        2,
        NULL
    );
}


// ============================================
// BUCLE PRINCIPAL
// ============================================

void loop() {

}
