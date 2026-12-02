#if CONFIG_FREERTOS_UNICORE
  static const BaseType_t app_cpu = 0;
#else
  static const BaseType_t app_cpu = 1;
#endif

#define PIN_PARO 4
#define PIN_ASIENTO_ENFRENTE 16
#define PIN_CINTURON_ENFRENTE 7
#define PIN_ASIENTO_ATRAS 15
#define PIN_SENSOR_A 5
#define PIN_CINTURON_ATRAS 6
#define PIN_LED 8

TimerHandle_t xTimerBlink;
TimerHandle_t xTimerMonitor;
SemaphoreHandle_t mutex;
volatile int conteoParpadeo = 0;
volatile bool enAlertaFija = 0;
volatile bool alertaActiva = 0;

void Temperatura(void *pvParameters) {
  for (;;) {
    float temp = temperatureRead();
    
    if (xSemaphoreTake(mutex, portMAX_DELAY) == pdTRUE) {
      Serial.print("Temperatura: ");
      Serial.print(temp);
      xSemaphoreGive(mutex);
    }
    
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

void BlinkFc(TimerHandle_t xTimer) {
  if (conteoParpadeo < 10) {
    digitalWrite(PIN_LED, !digitalRead(PIN_LED));
    conteoParpadeo++;
  } else {
    digitalWrite(PIN_LED, HIGH);
    enAlertaFija = true;
    xTimerStop(xTimerBlink, 0);
  }
}

void MonitorFc(TimerHandle_t xTimer) {
  bool paroActivo = digitalRead(PIN_PARO);
  bool pesoEnfrente = digitalRead(PIN_ASIENTO_ENFRENTE);
  bool cinturonEnfrente = digitalRead(PIN_CINTURON_ENFRENTE);
  bool pesoAtras = (digitalRead(PIN_ASIENTO_ATRAS) == HIGH) && (digitalRead(PIN_SENSOR_A) == HIGH);
  bool cinturonAtras = (digitalRead(PIN_CINTURON_ATRAS) == HIGH);
  bool faltaCinturonEnfrente = pesoEnfrente && !cinturonEnfrente;
  bool faltaCinturonAtras = pesoAtras && !cinturonAtras;
  bool requiereAlerta = faltaCinturonEnfrente || faltaCinturonAtras;
  
  if (!paroActivo) {
    if (alertaActiva) {
      alertaActiva = false;
      enAlertaFija = false;
      conteoParpadeo = 0;
      xTimerStop(xTimerBlink, 0);
      digitalWrite(PIN_LED, LOW);
      
      }
    
    return;
  }

  if (requiereAlerta && !alertaActiva) {
    alertaActiva = true;
    enAlertaFija = false;
    conteoParpadeo = 0;
    
    digitalWrite(PIN_LED, HIGH);
    xTimerStart(xTimerBlink, 0);

    }
  
  else if (!requiereAlerta && alertaActiva) {
    alertaActiva = false;
    enAlertaFija = false;
    conteoParpadeo = 0;
    xTimerStop(xTimerBlink, 0);
    digitalWrite(PIN_LED, LOW);


  }
}

void setup() {
  Serial.begin(115200);
  vTaskDelay(1000 / portTICK_PERIOD_MS);

  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_PARO, INPUT_PULLDOWN);
  pinMode(PIN_ASIENTO_ENFRENTE, INPUT_PULLDOWN);
  pinMode(PIN_CINTURON_ENFRENTE, INPUT_PULLDOWN);
  pinMode(PIN_ASIENTO_ATRAS, INPUT_PULLDOWN);
  pinMode(PIN_SENSOR_A, INPUT_PULLDOWN);
  pinMode(PIN_CINTURON_ATRAS, INPUT_PULLDOWN);

  digitalWrite(PIN_LED, LOW);
  mutex = xSemaphoreCreateMutex();
  xTimerBlink = xTimerCreate("TimerBlink", pdMS_TO_TICKS(500), pdTRUE, NULL, BlinkFc);
  xTimerMonitor = xTimerCreate("TimerMonitor", pdMS_TO_TICKS(100), pdTRUE, NULL, MonitorFc);

  xTaskCreatePinnedToCore(Temperatura, "TareaTemp", 2048, NULL, 1, NULL, app_cpu);

  if (xTimerMonitor != NULL) {
    xTimerStart(xTimerMonitor, 0);
  }

  vTaskDelete(NULL);
}

void loop() {
}