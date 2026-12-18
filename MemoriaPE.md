# **MEMORIA**

## **OBJETIVO**

El objetivo es diseñar y construir un dispositivo de monitorización ambiental para salas técnicas que alojen *racks* y servidores. El equipo mide temperatura, humedad y concentración equivalente de CO₂ (eCO₂), con el propósito de facilitar la supervisión ambiental y detectar condiciones que puedan afectar al funcionamiento y la vida útil de los equipos.

La solución utiliza una placa ESP32-S3 y sensores ambientales. El diseño prevé enviar los datos a *Sentilo* para su centralización y procesamiento, y permitir la definición de acciones preventivas, como alertas, ventilación, corte de alimentación o señalización. La conexión de red de la placa sigue pendiente de resolución, por lo que todavía no se ha podido validar el envío de datos a Sentilo.

## **METODOLOGÍA**

El proyecto se ha organizado en tres fases. En la primera se han trabajado en paralelo el montaje del circuito, el desarrollo del firmware para el microprocesador y la configuración del software Sentilo. En la segunda fase se integran estas partes y se corrigen las incompatibilidades detectadas. En la tercera se comprueba el funcionamiento global mediante pruebas simuladas y se comparan las respuestas del sistema con las esperadas.

### **Desglose de tareas de la fase 1**

**Tarea A: selección y montaje del hardware.** Se seleccionaron una placa ESP32-S3 y sensores para medir temperatura, humedad y eCO₂. El montaje conecta el sensor DHT22 (identificado en el código como AM2302) a un pin digital y los sensores AHT21 y ENS160 al bus I²C. En el firmware, el bus I²C se configura con SDA en el pin 8 y SCL en el pin 9; el DHT22 utiliza el pin 4. La dirección I²C configurada para el ENS160 es 0x53.

La placa y los sensores están montados. La tabla de seguimiento registra la tarea de montaje como completada.

![Esquema de conexiones del prototipo](IMAGENES/img1.png)

**Tarea B: desarrollo del firmware.** El firmware está desarrollado para ESP32-S3 con el framework Arduino y PlatformIO. Inicializa los sensores DHT22, AHT21 y ENS160, lee sus medidas y conserva el estado de disponibilidad de los sensores. El DHT22 se consulta cada dos segundos; el ciclo de lectura general se ejecuta aproximadamente cada segundo.

El programa organiza la lectura de sensores, el servidor web, la supervisión de Wi-Fi y la salida serie en tareas separadas. Protege los datos compartidos mediante un mutex. También incorpora una interfaz web servida desde la placa y un endpoint `/api/data` que devuelve las medidas en JSON. La página muestra valores y gráficos de la sesión del navegador, y consulta la API local cada segundo.

La placa está configurada como cliente Wi-Fi y dispone de lógica para intentar reconectarse si pierde la conexión. Sin embargo, según el seguimiento del 17/12/2026, no consigue conectarse a la red. Por ello, aunque el firmware y la lectura local están desarrollados, aún no se ha verificado la transmisión de datos a Sentilo ni la integración completa a través de la red.

**Tarea C: configuración de Sentilo.** Se ha accedido a Sentilo mediante Docker Desktop y se han creado un proveedor, componentes y sensores para el proyecto. Sentilo es una plataforma de código abierto orientada a IoT que permite gestionar datos de dispositivos y sensores mediante una interfaz web y una API REST.

La configuración de Sentilo está preparada, pero falta completar la prueba de extremo a extremo desde la ESP32-S3. El problema actual de conexión de la placa impide confirmar la recepción y el procesamiento de medidas en Sentilo.

A continuación se muestran los recursos creados en Sentilo:

![Proveedores configurados en Sentilo](IMAGENES/SentiloProviders.JPG)

![Componentes configurados en Sentilo](IMAGENES/SentiloComponents.JPG)

![Sensores configurados en Sentilo](IMAGENES/SentiloSensors.JPG)

Para poder gestionar y hacer peticiones de los datos mediante el software "Insomnia". La configuración básica para mandar peticiones es la siguiente:

![Configuracion 1 de Insomnia](IMAGENES/insomniaSensor1.JPG) ![Configuracion 2 de Insomnia](IMAGENES/insomniaSensor2.JPG)


El tipo de petición es tipo "GET". De esta forma podemos leer los datos que mandásemos a Sentilo.


## **INTEGRACIÓN DE LAS TRES FASES**

El montaje, el firmware y la configuración de Sentilo se han completado como tareas independientes. La integración física y la lectura de los sensores forman parte del firmware. La verificación de la comunicación entre la placa y Sentilo permanece pendiente: la ESP32-S3 no logra conectarse a la red y el equipo está investigando la causa.

Cuando se resuelva la conexión, se deberá comprobar que la placa obtiene una dirección IP, que el sistema recibe las lecturas y que los datos llegan al proveedor y a los sensores correspondientes de Sentilo. Después se podrán realizar pruebas simuladas de los valores y comprobar las respuestas preventivas previstas.

![Esquema de integración de las fases](IMAGENES/img2.png)

## **CONCLUSIONES Y POSIBLES MEJORAS**

Se ha completado el montaje del prototipo, el desarrollo del firmware de lectura y visualización local, y la configuración inicial de Sentilo. El firmware contempla sensores redundantes para temperatura y humedad (DHT22 y AHT21), además de un ENS160 para la estimación de eCO₂.

El resultado todavía no puede considerarse validado de extremo a extremo, porque la ESP32-S3 no se conecta a la red y no se ha confirmado el envío de medidas a Sentilo. La prioridad inmediata es diagnosticar y resolver esta conexión y repetir las pruebas de integración.

Como mejoras posteriores se propone validar la precisión de las lecturas frente a instrumentos de referencia, configurar umbrales y alertas en Sentilo, documentar las pruebas de recuperación de Wi-Fi y añadir medidas de seguridad para las credenciales de red antes de distribuir el firmware.

## **PRESUPUESTO DEL DESARROLLO**

El repositorio consultado no incluye precios ni justificantes de compra suficientes para calcular un presupuesto fiable. Para completarlo hay que registrar el coste de la placa ESP32-S3, los sensores DHT22/AM2302, AHT21 y ENS160, el cableado y los materiales auxiliares, indicando unidades, precio unitario y coste total.
