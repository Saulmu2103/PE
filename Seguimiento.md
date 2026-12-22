# **TABLA DE TAREAS E INFORMES**

## **TABLA DE TAREAS**

| INTEGRANTE | TAREA                | POR HACER | EN CURSO | COMPLETADA | BLOQUEADA | VERIFICADA |
| :--------- | :------------------- | :-------: | -------- | ---------- | --------- | ---------- |
|   SEBASTIAN     | MONTAJE              |           |          | X          |           |            |
|   SAÜL  | PROGRAMACIÓN ESP-32  |           |          |            | X         |            |
|    PERE    | PROGRAMACIÓN SENTILO |           |          | X          |           |            |

## **INFORMES DE SEGUIMIENTO**

### **INFORME DEL DÍA 20/10/2026**

Hoy hemos seleccionado los componentes que utilizaremos para el montaje de nuestro prototipo. Asimismo, hemos definido el lenguaje de programación que emplearemos para desarrollar el firmware del microprocesador.

También hemos estructurado el proyecto en tres fases y distribuido las tareas correspondientes a la primera fase entre los miembros del grupo. Por último, hemos acordado que las tareas correspondientes a las fases 2 y 3 se llevarán a cabo de manera conjunta.

### **INFORME DEL DÍA 12/11/2026**

Hoy nos hemos reunido los miembros del grupo para comenzar con la elaboración de la memoria del proyecto. Durante la reunión, hemos confirmado que el material solicitado ya está disponible para su recogida, por lo que podemos iniciar las tareas A, B y C correspondientes a la primera fase, descritas en la memoria del proyecto.

Hemos podido acceder a Sentilo usando la aplicación Docker Desktop. También hemos creado un nuevo proveedor y varios componentes para empezar a programar.

### **INFORME DEL DÍA 24/11/2026**

Hoy hemos avanzado en el montaje del prototipo y en la conexión de los sensores con la placa. Hemos revisado el cableado y comprobado que los componentes reciben alimentación correctamente.

En paralelo, hemos continuado con el firmware para leer las mediciones de temperatura, humedad y CO₂. También hemos configurado en Sentilo los sensores y las estructuras necesarias para recibir los datos, y hemos revisado cómo se enviarán las mediciones desde la placa.

### **INFORME DEL DÍA 03/12/2026**

Hoy hemos integrado el firmware con la configuración de Sentilo y hemos realizado pruebas de lectura de los sensores. La placa obtiene las mediciones y el código está preparado para transmitirlas al servidor.

Hemos revisado además el montaje y la documentación del proyecto. El conjunto está prácticamente terminado; queda completar las comprobaciones de comunicación por red y validar el envío de datos en el entorno de pruebas.

### **INFORME DEL DÍA 17/12/2026**

Hoy hemos terminado el montaje del prototipo, la programación del firmware y la configuración de Sentilo. Sin embargo, la placa no consigue conectarse a la red, por lo que todavía no podemos verificar la comunicación completa ni el envío de datos al servidor.

Estamos intentando localizar y solucionar el problema de conexión. El resto de las tareas está acabado y, una vez restablecida la conexión, podremos realizar la última comprobación integral del sistema.

### **INFORME DEL DÍA 18/12/2026**

Hoy hemos podido establecer la conexión con "Insomnia" (un cliente HTTP/API de escritorio para enviar peticiones REST, gestionar cabeceras de autenticación e inspeccionar respuestas). Configuración de la petición: Se creó una petición GET apuntando al servidor de plataforma en el puerto 8081 e incluyendo la cabecera IDENTITY_KEY con el token del proveedor PE_ESP32_S3.
Ajuste de la ruta (URL): Inicialmente, la ruta con /last_data devolvió un error 400 Bad Request (Invalid path was requested). Al eliminar /last_data y usar directamente el identificador completo del sensor (http://localhost:8081/data/PE_ESP32_S3/PE_ESP32_S3.esp32_s3_01.CO2), el servidor respondió con un 200 OK, confirmando la correcta conectividad, ruta y autenticación. 
En el siguiente paso ya deberiamos ver correctamente los datos que mandan los sensores para poder trabajar las notificaciones y las ordenes de seguridad.
